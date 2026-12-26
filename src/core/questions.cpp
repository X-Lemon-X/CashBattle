#include "questions.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QSaveFile>

#include <algorithm>

namespace {

constexpr QChar ByteOrderMark(0xFEFF);
constexpr QChar CategoryMarker(u'#');
constexpr QChar QuestionMarker(u'?');
constexpr QChar SoundMarker(u'@');
constexpr QChar CorrectMarker(u'+');
constexpr QChar WrongMarker(u'-');
const QString Markers = QStringLiteral("#?@+-");
const QString CommentPrefix = QStringLiteral("//");

constexpr QChar OldSeparator(u';');
// category; question; correct; wrong answers
constexpr int OldTextFields = 3 + Question::WrongAnswers;
constexpr int OldSoundIndex = OldTextFields;
const QString OldSoundTemplate = QStringLiteral("sounds/%1.wav");
const QString OldUsedFlag = QStringLiteral("1");
const QString OldUnusedFlag = QStringLiteral("0");

const QString FixPrefix = QStringLiteral("// FIX: ");
const QString FixExplanation = QStringLiteral(
    "// These lines could not be converted. Correct them and write them in the new format:");
const QString UsedSuffix = QStringLiteral(".used");
const QString UsedHeader = QStringLiteral(
    "// Used questions, managed by CashBattle. Delete this file to use all questions again.");

QStringList splitLines(QString content) {
    if (content.startsWith(ByteOrderMark))
        content.remove(0, 1);
    return content.split(u'\n');
}

class Parser {
public:
    explicit Parser(const QString &baseDir) : m_baseDir(baseDir) {}

    void readLine(const QString &rawLine, int number) {
        const QString line = rawLine.trimmed();
        if (line.isEmpty() || line.startsWith(CommentPrefix))
            return;
        const QChar marker = line.front();
        if (!Markers.contains(marker)) {
            report(ProblemKind::UnknownLine, number, line);
            return;
        }
        const QString value = line.mid(1).trimmed();
        if (marker == CategoryMarker)
            startCategory(value, number);
        else if (marker == QuestionMarker)
            startQuestion(value, number);
        else
            readQuestionPart(marker, value, line, number);
    }

    QuestionSet finish() {
        closeQuestion();
        std::stable_sort(
            m_result.problems.begin(), m_result.problems.end(),
            [](const Problem &left, const Problem &right) { return left.line < right.line; });
        return m_result;
    }

private:
    struct Draft {
        Question question;
        QStringList answers; // all of them, to find repeats
        int correctCount = 0;
        bool broken = false;
    };

    void report(ProblemKind kind, int line, const QString &detail) {
        m_result.problems.append({kind, line, detail});
    }

    void reportQuestion(ProblemKind kind, const QString &detail) {
        report(kind, m_draft.question.line, detail);
        m_draft.broken = true;
    }

    void reportEmpty(QChar marker, int number) {
        report(ProblemKind::EmptyValue, number, QString(marker));
    }

    void startCategory(const QString &name, int number) {
        closeQuestion();
        if (name.isEmpty())
            reportEmpty(CategoryMarker, number);
        m_category = name;
    }

    void startQuestion(const QString &text, int number) {
        closeQuestion();
        m_draft = {};
        m_draft.question.category = m_category;
        m_draft.question.text = text;
        m_draft.question.line = number;
        m_inQuestion = true;
        if (text.isEmpty()) {
            reportEmpty(QuestionMarker, number);
            m_draft.broken = true;
        }
        if (m_category.isEmpty())
            reportQuestion(ProblemKind::NoCategory, text);
    }

    void readQuestionPart(QChar marker, const QString &value, const QString &line, int number) {
        if (value.isEmpty()) {
            reportEmpty(marker, number);
            m_draft.broken = true;
        } else if (!m_inQuestion) {
            report(ProblemKind::OutsideQuestion, number, line);
        } else if (marker == SoundMarker) {
            // A second sound would silently replace the first one.
            if (m_draft.question.isMusic())
                report(ProblemKind::UnknownLine, number, line);
            else
                m_draft.question.sound = value;
        } else {
            addAnswer(marker, value);
        }
    }

