#include "questions.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

namespace {

const QString Answers = QStringLiteral("+ yes\n- no\n- maybe\n- never\n");

QString validQuestion(const QString &text) {
    return "? " + text + "\n" + Answers;
}

QVector<ProblemKind> kinds(const QVector<Problem> &problems) {
    QVector<ProblemKind> result;
    for (const Problem &problem : problems)
        result.append(problem.kind);
    return result;
}

QVector<int> lines(const QVector<Problem> &problems) {
    QVector<int> result;
    for (const Problem &problem : problems)
        result.append(problem.line);
    return result;
}

void writeFile(const QString &path, const QByteArray &data) {
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(data);
}

} // namespace

class TestQuestions : public QObject {
    Q_OBJECT

private slots:
    void parsesNormalAndMusicQuestion() {
        const QuestionSet set = parseQuestions("#Food\n\n?Soup?\n@ a.wav\n+hot\n-a\n-b\n-c\n");
        QVERIFY(set.problems.isEmpty());
        QCOMPARE(set.questions.size(), 1);
        const Question &question = set.questions.first();
        QCOMPARE(question.category, "Food");
        QCOMPARE(question.text, "Soup?");
        QCOMPARE(question.correct, "hot");
        QCOMPARE(question.wrong, QStringList({"a", "b", "c"}));
        QCOMPARE(question.sound, "a.wav");
        QCOMPARE(question.line, 3);
        QVERIFY(question.isMusic());
    }

    void toleratesBomCrlfTabsCommentsAndSemicolons() {
        const QString content = QString(QChar(0xFEFF)) +
                                "# A; B\r\n\t? one; two\r\n// note\r\n\r\n+\tx;y\r\n- a\r\n"
                                "  // another\r\n- b\r\n- c\r\n";
        const QuestionSet set = parseQuestions(content);
        QVERIFY(set.problems.isEmpty());
        QCOMPARE(set.questions.size(), 1);
        QCOMPARE(set.questions.first().category, "A; B");
        QCOMPARE(set.questions.first().text, "one; two");
        QCOMPARE(set.questions.first().correct, "x;y");
    }

    void reportsProblem_data() {
        QTest::addColumn<QString>("content");
        QTest::addColumn<int>("kind");
        QTest::addColumn<int>("line");
        QTest::addColumn<int>("accepted");
        const auto row = [](const char *name, const QString &content, ProblemKind kind, int line,
                            int accepted) {
            QTest::newRow(name) << content << int(kind) << line << accepted;
        };
        const QString head = "# C\n? q\n";
        row("unknown line", head + "hello\n" + Answers, ProblemKind::UnknownLine, 3, 1);
        row("second sound", head + "@ a\n@ b\n" + Answers, ProblemKind::UnknownLine, 4, 1);
        row("no category", validQuestion("q"), ProblemKind::NoCategory, 1, 0);
        row("empty sound", head + "@\n" + Answers, ProblemKind::EmptyValue, 3, 0);
        row("outside", "# C\n+ x\n", ProblemKind::OutsideQuestion, 2, 0);
        row("no correct", head + "- a\n- b\n- c\n", ProblemKind::MissingCorrect, 2, 0);
        row("two correct", head + "+ x\n" + Answers, ProblemKind::TooManyCorrect, 2, 0);
        row("four wrong", head + Answers + "- d\n", ProblemKind::WrongCount, 2, 0);
        row("same answer", head + "+ X\n-  x \n- b\n- c\n", ProblemKind::DuplicateAnswer, 2, 0);
        row("same question", "# C\n" + validQuestion("q  r") + validQuestion("Q R"),
            ProblemKind::DuplicateQuestion, 7, 1);
    }

    void reportsProblem() {
        QFETCH(QString, content);
        QFETCH(int, kind);
        QFETCH(int, line);
        QFETCH(int, accepted);
        const QuestionSet set = parseQuestions(content);
        QCOMPARE(set.problems.size(), 1);
        QCOMPARE(int(set.problems.first().kind), kind);
        QCOMPARE(set.problems.first().line, line);
        QCOMPARE(set.questions.size(), accepted);
    }

    void reportsEveryProblemInLineOrder() {
        const QuestionSet set = parseQuestions("# C\n? q\n+\nstray\n- a\n- A\n");
        QCOMPARE(kinds(set.problems),
                 (QVector<ProblemKind>{ProblemKind::MissingCorrect, ProblemKind::WrongCount,
                                       ProblemKind::DuplicateAnswer, ProblemKind::EmptyValue,
                                       ProblemKind::UnknownLine}));
        QCOMPARE(lines(set.problems), (QVector<int>{2, 2, 2, 3, 4}));
    }

    void checksSoundOnlyWithBaseDir() {
        QTemporaryDir dir;
        writeFile(dir.filePath("ok.wav"), "x");
        const QString content = "# C\n? a\n@ ok.wav\n" + Answers + "? b\n@ no.wav\n" + Answers;
        QCOMPARE(parseQuestions(content).questions.size(), 2);
        const QuestionSet set = parseQuestions(content, dir.path());
        QCOMPARE(set.questions.size(), 1);
        QCOMPARE(kinds(set.problems), QVector<ProblemKind>{ProblemKind::MissingSound});
        QCOMPARE(set.problems.first().detail, "no.wav");
    }

