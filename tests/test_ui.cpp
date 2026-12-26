#include "game_controller.h"
#include "setup.h"

#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTemporaryDir>
#include <QtTest>

// Clicks through the real windows. Guards against crashes that only a click or a hover starts.
class TestUi : public QObject {
    Q_OBJECT

    QTemporaryDir m_folder;
    std::unique_ptr<Setup> m_setup;
    std::unique_ptr<GameController> m_game;
    std::unique_ptr<QQmlApplicationEngine> m_engine;
    QQuickWindow *m_window = nullptr;

    // All visible items of one QML type, e.g. "Toggle".
    static QList<QQuickItem *> itemsOfType(QQuickItem *root, const QString &type) {
        QList<QQuickItem *> found;
        for (QQuickItem *child : root->childItems()) {
            if (!child->isVisible())
                continue;
            if (QString(child->metaObject()->className()).startsWith(type + "_QMLTYPE"))
                found.append(child);
            found += itemsOfType(child, type);
        }
        return found;
    }
    QList<QQuickItem *> items(const QString &type) {
        return itemsOfType(m_window->contentItem(), type);
    }
    static QPoint centre(const QQuickItem *item) {
        return item->mapToScene(QPointF(item->width() / 2, item->height() / 2)).toPoint();
    }
    void click(const QQuickItem *item) {
        QTest::mouseClick(m_window, Qt::LeftButton, {}, centre(item));
        QTest::qWait(20);
    }
    void press(Qt::Key key) {
        QTest::keyClick(m_window, key);
        QTest::qWait(20);
    }
    QString phase() const { return m_game->judgeView()["phase"].toString(); }

private slots:
    void initTestCase() {
        QCoreApplication::setOrganizationName("CashBattleTest");
        QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, m_folder.path());
        QSettings().clear();
        QQuickStyle::setStyle("Basic");

        QFile file(m_folder.filePath("questions.txt"));
        QVERIFY(file.open(QIODevice::WriteOnly));
        for (int i = 0; i < 4; ++i)
            file.write(
                QString("# Category %1\n? Question\n+ yes\n- a\n- b\n- c\n").arg(i).toUtf8());
        file.close();

        m_setup = std::make_unique<Setup>();
        m_setup->openPath(file.fileName());
        m_setup->setProperty("hintChance", 0);
        m_game = std::make_unique<GameController>(m_setup.get());
        m_engine = std::make_unique<QQmlApplicationEngine>();
        m_engine->rootContext()->setContextProperty("setup", m_setup.get());
        m_engine->rootContext()->setContextProperty("game", m_game.get());
        m_engine->load(QUrl("qrc:/CashBattleUi/Main.qml"));
        QCOMPARE(m_engine->rootObjects().size(), 1);
        m_window = m_engine->rootObjects().first()->property("judgeWindow").value<QQuickWindow *>();
        QVERIFY(m_window);
        QCOMPARE(m_window->transientParent(), nullptr);
        m_window->requestActivate(); // the players window opens later and takes the focus
        QTRY_COMPARE(QGuiApplication::focusWindow(), m_window);
    }

    void everySwitchChangesAndChangesBack() {
        const QList<QQuickItem *> switches = items("Toggle");
        QCOMPARE(switches.size(), 5);
        for (const QQuickItem *toggle : switches) {
            const bool before = toggle->property("checked").toBool();
            click(toggle);
            QCOMPARE(toggle->property("checked").toBool(), !before);
            QTest::qWait(150); // the animation of the switch
            click(toggle);
            QCOMPARE(toggle->property("checked").toBool(), before);
        }
    }

    void everyNumberButtonWorks() {
        const int seconds = m_setup->answerSeconds();
        const int count = items("Stepper").size();
        QCOMPARE(count, 8); // teams, money of three teams, four rules
        for (int i = 0; i < count; ++i) {
            const QQuickItem *stepper = items("Stepper")[i];
            const auto buttons = itemsOfType(const_cast<QQuickItem *>(stepper), "TextButton");
            click(buttons.last());
            click(buttons.first());
        }
        QCOMPARE(m_setup->answerSeconds(), seconds);
    }

    void everyButtonCanBeHovered() {
        for (const QQuickItem *button : items("TextButton")) {
            QTest::mouseMove(m_window, centre(button));
            QTest::qWait(button->property("help").toString().isEmpty() ? 10 : 800); // tip delay
        }
    }

    void languagesCanBeSwitched() {
        for (const char *language : {"pl", "en", "pl"}) {
            m_setup->setLanguage(language);
            QTest::qWait(20);
        }
    }

    void roundCanBePlayedWithKeys() {
        click(items("TextButton").last()); // the start button
        QVERIFY(m_game->running());
        QTest::qWait(50);
        press(Qt::Key_Return);
        QVERIFY(m_game->spinning());
        press(Qt::Key_Return);
        QCOMPARE(phase(), "category");
        press(Qt::Key_Return);
        press(Qt::Key_X);
        press(Qt::Key_Return);
        QVERIFY(m_game->publicView()["options"].toStringList().isEmpty());
        press(Qt::Key_Return);
        QCOMPARE(phase(), "answering");
        QCOMPARE(m_game->publicView()["options"].toStringList().size(), 4);
        press(Qt::Key_H);
        QCOMPARE(m_game->publicView()["options"].toStringList().count(""), 2);
        press(Qt::Key_A);
        QCOMPARE(phase(), "idle");
        press(Qt::Key_U);
        QCOMPARE(phase(), "answering");
    }

    void everyJudgeButtonCanBeClickedAndHovered() {
        const int actions = items("ActionButton").size();
        QCOMPARE(actions, 12);
        for (int i = 0; i < actions; ++i) {
            QTest::mouseMove(m_window, centre(items("ActionButton")[i]));
            QTest::qWait(800);
            click(items("ActionButton")[i]);
        }
        for (int i = 0; i < 3; ++i)
            click(items("TeamButton")[i]);
        m_game->stop();
        QTest::qWait(50);
        QCOMPARE(items("Toggle").size(), 5);
    }
};

QTEST_MAIN(TestUi)
#include "test_ui.moc"
