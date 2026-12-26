#pragma once

#include "questions.h"

#include <QRandomGenerator>
#include <QStack>
#include <QString>
#include <QVector>

struct TeamConfig {
    QString name;
    QString color;
    int money = 5000;
};

struct GameConfig {
    QVector<TeamConfig> teams;
    int hintChance = 10;    // percent, a hint is auctioned instead of a question
    int blackBoxChance = 0; // percent
    int blackBoxCount = 0;  // black boxes that may be drawn at random
    bool fixedOrder = false;
    bool optionsWithQuestion = true; // four answers at once; a hint then removes two wrong ones
};

enum class Phase {
    Idle,      // between rounds
    Penalty,   // the judge takes money from teams
    Category,  // category drawn
    ExtraPool, // the judge adds money to the pool
    BidStart,  // everybody paid the entry, nobody has bid yet
    Bidding,
    Sold,
    Music, // sound of a music question is playing
    Answering,
    Auction, // a hint or a black box is sold
    Finished
};

enum class AuctionItem { None, Hint, BlackBox };

enum class Action {
    Next, // the main step forward, its meaning depends on the phase
    Penalty,
    ExtraPool,
    AuctionHint,
    AuctionBlackBox,
    Increase,
    Decrease,
    UseHint, // shows the four answers, or removes two wrong ones when they are already shown
    Correct,
    Wrong,
    Undo
};

struct TeamState {
    int money = 0;
    int bid = 0;
    int total() const { return money + bid; }
};

struct GameState {
    Phase phase = Phase::Idle;
    QVector<TeamState> teams;
    QVector<int> remaining; // indexes of questions not drawn yet
    QSet<QString> used;     // ids of questions already shown to players
    int question = -1;      // index of the current question
    AuctionItem item = AuctionItem::None;
    int activeTeam = -1; // leader, answering team, or the team being penalised
    int carriedPool = 0; // money left from wrong answers and added by the judge
    int minCarriedPool = 0;
    int previousBid = 0;
    int blackBoxesLeft = 0;
    int round = 0;            // questions drawn so far
    QVector<int> moneyLimits; // money may be given back only up to this
    QStringList options;      // four shuffled answers, empty until shown; "" is a removed one
    bool hintUsed = false;
};

// The rules of the game, without any window, sound or clock.
class Game {
public:
    static constexpr int Step = 100;
    static constexpr int EntryFee = 200;
    static constexpr int MinMoney = 300; // a team with less is out after the round

    Game(GameConfig config, QVector<Question> questions, QSet<QString> used, quint32 seed);

    const GameState &state() const { return m_state; }
    const GameConfig &config() const { return m_config; }
    const Question *question() const; // nullptr during auctions and between rounds
    int questionCount() const { return m_playable; }
    int pool() const;
    int highestBid() const;
    bool isBiddingBlocked() const; // nobody can outbid the leader any more
    bool isOut(int team) const;

    bool can(Action action) const;
    bool apply(Action action); // false (and no change) when the action is not possible now
    // Team key: choose the team (penalty), take the lead, or raise the leader's own bid.
    bool canPickTeam(int team) const;
    bool pickTeam(int team);
    // What the leader's bid would become after pickTeam(team).
    int bidAfterPick(int team) const;

private:
    void next();
    void draw();
    void startAuction(AuctionItem item);
    void startBidding();
    void showQuestion();
    void showOptions();
    void removeTwoOptions();
    void changeMoney(int amount);
    void finishAnswer(bool correct);
    void finishAuction();
    void endRound();
    bool canChangeMoney(int amount) const;
    bool canPlayRound() const;
    bool isBidPhase() const;

    GameConfig m_config;
    QVector<Question> m_questions;
    int m_playable = 0;
    QRandomGenerator m_random;
    GameState m_state;
    QStack<GameState> m_history;
};
