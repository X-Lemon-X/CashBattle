#include "game_controller.h"

#include "setup.h"

#include <QFileInfo>
#include <QRandomGenerator>
#include <QUrl>

#include <algorithm>

namespace {
constexpr int SpinSteps = 24;
constexpr int SpinFastMs = 60;
constexpr int SpinSlowMs = 260; // the last step, the animation slows down towards it

const QVector<int> TeamKeys = {Qt::Key_Z, Qt::Key_X, Qt::Key_C, Qt::Key_V, Qt::Key_B};
const QString TeamPrefix = "team";
const QString ClockAction = "clock";

struct ActionInfo {
    QString id;
    std::optional<Action> action; // empty: handled by the controller, not by the rules
    int key;
    QString keyName;
};

// One key can serve two actions, as long as they are never possible at the same time.
const QVector<ActionInfo> &actionTable() {
    static const QVector<ActionInfo> table = {
        {"next", Action::Next, Qt::Key_Return, "Enter"},
        {"penalty", Action::Penalty, Qt::Key_P, "P"},
        {"extraPool", Action::ExtraPool, Qt::Key_E, "E"},
        {"auctionBlackBox", Action::AuctionBlackBox, Qt::Key_E, "E"},
        {"auctionHint", Action::AuctionHint, Qt::Key_H, "H"},
        {"useHint", Action::UseHint, Qt::Key_H, "H"},
        {"increase", Action::Increase, Qt::Key_Up, "↑"},
        {"decrease", Action::Decrease, Qt::Key_Down, "↓"},
        {"correct", Action::Correct, Qt::Key_A, "A"},
        {"wrong", Action::Wrong, Qt::Key_D, "D"},
        {ClockAction, std::nullopt, Qt::Key_S, "S"},
        {"undo", Action::Undo, Qt::Key_U, "U"},
    };
    return table;
}

const ActionInfo *findAction(const QString &id) {
    const auto &table = actionTable();
    const auto found = std::find_if(table.begin(), table.end(),
                                    [&](const ActionInfo &info) { return info.id == id; });
    return found == table.end() ? nullptr : &*found;
}

QString phaseId(Phase phase) {
    switch (phase) {
    case Phase::Idle:
        return "idle";
    case Phase::Penalty:
        return "penalty";
    case Phase::Category:
        return "category";
    case Phase::ExtraPool:
        return "extraPool";
    case Phase::BidStart:
        return "bidStart";
    case Phase::Bidding:
        return "bidding";
    case Phase::Sold:
        return "sold";
    case Phase::Music:
        return "music";
    case Phase::Answering:
        return "answering";
    case Phase::Auction:
        return "auction";
    case Phase::Finished:
        return "finished";
    }
    return {};
}
} // namespace

GameController::GameController(Setup *setup, QObject *parent) : QObject(parent), m_setup(setup) {
    m_clock.setInterval(std::chrono::seconds(1));
    connect(&m_clock, &QTimer::timeout, this, &GameController::tick);
    m_spin.setSingleShot(true);
    connect(&m_spin, &QTimer::timeout, this, &GameController::spinStep);
    connect(setup, &Setup::languageChanged, this, &GameController::changed);
    m_player.setAudioOutput(&m_audioOutput);
    connect(&m_player, &QMediaPlayer::playbackStateChanged, this, &GameController::changed);
    connect(&m_player, &QMediaPlayer::errorOccurred, this, [this] {
        m_warning = m_setup->translator().get("warning.sound", {m_player.errorString()});
        emit changed();
    });
}

void GameController::start() {
    m_setup->save();
    m_questionFile = m_setup->questionFile();
    m_savedUsed = UsedStore(m_questionFile).load();
    m_game.emplace(m_setup->gameConfig(), m_setup->selectedQuestions(), m_savedUsed,
                   QRandomGenerator::global()->generate());
    m_result.reset();
    m_warning.clear();
    const Texts &texts = m_setup->translator();
    m_spinTexts = {texts.get("item.hint"), texts.get("item.blackBox")};
    for (const QVariant &category : m_setup->categories())
        if (category.toMap()["enabled"].toBool())
            m_spinTexts.append(category.toMap()["name"].toString());
    resetClock();
    emit changed();
}

