#include "setup.h"

#include <QCoreApplication>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QLocale>
#include <QSaveFile>
#include <QStandardPaths>

#include <algorithm>

namespace {
const QStringList TeamColors = {"#2f7bff", "#1fbf6b", "#f5b921", "#e5484d", "#a855f7"};
constexpr auto OldFormatSuffix = "que";

// An AppImage is read-only, but the list of used questions is saved beside the question file and
// people start by editing the example. So give them a copy in their documents.
QString writableExample(const QString &folder, const QString &name) {
    if (QFileInfo(folder).isWritable())
        return folder + "/" + name;
    const QString target =
        QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + "/CashBattle";
    QDirIterator files(folder, QDir::Files, QDirIterator::Subdirectories);
    while (files.hasNext()) {
        const QString source = files.next();
        const QString copy = target + "/" + QDir(folder).relativeFilePath(source);
        QDir().mkpath(QFileInfo(copy).path());
        if (QFile::copy(source, copy)) // never overwrites
            QFile::setPermissions(copy, QFile::permissions(copy) | QFile::WriteOwner);
    }
    return target + "/" + name;
}
} // namespace

bool convertFile(const QString &oldPath, const QString &newPath, Conversion *result) {
    QFile input(oldPath);
    if (QFile::exists(newPath) || !input.open(QIODevice::ReadOnly))
        return false;
    *result = convertOldFormat(QString::fromUtf8(input.readAll()));
    QSaveFile output(newPath);
    if (!output.open(QIODevice::WriteOnly))
        return false;
    output.write(result->content.toUtf8());
    if (!output.commit())
        return false;
    const QSet<QString> used(result->usedIds.begin(), result->usedIds.end());
    return used.isEmpty() || UsedStore(newPath).save(used);
}

Setup::Setup(QObject *parent) : QObject(parent) {
    const bool polish = QLocale::system().language() == QLocale::Polish;
    setLanguage(m_settings.value("language", polish ? "pl" : "en").toString());
    restore();
    const QString file = m_settings.value("questionFile").toString();
    m_questionFile = QFile::exists(file) ? file : findExampleFile(m_language);
    reload();
}

void Setup::restore() {
    m_excluded = m_settings.value("excludedCategories").toStringList();
    m_includeMusic = m_settings.value("includeMusic", m_includeMusic).toBool();
    m_answerSeconds = m_settings.value("answerSeconds", m_answerSeconds).toInt();
    m_hintChance = m_settings.value("hintChance", m_hintChance).toInt();
    m_blackBoxChance = m_settings.value("blackBoxChance", m_blackBoxChance).toInt();
    m_blackBoxCount = m_settings.value("blackBoxCount", m_blackBoxCount).toInt();
    m_fixedOrder = m_settings.value("fixedOrder", m_fixedOrder).toBool();
    m_optionsWithQuestion = m_settings.value("optionsWithQuestion", m_optionsWithQuestion).toBool();
    m_mirrored = m_settings.value("mirrored", m_mirrored).toBool();
    m_showNumbers = m_settings.value("showNumbers", m_showNumbers).toBool();

    m_settings.beginReadArray("teams");
    for (int i = 0; i < TeamColors.size(); ++i) {
        m_settings.setArrayIndex(i);
        // An empty name means "the default name in the current language".
        m_teams.append({m_settings.value("name").toString(),
                        m_settings.value("color", TeamColors[i]).toString(),
                        m_settings.value("money", TeamConfig().money).toInt()});
    }
    m_settings.endArray();
    m_teamCount =
        std::clamp(m_settings.value("teamCount", m_teamCount).toInt(), MinTeams, maxTeams());
}

void Setup::save() {
    m_settings.setValue("language", m_language);
    m_settings.setValue("questionFile", m_questionFile);
    m_settings.setValue("excludedCategories", m_excluded);
    m_settings.setValue("includeMusic", m_includeMusic);
    m_settings.setValue("answerSeconds", m_answerSeconds);
    m_settings.setValue("hintChance", m_hintChance);
    m_settings.setValue("blackBoxChance", m_blackBoxChance);
    m_settings.setValue("blackBoxCount", m_blackBoxCount);
    m_settings.setValue("fixedOrder", m_fixedOrder);
    m_settings.setValue("optionsWithQuestion", m_optionsWithQuestion);
    m_settings.setValue("mirrored", m_mirrored);
    m_settings.setValue("showNumbers", m_showNumbers);
    m_settings.setValue("teamCount", m_teamCount);
    m_settings.beginWriteArray("teams", m_teams.size());
    for (int i = 0; i < m_teams.size(); ++i) {
        m_settings.setArrayIndex(i);
        m_settings.setValue("name", m_teams[i].name);
        m_settings.setValue("color", m_teams[i].color);
        m_settings.setValue("money", m_teams[i].money);
    }
    m_settings.endArray();
}

void Setup::setLanguage(const QString &language) {
    if (language == m_language)
        return;
    m_language = Texts::languages().contains(language) ? language : Texts::languages().last();
    m_texts.load(m_language);
    emit languageChanged();
    emit teamsChanged();
    emit questionsChanged();
}

