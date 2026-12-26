#include "questions.h"
#include "texts.h"

#include <QDirIterator>
#include <QRegularExpression>
#include <QtTest>

class TestTexts : public QObject {
    Q_OBJECT

    static Texts loaded(const QString &language) {
        Texts texts(SOURCE_DIR "/i18n");
        if (!texts.load(language))
            qFatal("cannot load texts");
        return texts;
    }

private slots:
    void languagesHaveTheSameKeysAndPlaceholders() {
        const QVariantMap polish = loaded("pl").all();
        const QVariantMap english = loaded("en").all();
        QCOMPARE(polish.keys(), english.keys());
        for (const QString &key : polish.keys())
            for (const char *placeholder : {"%1", "%2", "%3"})
                QVERIFY2(polish[key].toString().contains(placeholder) ==
                             english[key].toString().contains(placeholder),
                         qPrintable(key));
    }

    void everyProblemHasAText() {
        const QVariantMap texts = loaded("en").all();
        for (int kind = 0; kind <= int(ProblemKind::BadOldLine); ++kind)
            QVERIFY(texts.contains(problemKey(ProblemKind(kind))));
    }

    // Finds typos in QML: every t["key"] must exist.
    void everyTextUsedInQmlExists() {
        const QVariantMap texts = loaded("en").all();
        const QRegularExpression usage("\\bt\\[\"([^\"]+)\"\\]");
        int found = 0;
        QDirIterator files(SOURCE_DIR "/qml", {"*.qml"});
        while (files.hasNext()) {
            QFile file(files.next());
            QVERIFY(file.open(QIODevice::ReadOnly));
            auto matches = usage.globalMatch(QString::fromUtf8(file.readAll()));
            while (matches.hasNext()) {
                const QString key = matches.next().captured(1);
                QVERIFY2(texts.contains(key), qPrintable(key));
                ++found;
            }
        }
        QVERIFY(found > 0);
    }

    void missingKeyReturnsTheKey() { QCOMPARE(loaded("en").get("no.such.key"), "no.such.key"); }
};

QTEST_GUILESS_MAIN(TestTexts)
#include "test_texts.moc"
