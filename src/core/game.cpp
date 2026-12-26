#include "game.h"

#include <algorithm>

Game::Game(GameConfig config, QVector<Question> questions, QSet<QString> used, quint32 seed)
    : m_config(std::move(config)), m_questions(std::move(questions)), m_random(seed) {
    for (const TeamConfig &team : m_config.teams)
        m_state.teams.append({team.money, 0});
    for (int i = 0; i < m_questions.size(); ++i)
        if (!used.contains(m_questions[i].id()))
            m_state.remaining.append(i);
    m_playable = m_state.remaining.size();
    m_state.used = std::move(used);
    m_state.blackBoxesLeft = m_config.blackBoxCount;
    if (m_state.remaining.isEmpty() || !canPlayRound())
        m_state.phase = Phase::Finished;
}

const Question *Game::question() const {
    return m_state.question < 0 ? nullptr : &m_questions[m_state.question];
}

int Game::pool() const {
    // Auction money leaves the game, it never goes to the pool.
    if (m_state.phase == Phase::Auction)
        return m_state.carriedPool;
    int sum = m_state.carriedPool;
    for (const TeamState &team : m_state.teams)
        sum += team.bid;
    return sum;
}

int Game::highestBid() const {
    int highest = 0;
    for (const TeamState &team : m_state.teams)
        highest = std::max(highest, team.bid);
    return highest;
}

bool Game::isBidPhase() const {
    return m_state.phase == Phase::BidStart || m_state.phase == Phase::Bidding ||
           m_state.phase == Phase::Auction;
}

bool Game::isBiddingBlocked() const {
    if (!isBidPhase() || m_state.activeTeam < 0)
        return false;
    const int bid = m_state.teams[m_state.activeTeam].bid;
    if (m_state.teams[m_state.activeTeam].money == 0)
        return true; // all in ends the bidding, also when others have more money
    for (int i = 0; i < m_state.teams.size(); ++i)
        if (i != m_state.activeTeam && m_state.teams[i].total() > bid)
            return false;
    return true;
}

bool Game::isOut(int team) const {
    return m_state.teams[team].total() == 0;
}

bool Game::canPlayRound() const {
    return std::any_of(m_state.teams.begin(), m_state.teams.end(),
                       [](const TeamState &team) { return team.total() >= MinMoney; });
}

bool Game::canPickTeam(int team) const {
    if (team < 0 || team >= m_state.teams.size())
        return false;
    if (m_state.phase == Phase::Penalty)
        return team != m_state.activeTeam && m_state.moneyLimits[team] > 0;
    if (!isBidPhase() || isBiddingBlocked())
        return false;
    return m_state.teams[team].total() > highestBid();
}

int Game::bidAfterPick(int team) const {
    const TeamState &picked = m_state.teams[team];
    if (team != m_state.activeTeam)
        return std::min(highestBid() + Step, picked.total());
    // The leader's own key jumps to the next amount that shuts another team out,
    // and in the end goes all in or blocks everybody.
    int target = picked.total();
    for (int i = 0; i < m_state.teams.size(); ++i)
        if (i != team && m_state.teams[i].total() > picked.bid)
            target = std::min(target, m_state.teams[i].total());
    return target;
}

bool Game::pickTeam(int team) {
    if (!canPickTeam(team))
        return false;
    m_history.push(m_state);
    if (m_state.phase == Phase::Penalty) {
        m_state.activeTeam = team;
        return true;
    }
    const int target = bidAfterPick(team);
    if (team != m_state.activeTeam)
        m_state.previousBid = highestBid();
    TeamState &picked = m_state.teams[team];
    picked.money = picked.total() - target;
    picked.bid = target;
    m_state.activeTeam = team;
    if (m_state.phase == Phase::BidStart)
        m_state.phase = Phase::Bidding;
    return true;
}

bool Game::canChangeMoney(int amount) const {
    if (m_state.phase == Phase::ExtraPool)
        return m_state.carriedPool + amount >= m_state.minCarriedPool;
    if (m_state.activeTeam < 0)
        return false;
    const TeamState &team = m_state.teams[m_state.activeTeam];
    if (m_state.phase == Phase::Bidding || m_state.phase == Phase::Auction)
        return amount > 0 ? team.money >= amount : team.bid + amount >= m_state.previousBid + Step;
    if (m_state.phase == Phase::Penalty || m_state.phase == Phase::Answering)
        return team.money + amount >= 0 &&
               team.money + amount <= m_state.moneyLimits[m_state.activeTeam];
    return false;
}

bool Game::can(Action action) const {
    const Phase phase = m_state.phase;
    const bool betweenRounds = phase == Phase::Idle || phase == Phase::Penalty;
    switch (action) {
    case Action::Next:
        if (betweenRounds)
            return canPlayRound();
        return phase != Phase::BidStart && phase != Phase::Answering && phase != Phase::Finished;
    case Action::Penalty:
        return phase == Phase::Idle;
    case Action::AuctionHint:
    case Action::AuctionBlackBox:
        return betweenRounds && canPlayRound();
    case Action::ExtraPool:
        return phase == Phase::Category;
    case Action::Increase:
        return canChangeMoney(Step);
    case Action::Decrease:
        return canChangeMoney(-Step);
    case Action::UseHint:
        return phase == Phase::Answering && !m_state.hintUsed;
    case Action::Correct:
    case Action::Wrong:
        return phase == Phase::Answering;
    case Action::Undo:
        return !m_history.isEmpty();
    }
    return false;
}