void GameController::stop() {
    m_player.stop();
    m_spin.stop();
    m_spinStepsLeft = 0;
    m_clock.stop();
    m_game.reset();
    m_setup->reload(); // counts of used questions have changed
    emit changed();
}

bool GameController::isEnabled(const QString &action) const {
    if (!m_game)
        return false;
    if (spinning() && action != "next" && action != "undo")
        return false;
    if (action.startsWith(TeamPrefix))
        return m_game->canPickTeam(action.mid(TeamPrefix.size()).toInt());
    if (action == ClockAction)
        return m_game->state().phase == Phase::Music ||
               (m_game->state().phase == Phase::Answering && m_secondsLeft > 0);
    const ActionInfo *info = findAction(action);
    return info && m_game->can(*info->action);
}

void GameController::trigger(const QString &action) {
    if (!isEnabled(action))
        return;
    if (spinning()) {
        finishSpin(); // Next only skips the animation, Undo also takes the draw back
        if (action == "next")
            return;
    }
    if (action == ClockAction) {
        toggleClock();
        return;
    }
    perform(action);
}

void GameController::perform(const QString &action) {
    const Phase before = m_game->state().phase;
    std::optional<Result> result;
    if (action.startsWith(TeamPrefix)) {
        m_game->pickTeam(action.mid(TeamPrefix.size()).toInt());
    } else {
        const Action step = *findAction(action)->action;
        if (step == Action::Correct || step == Action::Wrong)
            result = Result{step == Action::Correct, m_game->state().activeTeam, m_game->pool()};
        m_game->apply(step);
        if (step == Action::UseHint) {
            m_secondsLeft = m_setup->answerSeconds();
            emit clockChanged();
        }
    }
    m_result = result;
    afterStep(before);
    const bool drawn = action != "undo" && (before == Phase::Idle || before == Phase::Penalty);
    const Phase now = m_game->state().phase;
    if (drawn && (now == Phase::Category || now == Phase::Auction))
        startSpin();
    emit changed();
}

void GameController::afterStep(Phase before) {
    const Phase now = m_game->state().phase;
    saveUsed();
    if (now == before)
        return;
    resetClock();
    if (now == Phase::Answering)
        m_clock.start();
    m_player.stop();
    if (now == Phase::Music) {
        const QString folder = QFileInfo(m_questionFile).absolutePath();
        m_player.setSource(QUrl::fromLocalFile(folder + "/" + m_game->question()->sound));
        m_player.play();
    }
    emit clockChanged();
}

void GameController::saveUsed() {
    const QSet<QString> &used = m_game->state().used;
    if (used == m_savedUsed)
        return;
    const UsedStore store(m_questionFile);
    if (store.save(used)) {
        m_savedUsed = used;
        m_warning.clear();
    } else {
        m_warning = m_setup->translator().get("warning.usedNotSaved", {store.path()});
    }
}

bool GameController::pressKey(int key) {
    if (!m_game)
        return false;
    if (key == Qt::Key_Enter)
        key = Qt::Key_Return;
    const int team = TeamKeys.indexOf(key);
    if (team >= 0) {
        trigger(TeamPrefix + QString::number(team));
        return true;
    }
    for (const ActionInfo &info : actionTable()) {
        if (info.key == key && isEnabled(info.id)) {
            trigger(info.id);
            return true;
        }
    }
    return false;
}

// ---- draw animation -----------------------------------------------------------------------

void GameController::startSpin() {
    m_spinStepsLeft = SpinSteps;
    spinStep();
}

