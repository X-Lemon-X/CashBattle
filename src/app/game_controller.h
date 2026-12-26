#pragma once

#include "game.h"

#include <QAudioOutput>
#include <QMediaPlayer>
#include <QObject>
#include <QTimer>
#include <QVariantMap>

#include <optional>

class Setup;

// Connects the rules to the two windows: keys, texts, answer clock, sound and the draw animation.
class GameController : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool running READ running NOTIFY changed)
    // Only what players may see. The players window gets nothing else.
    Q_PROPERTY(QVariantMap publicView READ publicView NOTIFY changed)
    Q_PROPERTY(QVariantMap judgeView READ judgeView NOTIFY changed)
    Q_PROPERTY(QVariantMap actions READ actions NOTIFY changed)
    Q_PROPERTY(int secondsLeft READ secondsLeft NOTIFY clockChanged)
    Q_PROPERTY(bool clockRunning READ clockRunning NOTIFY clockChanged)
    Q_PROPERTY(bool spinning READ spinning NOTIFY changed)
    Q_PROPERTY(QString spinText READ spinText NOTIFY spinChanged)
    Q_PROPERTY(QString warning READ warning NOTIFY changed)

public:
    GameController(Setup *setup, QObject *parent = nullptr);

    bool running() const { return m_game.has_value(); }
    QVariantMap publicView() const;
    QVariantMap judgeView() const;
    QVariantMap actions() const;
    int secondsLeft() const { return m_secondsLeft; }
    bool clockRunning() const { return m_clock.isActive(); }
    bool spinning() const { return m_spinStepsLeft > 0; }
    QString spinText() const { return m_spinText; }
    QString warning() const { return m_warning; }

    Q_INVOKABLE void start();
    Q_INVOKABLE void stop();
    Q_INVOKABLE void trigger(const QString &action); // id from actions()
    Q_INVOKABLE bool pressKey(int key);

signals:
    void changed();
    void clockChanged();
    void spinChanged();

private:
    struct Result {
        bool correct;
        int team;
        int amount;
    };

    bool isEnabled(const QString &action) const;
    void perform(const QString &action);
    void afterStep(Phase before);
    void startSpin();
    void spinStep();
    void finishSpin();
    void tick();
    void resetClock();
    void toggleClock();
    void saveUsed();
    QString phaseText(const QString &prefix) const;
    QString labelKey(const QString &action) const;
    QString drawnCategory() const;
    QVariantMap teamAction(int team) const;
    QVariantList publicTeams() const;
    QString resultText() const;

    Setup *m_setup;
    std::optional<Game> m_game;
    std::optional<Result> m_result; // of the round that just ended
    QSet<QString> m_savedUsed;
    QString m_questionFile; // fixed for the whole game
    QString m_warning;
    QTimer m_clock;
    int m_secondsLeft = 0;
    QTimer m_spin;
    int m_spinStepsLeft = 0;
    QStringList m_spinTexts;
    QString m_spinText;
    QAudioOutput m_audioOutput;
    QMediaPlayer m_player;
};