QString Setup::findExampleFile(const QString &language) {
    const QString name = "questions/example-" + language + ".txt";
    // Next to the program (release), one level up (build folder), current folder.
    const QString program = QCoreApplication::applicationDirPath();
    for (const QString &folder : {program, program + "/..", QDir::currentPath()})
        if (QFile::exists(folder + "/" + name))
            return writableExample(QDir::cleanPath(folder + "/questions"),
                                   QFileInfo(name).fileName());
    return {};
}

QString Setup::questionFolder() const {
    return QUrl::fromLocalFile(QFileInfo(m_questionFile).absolutePath()).toString();
}

void Setup::openPath(const QString &path) {
    m_notice.clear();
    m_questionFile = path;
    const QFileInfo info(path);
    if (info.suffix().toLower() == OldFormatSuffix) {
        m_questionFile = info.path() + "/" + info.completeBaseName() + ".txt";
        Conversion conversion;
        if (QFile::exists(m_questionFile))
            m_notice = m_texts.get("setup.convertExists", {m_questionFile});
        else if (convertFile(path, m_questionFile, &conversion))
            m_notice = m_texts.get("setup.converted",
                                   {QString::number(conversion.converted), m_questionFile,
                                    QString::number(conversion.problems.size())});
        else
            m_notice = m_texts.get("setup.convertFailed", {m_questionFile});
    }
    m_excluded.clear();
    reload();
}

void Setup::reload() {
    m_set = m_questionFile.isEmpty() ? QuestionSet() : loadQuestions(m_questionFile);
    m_used = UsedStore(m_questionFile).load();
    emit questionsChanged();
}

void Setup::resetUsed() {
    if (!UsedStore(m_questionFile).save({}))
        m_notice = m_texts.get("warning.usedNotSaved", {UsedStore(m_questionFile).path()});
    reload();
}

QString Setup::problemText(const Texts &texts, const Problem &problem) {
    const QString text = texts.get(problemKey(problem.kind), {problem.detail});
    return problem.line > 0
               ? texts.get("problem.line", {QString::number(problem.line)}) + " " + text
               : text;
}

QStringList Setup::problems() const {
    QStringList result;
    for (const Problem &problem : m_set.problems)
        result.append(problemText(m_texts, problem));
    return result;
}

QVariantList Setup::categories() const {
    QVariantList result;
    for (const QString &name : m_set.categories()) {
        const auto left = std::count_if(
            m_set.questions.begin(), m_set.questions.end(), [&](const Question &question) {
                return question.category == name && !m_used.contains(question.id()) &&
                       (m_includeMusic || !question.isMusic());
            });
        result.append(QVariantMap{
            {"name", name}, {"count", int(left)}, {"enabled", !m_excluded.contains(name)}});
    }
    return result;
}

void Setup::setCategoryEnabled(const QString &name, bool enabled) {
    m_excluded.removeAll(name);
    if (!enabled)
        m_excluded.append(name);
    emit questionsChanged();
}

void Setup::setIncludeMusic(bool include) {
    m_includeMusic = include;
    emit questionsChanged();
}

QVector<Question> Setup::selectedQuestions() const {
    QVector<Question> result;
    for (const Question &question : m_set.questions)
        if (!m_excluded.contains(question.category) && (m_includeMusic || !question.isMusic()))
            result.append(question);
    return result;
}

QVector<Question> Setup::playableQuestions() const {
    QVector<Question> result = selectedQuestions();
    result.removeIf([this](const Question &question) { return m_used.contains(question.id()); });
    return result;
}

int Setup::usedCount() const {
    return std::count_if(m_set.questions.begin(), m_set.questions.end(),
                         [this](const Question &q) { return m_used.contains(q.id()); });
}

QVariantList Setup::teams() const {
    QVariantList result;
    for (int i = 0; i < m_teams.size(); ++i) {
        const TeamConfig &team = m_teams[i];
        const QString fallback = m_texts.get("team.default" + QString::number(i + 1));
        result.append(QVariantMap{{"name", team.name.isEmpty() ? fallback : team.name},
                                  {"color", team.color},
                                  {"money", team.money}});
    }
    return result;
}

void Setup::setTeam(int index, const QString &field, const QVariant &value) {
    TeamConfig &team = m_teams[index];
    if (field == "name")
        team.name = value.toString().trimmed();
    else if (field == "color")
        team.color = value.toString();
    else if (field == "money")
        team.money = value.toInt();
    emit teamsChanged();
}

GameConfig Setup::gameConfig() const {
    GameConfig config;
    const QVariantList named = teams();
    for (int i = 0; i < m_teamCount; ++i)
        config.teams.append(
            {named[i].toMap()["name"].toString(), m_teams[i].color, m_teams[i].money});
    config.hintChance = m_hintChance;
    config.blackBoxChance = m_blackBoxChance;
    config.blackBoxCount = m_blackBoxCount;
    config.fixedOrder = m_fixedOrder;
    config.optionsWithQuestion = m_optionsWithQuestion;
    return config;
}
