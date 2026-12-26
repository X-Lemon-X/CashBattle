#include "game.h"

#include <QtTest>

namespace {
constexpr quint32 Seed = 7;

QVector<Question> makeQuestions(int count, const QString &sound = {}) {
    QVector<Question> result;
    for (int i = 0; i < count; ++i) {
        Question question;
        question.category = "Category";
        question.text = "Question " + QString::number(i);
        question.correct = "right";
        question.wrong = QStringList{"a", "b", "c"};
        question.sound = sound;
        result.append(question);
    }
    return result;
}

GameConfig makeConfig(const QVector<int> &money) {
    GameConfig config;
    for (int amount : money)
        config.teams.append({"Team", "#ffffff", amount});
    config.hintChance = 0;
    config.fixedOrder = true;
    config.optionsWithQuestion = false;
    return config;
}

Game makeGame(const QVector<int> &money = {5000, 5000, 5000}, int questions = 5) {
    return Game(makeConfig(money), makeQuestions(questions), {}, Seed);
}

void toBidStart(Game &game) {
    QVERIFY(game.apply(Action::Next));
    QVERIFY(game.apply(Action::Next));
    QCOMPARE(game.state().phase, Phase::BidStart);
}

void toAnswering(Game &game, int team) {
    toBidStart(game);
    QVERIFY(game.pickTeam(team));
    QVERIFY(game.apply(Action::Next));
    QVERIFY(game.apply(Action::Next));
    QCOMPARE(game.state().phase, Phase::Answering);
}

int allMoney(const Game &game) {
    int sum = game.pool();
    for (const TeamState &team : game.state().teams)
        sum += team.money;
    return sum;
}
} // namespace

class TestGame : public QObject {
    Q_OBJECT

private slots:
    void entryFeeIsPaidByTeamsThatCanAfford() {
        Game game = makeGame({5000, 5000, 100});
        toBidStart(game);
        QCOMPARE(game.state().teams[0].money, 4800);
        QCOMPARE(game.state().teams[2].money, 100);
        QCOMPARE(game.pool(), 400);
        QVERIFY(!game.canPickTeam(2));
    }

    void biddingGoesUpByOneStep() {
        Game game = makeGame();
        toBidStart(game);
        QVERIFY(!game.can(Action::Next));
        QVERIFY(game.pickTeam(0));
        QCOMPARE(game.state().teams[0].bid, 300);
        QVERIFY(game.pickTeam(1));
        QCOMPARE(game.state().teams[1].bid, 400);
        QCOMPARE(game.state().activeTeam, 1);
        QCOMPARE(game.pool(), 900);
    }

    void leaderCanCorrectTheBidButNotBelowTheMinimum() {
        Game game = makeGame();
        toBidStart(game);
        game.pickTeam(0);
        QVERIFY(!game.apply(Action::Decrease));
        QVERIFY(game.apply(Action::Increase));
        QCOMPARE(game.state().teams[0].bid, 400);
        QVERIFY(game.apply(Action::Decrease));
        QCOMPARE(game.state().teams[0].bid, 300);
    }

    void leaderKeyShutsOutRivalsOneByOne() {
        Game game = makeGame({5000, 3000, 1000});
        toBidStart(game);
        game.pickTeam(0);
        QVERIFY(game.pickTeam(0));
        QCOMPARE(game.state().teams[0].bid, 1000);
        QVERIFY(!game.canPickTeam(2));
        QVERIFY(game.canPickTeam(1));
        QVERIFY(game.pickTeam(0));
        QCOMPARE(game.state().teams[0].bid, 3000);
        QVERIFY(game.isBiddingBlocked());
        QVERIFY(!game.canPickTeam(0));
        QVERIFY(!game.canPickTeam(1));
        QVERIFY(game.can(Action::Next));
    }

    void allInEndsTheBiddingEvenAgainstRicherTeams() {
        Game game = makeGame({5000, 3000, 1000});
        toBidStart(game);
        game.pickTeam(2);
        QVERIFY(game.pickTeam(2));
        QCOMPARE(game.state().teams[2].money, 0);
        QVERIFY(game.isBiddingBlocked());
        QVERIFY(!game.canPickTeam(0));
    }

    void correctAnswerWinsThePool() {
        Game game = makeGame();
        toAnswering(game, 0);
        QCOMPARE(game.pool(), 700);
        QVERIFY(game.apply(Action::Correct));
        QCOMPARE(game.state().teams[0].money, 5400);
        QCOMPARE(game.state().teams[1].money, 4800);
        QCOMPARE(game.pool(), 0);
        QCOMPARE(game.state().phase, Phase::Idle);
        QCOMPARE(allMoney(game), 15000);
    }

