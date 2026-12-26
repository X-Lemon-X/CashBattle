#pragma once

#include <QSet>
#include <QString>
#include <QStringList>
#include <QVector>

// Question files are plain UTF-8 text, written by hand:
//
//   # Category
//
//   ? Question text
//   @ sound.wav        (optional, makes it a music question)
//   + correct answer
//   - wrong answer     (exactly three)
//
//   // comment

struct Question {
    static constexpr int WrongAnswers = 3;

    QString category;
    QString text;
    QString correct;
    QStringList wrong;
    QString sound; // as written in the file, relative to it; empty for a normal question
    int line = 0;  // line of the "?" in the file

    bool isMusic() const { return !sound.isEmpty(); }
    // Stable key for the "used" list. Based on category and text, so moving a question in the
    // file keeps it used and editing its text makes it new again.
    QString id() const;
};

// The texts for these live in i18n/*.json under "problem.<name>".
enum class ProblemKind {
    CannotOpen,        // detail: file path
    UnknownLine,       // detail: the line
    NoCategory,        // "?" before any "#"; detail: question text
    EmptyValue,        // marker without text; detail: the marker
    OutsideQuestion,   // "+", "-" or "@" before any "?"; detail: the line
    MissingCorrect,    // detail: question text
    TooManyCorrect,    // detail: question text
    WrongCount,        // not exactly three wrong answers; detail: question text
    DuplicateAnswer,   // detail: the repeated answer
    DuplicateQuestion, // detail: question text; the first one is kept
    MissingSound,      // sound file not found next to the question file; detail: sound name
    BadOldLine         // converter: line cannot be read; detail: the line
};
QString problemKey(ProblemKind kind); // e.g. "problem.missingCorrect"

struct Problem {
    ProblemKind kind;
    int line = 0; // 0 when the problem is about the whole file
    QString detail;
};

struct QuestionSet {
    QVector<Question> questions;    // only correct ones, in file order
    QVector<Problem> problems;      // in line order
    QStringList categories() const; // unique, in file order
};

// `baseDir` is used to check that sound files exist; pass an empty string to skip that check.
// A question with any problem is left out of `questions` and always reported.
QuestionSet parseQuestions(const QString &content, const QString &baseDir = {});
QuestionSet loadQuestions(const QString &path);

// Old one-line format: category; question; correct; wrong; wrong; wrong; sound; used;
struct Conversion {
    QString content; // new format; unreadable lines are kept as "// FIX: ..." comments
    int converted = 0;
    QStringList usedIds; // ids of questions whose used flag was 1
    QVector<Problem> problems;
};
Conversion convertOldFormat(const QString &oldContent);

// List of used questions, kept beside the question file as "<file>.used".
// The question file itself is never written.
class UsedStore {
public:
    explicit UsedStore(const QString &questionFile);
    QSet<QString> load() const;                // empty when the file does not exist
    bool save(const QSet<QString> &ids) const; // atomic (QSaveFile), sorted; false on failure
    QString path() const { return m_path; }

private:
    QString m_path;
};