    void loadsFileRelativeToItsDirectory() {
        QTemporaryDir dir;
        writeFile(dir.filePath("ok.wav"), "x");
        writeFile(dir.filePath("q.que"), ("# C\n? a\n@ ok.wav\n" + Answers).toUtf8());
        const QuestionSet set = loadQuestions(dir.filePath("q.que"));
        QVERIFY(set.problems.isEmpty());
        QCOMPARE(set.questions.size(), 1);
        const QuestionSet missing = loadQuestions(dir.filePath("none.que"));
        QCOMPARE(kinds(missing.problems), QVector<ProblemKind>{ProblemKind::CannotOpen});
    }

    void listsCategoriesAndStableIds() {
        const QuestionSet set = parseQuestions("# B\n" + validQuestion("1") + "# A\n" +
                                               validQuestion("2") + "# B\n" + validQuestion("3"));
        QCOMPARE(set.categories(), QStringList({"B", "A"}));
        Question first = set.questions.first();
        const QString id = first.id();
        QCOMPARE(id.size(), 40);
        first.category = " b ";
        QCOMPARE(first.id(), id);
        first.text = "changed";
        QVERIFY(first.id() != id);
        QCOMPARE(problemKey(ProblemKind::MissingCorrect), "problem.missingCorrect");
    }

    void convertsAndRoundTrips() {
        const Conversion result =
            convertOldFormat(QString(QChar(0xFEFF)) + "A; q1; r; a; b; c; ; 0 ;\r\n"
                                                      "B; q2; r; a; b; c; song; 1; comment\r\n"
                                                      " \t\r\n"
                                                      "A; q3; r; a; b; c; ;1\r\n");
        QVERIFY(result.problems.isEmpty());
        QCOMPARE(result.converted, 3);
        QCOMPARE(result.content.count("# A"), 1);
        const QuestionSet set = parseQuestions(result.content);
        QVERIFY(set.problems.isEmpty());
        QCOMPARE(set.questions.size(), 3);
        QCOMPARE(set.questions[0].text, "q1");
        QCOMPARE(set.questions[1].text, "q3");
        QCOMPARE(set.questions[2].sound, "sounds/song.wav");
        QCOMPARE(result.usedIds, QStringList({set.questions[2].id(), set.questions[1].id()}));
    }

    void recoversMissingSoundField() {
        const Conversion result = convertOldFormat("A; q1; r; a; b; c; 0;\n"
                                                   "A; q2; r; a; b; c; 1\n");
        QCOMPARE(result.converted, 2);
        QCOMPARE(result.usedIds.size(), 1);
        const QuestionSet set = parseQuestions(result.content);
        QCOMPARE(set.questions.size(), 2);
        QVERIFY(!set.questions.first().isMusic());
    }

    void keepsBadOldLines_data() {
        QTest::addColumn<QString>("line");
        QTest::newRow("short") << "A; q; r; a; b; 0;";
        QTest::newRow("colon") << "A: q; r; a; b; c; ; 0;";
        QTest::newRow("empty field") << "A; q; r; a; ; c; ; 0;";
        QTest::newRow("bad flag") << "A; q; r; a; b; c; ; 2;";
        QTest::newRow("extra fields") << "A; q; r; a; b; c; ; 0; x; y";
        QTest::newRow("extra without sound") << "A; q; r; a; b; c; 0; x; y";
    }

    void keepsBadOldLines() {
        QFETCH(QString, line);
        const Conversion result = convertOldFormat("\n" + line + "\nA; q; r; a; b; c; ; 0;\n");
        QCOMPARE(result.converted, 1);
        QCOMPARE(kinds(result.problems), QVector<ProblemKind>{ProblemKind::BadOldLine});
        QCOMPARE(result.problems.first().line, 2);
        QVERIFY(result.content.endsWith("// FIX: " + line + "\n"));
        QVERIFY(parseQuestions(result.content).problems.isEmpty());
    }

    void storesUsedIds() {
        QTemporaryDir dir;
        const UsedStore store(dir.filePath("q.que"));
        QCOMPARE(store.path(), dir.filePath("q.que.used"));
        QVERIFY(store.load().isEmpty());
        const QSet<QString> ids{"bbb", "aaa"};
        QVERIFY(store.save(ids));
        QCOMPARE(store.load(), ids);
        QFile file(store.path());
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QByteArray data = file.readAll();
        QVERIFY(data.startsWith("// Used questions"));
        QVERIFY(data.endsWith("\naaa\nbbb\n"));
        QVERIFY(!UsedStore(dir.filePath("missing/q.que")).save(ids));
    }
};

QTEST_GUILESS_MAIN(TestQuestions)
#include "test_questions.moc"