    void addAnswer(QChar marker, const QString &value) {
        m_draft.answers.append(value);
        if (marker == CorrectMarker) {
            m_draft.question.correct = value;
            ++m_draft.correctCount;
        } else {
            m_draft.question.wrong.append(value);
        }
    }

    void closeQuestion() {
        if (!m_inQuestion)
            return;
        m_inQuestion = false;
        checkAnswers();
        checkSound();
        const Question &question = m_draft.question;
        const QString id = question.id();
        if (m_acceptedIds.contains(id))
            reportQuestion(ProblemKind::DuplicateQuestion, question.text);
        if (m_draft.broken)
            return;
        m_acceptedIds.insert(id);
        m_result.questions.append(question);
    }

    void checkAnswers() {
        const QString &text = m_draft.question.text;
        if (m_draft.correctCount == 0)
            reportQuestion(ProblemKind::MissingCorrect, text);
        if (m_draft.correctCount > 1)
            reportQuestion(ProblemKind::TooManyCorrect, text);
        if (m_draft.question.wrong.size() != Question::WrongAnswers)
            reportQuestion(ProblemKind::WrongCount, text);
        QSet<QString> seen;
        QSet<QString> reported;
        for (const QString &answer : std::as_const(m_draft.answers)) {
            const QString key = answer.toCaseFolded();
            if (seen.contains(key) && !reported.contains(key)) {
                reportQuestion(ProblemKind::DuplicateAnswer, answer);
                reported.insert(key);
            }
            seen.insert(key);
        }
    }

    void checkSound() {
        const QString &sound = m_draft.question.sound;
        if (m_baseDir.isEmpty() || sound.isEmpty())
            return;
        if (!QFileInfo(QDir(m_baseDir), sound).isFile())
            reportQuestion(ProblemKind::MissingSound, sound);
    }

    QString m_baseDir;
    QString m_category;
    QuestionSet m_result;
    QSet<QString> m_acceptedIds;
    Draft m_draft;
    bool m_inQuestion = false;
};

struct OldQuestion {
    Question question;
    bool used = false;
};

bool isUsedFlag(const QString &field) {
    return field == OldUsedFlag || field == OldUnusedFlag;
}

// Position of the used flag, or -1 when the line has no valid layout. Hand-written lines often
// lack the whole sound field, which moves the flag one place to the left.
int findUsedFlag(const QStringList &fields) {
    const int regular = OldSoundIndex + 1;
    // After the flag there may be only one more field: empty or a comment.
    for (const int index : {regular, OldSoundIndex}) {
        const bool fits = fields.size() > index && fields.size() <= index + 2;
        if (fits && isUsedFlag(fields[index]))
            return index;
    }
    return -1;
}

bool readOldLine(const QString &line, OldQuestion &out) {
    QStringList fields = line.split(OldSeparator);
    for (QString &field : fields)
        field = field.trimmed();
    const int usedIndex = findUsedFlag(fields);
    if (usedIndex < 0 || fields.mid(0, OldTextFields).contains(QString()))
        return false;
    out.question.category = fields[0];
    out.question.text = fields[1];
    out.question.correct = fields[2];
    out.question.wrong = fields.mid(3, Question::WrongAnswers);
    if (usedIndex > OldSoundIndex && !fields[OldSoundIndex].isEmpty())
        out.question.sound = OldSoundTemplate.arg(fields[OldSoundIndex]);
    out.used = fields[usedIndex] == OldUsedFlag;
    return true;
}

QString markedLine(QChar marker, const QString &value) {
    return marker + QStringLiteral(" ") + value + u'\n';
}

QString formatQuestion(const Question &question) {
    QString block = markedLine(QuestionMarker, question.text);
    if (question.isMusic())
        block += markedLine(SoundMarker, question.sound);
    block += markedLine(CorrectMarker, question.correct);
    for (const QString &answer : question.wrong)
        block += markedLine(WrongMarker, answer);
    return block;
}

// Keeps categories in order of first appearance, even when the old file returns to one later.
class Writer {
public:
    void add(const Question &question) {
        if (!m_blocks.contains(question.category))
            m_categories.append(question.category);
        m_blocks[question.category].append(formatQuestion(question));
    }