    void wrongAnswerCarriesThePoolOver() {
        Game game = makeGame();
        toAnswering(game, 0);
        QVERIFY(game.apply(Action::Wrong));
        QCOMPARE(game.pool(), 700);
        toAnswering(game, 1);
        QCOMPARE(game.pool(), 1400);
        QVERIFY(game.apply(Action::Correct));
        QCOMPARE(game.pool(), 0);
        QCOMPARE(allMoney(game), 15000);
    }

    void judgeCanAddToThePoolAndTakeOnlyThatBack() {
        Game game = makeGame();
        toAnswering(game, 0);
        game.apply(Action::Wrong);
        game.apply(Action::Next);
        QVERIFY(game.apply(Action::ExtraPool));
        QVERIFY(!game.apply(Action::Decrease));
        game.apply(Action::Increase);
        QCOMPARE(game.pool(), 800);
        QVERIFY(game.apply(Action::Decrease));
        QVERIFY(!game.apply(Action::Decrease));
        QVERIFY(game.apply(Action::Next));
        QCOMPARE(game.state().phase, Phase::BidStart);
    }

    void optionsHoldAllFourAnswersAndAreShownOnce() {
        Game game = makeGame();
        toAnswering(game, 0);
        QVERIFY(game.apply(Action::UseHint));
        QStringList options = game.state().options;
        options.sort();
        QCOMPARE(options, QStringList({"a", "b", "c", "right"}));
        QVERIFY(!game.apply(Action::UseHint));
    }

    void optionsCanComeWithTheQuestionAndAHintRemovesTwoWrongOnes() {
        GameConfig config = makeConfig({5000, 5000});
        config.optionsWithQuestion = true;
        for (quint32 seed = 0; seed < 50; ++seed) {
            Game game(config, makeQuestions(2), {}, seed);
            toAnswering(game, 0);
            QCOMPARE(game.state().options.size(), 4);
            QVERIFY(!game.state().options.contains(""));
            QVERIFY(game.apply(Action::UseHint));
            QCOMPARE(game.state().options.size(), 4);
            QCOMPARE(game.state().options.count(""), 2);
            QVERIFY(game.state().options.contains("right"));
            QVERIFY(!game.apply(Action::UseHint));
            game.apply(Action::Wrong);
            toAnswering(game, 0);
            QVERIFY(game.can(Action::UseHint));
        }
    }

    void moneyTakenWhileAnsweringCanBeGivenBackOnlyOnce() {
        Game game = makeGame();
        toAnswering(game, 0);
        QVERIFY(!game.apply(Action::Increase));
        QVERIFY(game.apply(Action::Decrease));
        QCOMPARE(game.state().teams[0].money, 4600);
        QCOMPARE(game.pool(), 700);
        QVERIFY(game.apply(Action::Increase));
        QVERIFY(!game.apply(Action::Increase));
    }

    void penaltyIsLimitedToTheStartingMoney() {
        Game game = makeGame();
        QVERIFY(game.apply(Action::Penalty));
        QVERIFY(!game.apply(Action::Decrease));
        QVERIFY(game.pickTeam(1));
        QVERIFY(game.apply(Action::Decrease));
        QCOMPARE(game.state().teams[1].money, 4900);
        QVERIFY(game.apply(Action::Increase));
        QVERIFY(!game.apply(Action::Increase));
        QVERIFY(game.apply(Action::Next));
        QCOMPARE(game.state().phase, Phase::Category);
        QCOMPARE(game.state().activeTeam, -1);
    }

    void auctionWinnerPaysAndOthersGetMoneyBack() {
        Game game = makeGame();
        QVERIFY(game.apply(Action::AuctionHint));
        QCOMPARE(game.question(), nullptr);
        game.pickTeam(0);
        QCOMPARE(game.state().teams[0].bid, 100);
        game.pickTeam(1);
        QCOMPARE(game.pool(), 0);
        QVERIFY(game.apply(Action::Next));
        QCOMPARE(game.state().teams[0].money, 5000);
        QCOMPARE(game.state().teams[1].money, 4800);
        QCOMPARE(game.pool(), 0);
        QCOMPARE(game.state().remaining.size(), 5);
    }

    void auctionCanEndWithoutBids() {
        Game game = makeGame();
        game.apply(Action::AuctionBlackBox);
        QVERIFY(game.apply(Action::Next));
        QCOMPARE(game.state().phase, Phase::Idle);
        QCOMPARE(allMoney(game), 15000);
    }

    void blackBoxesAreDrawnOnlyWhileAnyAreLeft() {
        GameConfig config = makeConfig({5000, 5000});
        config.blackBoxChance = 100;
        config.blackBoxCount = 1;
        Game game(config, makeQuestions(3), {}, Seed);
        game.apply(Action::Next);
        QCOMPARE(game.state().item, AuctionItem::BlackBox);
        game.apply(Action::Next);
        game.apply(Action::Next);
        QCOMPARE(game.state().phase, Phase::Category);
    }