bool Game::apply(Action action) {
    if (!can(action))
        return false;
    if (action == Action::Undo) {
        m_state = m_history.pop();
        return true;
    }
    m_history.push(m_state);
    switch (action) {
    case Action::Next:
        next();
        break;
    case Action::Penalty:
        m_state.phase = Phase::Penalty;
        m_state.moneyLimits.clear();
        for (const TeamState &team : m_state.teams)
            m_state.moneyLimits.append(team.money);
        break;
    case Action::ExtraPool:
        m_state.minCarriedPool = m_state.carriedPool;
        m_state.phase = Phase::ExtraPool;
        break;
    case Action::AuctionHint:
        startAuction(AuctionItem::Hint);
        break;
    case Action::AuctionBlackBox:
        startAuction(AuctionItem::BlackBox);
        break;
    case Action::Increase:
        changeMoney(Step);
        break;
    case Action::Decrease:
        changeMoney(-Step);
        break;
    case Action::UseHint:
        m_state.hintUsed = true;
        if (m_state.options.isEmpty())
            showOptions();
        else
            removeTwoOptions();
        break;
    case Action::Correct:
    case Action::Wrong:
        finishAnswer(action == Action::Correct);
        break;
    case Action::Undo:
        break; // handled above
    }
    return true;
}

void Game::next() {
    switch (m_state.phase) {
    case Phase::Idle:
    case Phase::Penalty:
        draw();
        break;
    case Phase::Category:
    case Phase::ExtraPool:
        startBidding();
        break;
    case Phase::Bidding:
        m_state.phase = Phase::Sold;
        break;
    case Phase::Sold:
        m_state.used.insert(question()->id()); // the sound alone already gives a question away
        if (question()->isMusic())
            m_state.phase = Phase::Music;
        else
            showQuestion();
        break;
    case Phase::Music:
        showQuestion();
        break;
    case Phase::Auction:
        finishAuction();
        break;
    case Phase::BidStart:
    case Phase::Answering:
    case Phase::Finished:
        break; // can() does not allow Next here
    }
}

void Game::draw() {
    const int roll = m_random.bounded(100);
    if (roll < m_config.hintChance)
        return startAuction(AuctionItem::Hint);
    if (m_state.blackBoxesLeft > 0 && roll < m_config.hintChance + m_config.blackBoxChance)
        return startAuction(AuctionItem::BlackBox);
    const int count = m_state.remaining.size();
    m_state.question = m_state.remaining.takeAt(m_config.fixedOrder ? 0 : m_random.bounded(count));
    m_state.activeTeam = -1;
    m_state.round++;
    m_state.phase = Phase::Category;
}

void Game::startAuction(AuctionItem item) {
    if (item == AuctionItem::BlackBox && m_state.blackBoxesLeft > 0)
        m_state.blackBoxesLeft--;
    m_state.item = item;
    m_state.activeTeam = -1;
    m_state.previousBid = 0;
    m_state.phase = Phase::Auction;
}

void Game::startBidding() {
    bool someoneCanBid = false;
    for (TeamState &team : m_state.teams) {
        if (team.money < EntryFee)
            continue;
        team.money -= EntryFee;
        team.bid = EntryFee;
        someoneCanBid = someoneCanBid || team.money > 0;
    }
    Q_ASSERT(someoneCanBid); // draw() needs a team with MinMoney, which is above EntryFee
    m_state.previousBid = EntryFee;
    m_state.phase = Phase::BidStart;
}

void Game::showQuestion() {
    m_state.moneyLimits.clear();
    for (const TeamState &team : m_state.teams)
        m_state.moneyLimits.append(team.money);
    if (m_config.optionsWithQuestion)
        showOptions();
    m_state.phase = Phase::Answering;
}

void Game::showOptions() {
    m_state.options = question()->wrong;
    m_state.options.insert(m_random.bounded(Question::WrongAnswers + 1), question()->correct);
}

void Game::removeTwoOptions() {
    const QString kept = question()->wrong[m_random.bounded(Question::WrongAnswers)];
    for (QString &option : m_state.options)
        if (option != question()->correct && option != kept)
            option.clear();
}

void Game::changeMoney(int amount) {
    if (m_state.phase == Phase::ExtraPool) {
        m_state.carriedPool += amount;
        return;
    }
    TeamState &team = m_state.teams[m_state.activeTeam];
    if (isBidPhase()) {
        team.bid += amount;
        team.money -= amount;
    } else {
        team.money += amount;
    }
}

void Game::finishAnswer(bool correct) {
    const int won = pool();
    if (correct)
        m_state.teams[m_state.activeTeam].money += won;
    m_state.carriedPool = correct ? 0 : won;
    endRound();
}

void Game::finishAuction() {
    for (int i = 0; i < m_state.teams.size(); ++i)
        if (i != m_state.activeTeam) // only the winner pays
            m_state.teams[i].money += m_state.teams[i].bid;
    endRound();
}

void Game::endRound() {
    for (TeamState &team : m_state.teams) {
        team.bid = 0;
        if (team.money < MinMoney)
            team.money = 0;
    }
    m_state.question = -1;
    m_state.item = AuctionItem::None;
    m_state.activeTeam = -1;
    m_state.previousBid = 0;
    m_state.options.clear();
    m_state.hintUsed = false;
    m_state.moneyLimits.clear();
    m_state.phase = m_state.remaining.isEmpty() || !canPlayRound() ? Phase::Finished : Phase::Idle;
}