    void addUnreadable(const QString &line) { m_unreadable.append(FixPrefix + line + u'\n'); }

    QString content() const {
        QStringList sections;
        for (const QString &category : m_categories) {
            sections.append(markedLine(CategoryMarker, category));
            sections.append(m_blocks.value(category));
        }
        if (!m_unreadable.isEmpty())
            sections.append(FixExplanation + u'\n' + m_unreadable.join(QString()));
        return sections.join(u'\n');
    }

private:
    QStringList m_categories;
    QHash<QString, QStringList> m_blocks;
    QStringList m_unreadable;
};

} // namespace

QString Question::id() const {
    // Simplified separately, so that the separator survives.
    const QString key = category.simplified() + u'\n' + text.simplified();
    const QByteArray hash =
        QCryptographicHash::hash(key.toCaseFolded().toUtf8(), QCryptographicHash::Sha1);
    return QString::fromLatin1(hash.toHex());
}

QString problemKey(ProblemKind kind) {
    const auto name = [kind]() -> const char * {
        switch (kind) {
        case ProblemKind::CannotOpen:
            return "cannotOpen";
        case ProblemKind::UnknownLine:
            return "unknownLine";
        case ProblemKind::NoCategory:
            return "noCategory";
        case ProblemKind::EmptyValue:
            return "emptyValue";
        case ProblemKind::OutsideQuestion:
            return "outsideQuestion";
        case ProblemKind::MissingCorrect:
            return "missingCorrect";
        case ProblemKind::TooManyCorrect:
            return "tooManyCorrect";
        case ProblemKind::WrongCount:
            return "wrongCount";
        case ProblemKind::DuplicateAnswer:
            return "duplicateAnswer";
        case ProblemKind::DuplicateQuestion:
            return "duplicateQuestion";
        case ProblemKind::MissingSound:
            return "missingSound";
        case ProblemKind::BadOldLine:
            return "badOldLine";
        }
        return "";
    };
    return QStringLiteral("problem.") + QLatin1String(name());
}

QStringList QuestionSet::categories() const {
    QStringList names;
    for (const Question &question : questions) {
        if (!names.contains(question.category))
            names.append(question.category);
    }
    return names;
}

QuestionSet parseQuestions(const QString &content, const QString &baseDir) {
    Parser parser(baseDir);
    int number = 0;
    for (const QString &line : splitLines(content))
        parser.readLine(line, ++number);
    return parser.finish();
}

QuestionSet loadQuestions(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        QuestionSet failed;
        failed.problems.append({ProblemKind::CannotOpen, 0, path});
        return failed;
    }
    return parseQuestions(QString::fromUtf8(file.readAll()), QFileInfo(path).absolutePath());
}

Conversion convertOldFormat(const QString &oldContent) {
    Conversion result;
    Writer writer;
    int number = 0;
    for (QString line : splitLines(oldContent)) {
        ++number;
        if (line.endsWith(u'\r'))
            line.chop(1);
        if (line.trimmed().isEmpty())
            continue;
        OldQuestion old;
        if (!readOldLine(line, old)) {
            writer.addUnreadable(line);
            result.problems.append({ProblemKind::BadOldLine, number, line});
            continue;
        }
        writer.add(old.question);
        ++result.converted;
        if (old.used)
            result.usedIds.append(old.question.id());
    }
    result.content = writer.content();
    return result;
}

UsedStore::UsedStore(const QString &questionFile) : m_path(questionFile + UsedSuffix) {}

QSet<QString> UsedStore::load() const {
    QSet<QString> ids;
    QFile file(m_path);
    if (!file.open(QIODevice::ReadOnly))
        return ids;
    for (const QString &rawLine : splitLines(QString::fromUtf8(file.readAll()))) {
        const QString line = rawLine.trimmed();
        if (!line.isEmpty() && !line.startsWith(CommentPrefix))
            ids.insert(line);
    }
    return ids;
}

bool UsedStore::save(const QSet<QString> &ids) const {
    QSaveFile file(m_path);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    QStringList lines(ids.cbegin(), ids.cend());
    lines.sort();
    lines.prepend(UsedHeader);
    file.write((lines.join(u'\n') + u'\n').toUtf8());
    return file.commit();
}
