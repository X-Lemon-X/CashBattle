#pragma once

#include "game.h"
#include "texts.h"

#include <QObject>
#include <QSettings>
#include <QUrl>
#include <QVariantList>

// Everything chosen on the setup screen. Saved between runs.
class Setup : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString language READ language WRITE setLanguage NOTIFY languageChanged)
    Q_PROPERTY(QVariantMap texts READ texts NOTIFY languageChanged)
    Q_PROPERTY(QString questionFile READ questionFile NOTIFY questionsChanged)
    Q_PROPERTY(QString questionFolder READ questionFolder NOTIFY questionsChanged)
    Q_PROPERTY(QStringList problems READ problems NOTIFY questionsChanged)
    Q_PROPERTY(QString notice READ notice NOTIFY questionsChanged)
    Q_PROPERTY(QVariantList categories READ categories NOTIFY questionsChanged)
    Q_PROPERTY(int availableCount READ availableCount NOTIFY questionsChanged)
    Q_PROPERTY(int usedCount READ usedCount NOTIFY questionsChanged)
    Q_PROPERTY(
        bool includeMusic MEMBER m_includeMusic WRITE setIncludeMusic NOTIFY questionsChanged)
    Q_PROPERTY(QVariantList teams READ teams NOTIFY teamsChanged)
    Q_PROPERTY(int teamCount MEMBER m_teamCount NOTIFY teamsChanged)
    Q_PROPERTY(int answerSeconds MEMBER m_answerSeconds NOTIFY changed)
    Q_PROPERTY(int hintChance MEMBER m_hintChance NOTIFY changed)
    Q_PROPERTY(int blackBoxChance MEMBER m_blackBoxChance NOTIFY changed)
    Q_PROPERTY(int blackBoxCount MEMBER m_blackBoxCount NOTIFY changed)
    Q_PROPERTY(bool fixedOrder MEMBER m_fixedOrder NOTIFY changed)
    Q_PROPERTY(bool optionsWithQuestion MEMBER m_optionsWithQuestion NOTIFY changed)
    Q_PROPERTY(bool mirrored MEMBER m_mirrored NOTIFY changed)
    Q_PROPERTY(bool showNumbers MEMBER m_showNumbers NOTIFY changed)
    Q_PROPERTY(int maxTeams READ maxTeams CONSTANT)

public:
    static constexpr int MinTeams = 2;

    explicit Setup(QObject *parent = nullptr);
    ~Setup() override { save(); }

    QString language() const { return m_language; }
    void setLanguage(const QString &language);
    QVariantMap texts() const { return m_texts.all(); }
    const Texts &translator() const { return m_texts; }

    QString questionFile() const { return m_questionFile; }
    QString questionFolder() const;
    QStringList problems() const;
    QString notice() const { return m_notice; }
    QVariantList categories() const;
    int availableCount() const { return playableQuestions().size(); }
    int usedCount() const;
    void setIncludeMusic(bool include);
    QVariantList teams() const;
    int maxTeams() const { return m_teams.size(); }
    int answerSeconds() const { return m_answerSeconds; }
    bool mirrored() const { return m_mirrored; }
    bool showNumbers() const { return m_showNumbers; }

    GameConfig gameConfig() const;
    QVector<Question> selectedQuestions() const; // chosen categories, used ones included

    Q_INVOKABLE void openFile(const QUrl &file) { openPath(file.toLocalFile()); }
    void openPath(const QString &path); // an old .que file is converted first
    Q_INVOKABLE void reload();
    Q_INVOKABLE void resetUsed();
    Q_INVOKABLE void setCategoryEnabled(const QString &name, bool enabled);
    Q_INVOKABLE void setTeam(int index, const QString &field, const QVariant &value);
    Q_INVOKABLE void save();

    static QString problemText(const Texts &texts, const Problem &problem);

signals:
    void languageChanged();
    void questionsChanged();
    void teamsChanged();
    void changed();

private:
    void restore();
    QVector<Question> playableQuestions() const; // selected and not used
    static QString findExampleFile(const QString &language);

    QSettings m_settings;
    Texts m_texts;
    QString m_language;
    QString m_questionFile;
    QString m_notice;
    QuestionSet m_set;
    QSet<QString> m_used;
    QStringList m_excluded;
    QVector<TeamConfig> m_teams; // always maxTeams() entries, the first m_teamCount play
    bool m_includeMusic = true;
    int m_teamCount = 3;
    int m_answerSeconds = 60;
    int m_hintChance = 10;
    int m_blackBoxChance = 0;
    int m_blackBoxCount = 0;
    bool m_fixedOrder = false;
    bool m_optionsWithQuestion = true;
    bool m_mirrored = false;
    bool m_showNumbers = false;
};

// Converts an old .que file. Refuses to overwrite `newPath`. Returns false on a file error.
bool convertFile(const QString &oldPath, const QString &newPath, Conversion *result);