    void teamBelowTheMinimumIsOut() {
        Game game = makeGame({5000, 400, 5000});
        toAnswering(game, 0);
        game.apply(Action::Correct);
        QVERIFY(game.isOut(1));
        QCOMPARE(game.state().phase, Phase::Idle);
    }

    void lastTeamStandingCanStillPlay() {
        Game game = makeGame({1000, 100, 100});
        toAnswering(game, 0);
        QVERIFY(game.apply(Action::Wrong));
        QCOMPARE(game.state().teams[0].money, 700);
        QCOMPARE(game.state().phase, Phase::Idle);
    }

    void gameEndsWhenNobodyCanPay() {
        Game game = makeGame({500, 400});
        toAnswering(game, 0);
        QVERIFY(game.apply(Action::Wrong));
        QCOMPARE(game.state().phase, Phase::Finished);
    }

    void gameEndsWithoutQuestions() {
        Game game = makeGame({5000, 5000}, 1);
        toAnswering(game, 0);
        QVERIFY(game.apply(Action::Correct));
        QCOMPARE(game.state().phase, Phase::Finished);
        QVERIFY(!game.can(Action::Next));
        QVERIFY(game.apply(Action::Undo));
        QCOMPARE(game.state().phase, Phase::Answering);
    }

    void musicPlaysBeforeTheQuestion() {
        Game game(makeConfig({5000, 5000}), makeQuestions(1, "x.wav"), {}, Seed);
        toBidStart(game);
        game.pickTeam(0);
        game.apply(Action::Next);
        QVERIFY(game.state().used.isEmpty());
        QVERIFY(game.apply(Action::Next));
        QCOMPARE(game.state().phase, Phase::Music);
        QCOMPARE(game.state().used.size(), 1);
        QVERIFY(game.apply(Action::Next));
        QCOMPARE(game.state().phase, Phase::Answering);
    }

    void usedQuestionsAreSkippedAndUndoGivesThemBack() {
        const QVector<Question> questions = makeQuestions(2);
        Game game(makeConfig({5000, 5000}), questions, {questions[0].id()}, Seed);
        QCOMPARE(game.questionCount(), 1);
        toAnswering(game, 0);
        QCOMPARE(game.question()->text, questions[1].text);
        QCOMPARE(game.state().used.size(), 2);
        game.apply(Action::Undo);
        QCOMPARE(game.state().used.size(), 1);
    }

    void undoReturnsToTheVeryStart() {
        Game game = makeGame();
        toAnswering(game, 0);
        game.apply(Action::UseHint);
        game.apply(Action::Wrong);
        while (game.can(Action::Undo))
            QVERIFY(game.apply(Action::Undo));
        QCOMPARE(game.state().phase, Phase::Idle);
        QCOMPARE(game.state().teams[0].money, 5000);
        QCOMPARE(game.state().remaining.size(), 5);
        QCOMPARE(game.pool(), 0);
    }

    // Random button mashing: no money appears from nowhere, nothing goes below zero, and there
    // is always a way forward until the game is finished.
    void randomPlayKeepsTheRules() {
        const QVector<Action> all = {Action::Next,
                                     Action::Penalty,
                                     Action::ExtraPool,
                                     Action::AuctionHint,
                                     Action::AuctionBlackBox,
                                     Action::Increase,
                                     Action::Decrease,
                                     Action::UseHint,
                                     Action::Correct,
                                     Action::Wrong,
                                     Action::Undo};
        for (quint32 seed = 0; seed < 300; ++seed) {
            QRandomGenerator random(seed);
            QVector<int> money;
            for (int i = 0, count = 2 + random.bounded(4); i < count; ++i)
                money.append(random.bounded(30) * 100 + 300);
            GameConfig config = makeConfig(money);
            config.hintChance = 20;
            config.fixedOrder = false;
            Game game(config, makeQuestions(8), {}, seed);
            for (int step = 0; step < 400; ++step) {
                const int team = random.bounded(int(money.size()));
                const int choice = random.bounded(int(all.size()) + 4);
                if (choice < all.size())
                    game.apply(all[choice]);
                else
                    game.pickTeam(team);
                for (const TeamState &state : game.state().teams)
                    QVERIFY(state.money >= 0 && state.bid >= 0);
                bool canMove = game.state().phase == Phase::Finished;
                for (Action action : {Action::Next, Action::Correct, Action::Increase})
                    canMove = canMove || game.can(action);
                for (int i = 0; i < money.size(); ++i)
                    canMove = canMove || game.canPickTeam(i);
                QVERIFY2(canMove,
                         qPrintable(QString("stuck, seed %1 step %2").arg(seed).arg(step)));
            }
        }
    }
};

QTEST_GUILESS_MAIN(TestGame)
#include "test_game.moc"