void GameController::spinStep() {
    if (--m_spinStepsLeft <= 0) {
        finishSpin();
        return;
    }
    QString text = m_spinText;
    while (text == m_spinText) // at least two different texts: hint and black box
        text = m_spinTexts[QRandomGenerator::global()->bounded(m_spinTexts.size())];
    m_spinText = text;
    const double progress = 1.0 - double(m_spinStepsLeft) / SpinSteps;
    m_spin.start(SpinFastMs + int((SpinSlowMs - SpinFastMs) * progress * progress));
    emit spinChanged();
}

void GameController::finishSpin() {
    m_spin.stop();
    m_spinStepsLeft = 0;
    emit changed();
}

// ---- answer clock and sound ---------------------------------------------------------------

void GameController::tick() {
    if (--m_secondsLeft <= 0) {
        m_secondsLeft = 0;
        m_clock.stop();
        emit changed(); // the clock button is no longer possible
    }
    emit clockChanged();
}

void GameController::resetClock() {
    m_clock.stop();
    m_secondsLeft = m_setup->answerSeconds();
    emit clockChanged();
}

void GameController::toggleClock() {
    if (m_game->state().phase == Phase::Music) {
        if (m_player.playbackState() == QMediaPlayer::PlayingState)
            m_player.pause();
        else
            m_player.play();
        return;
    }
    if (m_clock.isActive())
        m_clock.stop();
    else
        m_clock.start();
    emit clockChanged();
    emit changed(); // the button text depends on the clock
}

// ---- data for the windows -----------------------------------------------------------------

QString GameController::phaseText(const QString &prefix) const {
    return m_setup->translator().get(prefix + "." + phaseId(m_game->state().phase));
}

QString GameController::labelKey(const QString &action) const {
    const Phase phase = m_game->state().phase;
    if (action == "next")
        return spinning() ? "action.next.spinning" : "action.next." + phaseId(phase);
    if (action == "increase" || action == "decrease") {
        const bool pool = phase == Phase::ExtraPool;
        const bool money = phase == Phase::Penalty || phase == Phase::Answering;
        return "action." + action + (pool ? ".pool" : money ? ".money" : ".bid");
    }
    if (action == "useHint") {
        const bool halve = m_game->config().optionsWithQuestion;
        return halve ? "action.useHint.half" : "action.useHint.show";
    }
    if (action == ClockAction) {
        if (phase == Phase::Music)
            return m_player.playbackState() == QMediaPlayer::PlayingState
                       ? "action.clock.musicStop"
                       : "action.clock.musicPlay";
        return m_clock.isActive() ? "action.clock.stop" : "action.clock.start";
    }
    return "action." + action;
}

QVariantMap GameController::actions() const {
    QVariantMap result;
    if (!m_game)
        return result;
    const Texts &texts = m_setup->translator();
    for (const ActionInfo &info : actionTable()) {
        const QString key = labelKey(info.id);
        result[info.id] = QVariantMap{{"label", texts.get(key)},
                                      {"description", texts.get(key + ".about")},
                                      {"help", texts.get("help.action." + info.id)},
                                      {"key", info.keyName},
                                      {"enabled", isEnabled(info.id)}};
    }
    for (int i = 0; i < m_game->state().teams.size(); ++i)
        result[TeamPrefix + QString::number(i)] = teamAction(i);
    return result;
}

QVariantMap GameController::teamAction(int team) const {
    const Texts &texts = m_setup->translator();
    const GameState &state = m_game->state();
    const QString id = TeamPrefix + QString::number(team);
    const bool enabled = isEnabled(id);
    QString key = "team.waiting";
    QStringList args;
    if (m_game->isOut(team) && state.phase != Phase::Penalty) {
        key = "team.out";
    } else if (state.phase == Phase::Penalty) {
        key = team == state.activeTeam ? "team.chosen" : "team.choose";
    } else if (enabled) {
        const int bid = m_game->bidAfterPick(team);
        const bool allIn = bid == state.teams[team].total();
        key = allIn ? "team.allIn" : team == state.activeTeam ? "team.block" : "team.bid";
        args.append(QString::number(bid));
    } else if (team == state.activeTeam) {
        key = state.phase == Phase::Bidding || state.phase == Phase::Auction ? "team.leads"
              : state.phase == Phase::Answering                              ? "team.answers"
                                                                             : "team.won";
    } else if (state.phase == Phase::Bidding || state.phase == Phase::Auction) {
        key = "team.cannot";
    }
    return {{"label", texts.get(key, args)},
            {"help", texts.get("help.action.team")},
            {"key", QString(QChar(TeamKeys[team]))},
            {"enabled", enabled}};
}

QString GameController::drawnCategory() const {
    const AuctionItem item = m_game->state().item;
    if (item != AuctionItem::None)
        return m_setup->translator().get(item == AuctionItem::Hint ? "item.hint" : "item.blackBox");
    const Question *question = m_game->question();
    return question ? question->category : QString();
}

QVariantList GameController::publicTeams() const {
    const GameState &state = m_game->state();
    QVariantList teams;
    for (int i = 0; i < state.teams.size(); ++i) {
        const int money = state.teams[i].money;
        const auto better =
            std::count_if(state.teams.begin(), state.teams.end(),
                          [money](const TeamState &other) { return other.money > money; });
        teams.append(QVariantMap{{"name", m_game->config().teams[i].name},
                                 {"color", m_game->config().teams[i].color},
                                 {"money", money},
                                 {"bid", state.teams[i].bid},
                                 {"active", i == state.activeTeam},
                                 {"out", m_game->isOut(i)},
                                 {"place", int(better) + 1}});
    }
    return teams;
}

QString GameController::resultText() const {
    if (!m_result)
        return {};
    return m_setup->translator().get(
        m_result->correct ? "result.correct" : "result.wrong",
        {m_game->config().teams[m_result->team].name, QString::number(m_result->amount)});
}

QVariantMap GameController::publicView() const {
    if (!m_game)
        return {};
    const GameState &state = m_game->state();
    const Question *question = m_game->question();
    const bool answering = state.phase == Phase::Answering;
    const bool blocked = state.phase == Phase::Bidding && m_game->isBiddingBlocked();
    return {{"phase", phaseId(state.phase)},
            {"headline",
             blocked ? m_setup->translator().get("headline.blocked") : phaseText("headline")},
            {"teams", publicTeams()},
            {"pool", m_game->pool()},
            {"category", spinning() ? QString() : drawnCategory()},
            {"question", answering ? question->text : QString()},
            {"options", state.options},
            {"number", m_setup->showNumbers() && question ? state.round : 0},
            {"result", resultText()},
            {"resultCorrect", m_result && m_result->correct}};
}

QVariantMap GameController::judgeView() const {
    if (!m_game)
        return {};
    const GameState &state = m_game->state();
    const Question *question = m_game->question();
    const bool blocked = m_game->isBiddingBlocked() && state.phase != Phase::BidStart;
    // Players may answer with a letter, so the judge needs to see it too.
    const auto withLetter = [&state](const QString &answer) {
        const int position = state.options.indexOf(answer);
        return position < 0 ? answer : QString(QChar('A' + position)) + ".  " + answer;
    };
    QStringList wrong;
    if (question)
        for (const QString &answer : question->wrong)
            wrong.append(withLetter(answer));
    return {{"phase", phaseId(state.phase)},
            {"phaseName", phaseText("phase")},
            {"todo", m_setup->translator().get(spinning() ? "todo.spinning"
                                               : blocked  ? "todo.blocked"
                                                          : "todo." + phaseId(state.phase))},
            {"category", drawnCategory()},
            {"question", question ? question->text : QString()},
            {"correct", question ? withLetter(question->correct) : QString()},
            {"wrong", wrong},
            {"music", question && question->isMusic()},
            {"round", state.round},
            {"total", m_game->questionCount()},
            {"blackBoxesLeft", state.blackBoxesLeft}};
}
