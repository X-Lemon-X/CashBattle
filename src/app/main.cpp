#include "game_controller.h"
#include "setup.h"

#include <QFileInfo>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QTextStream>

#include <algorithm>
#include <optional>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

namespace {
constexpr auto Usage = "CashBattle                         open the game\n"
                       "CashBattle FILE.txt                open the game with this question file\n"
                       "CashBattle check FILE.txt          look for mistakes in a question file\n"
                       "CashBattle convert OLD.que NEW.txt convert the old format\n";

// The Windows build has no console of its own, so print to the one it was started from.
void attachConsole() {
#ifdef Q_OS_WIN
    if (AttachConsole(ATTACH_PARENT_PROCESS)) {
        freopen("CONOUT$", "w", stdout);
        SetConsoleOutputCP(CP_UTF8);
    }
#endif
}

void printProblems(QTextStream &out, const QVector<Problem> &problems) {
    Texts texts;
    texts.load("en");
    for (const Problem &problem : problems)
        out << Setup::problemText(texts, problem) << "\n";
}

int check(const QString &path) {
    QTextStream out(stdout);
    const QuestionSet set = loadQuestions(path);
    printProblems(out, set.problems);
    for (const QString &category : set.categories())
        out << category << ": "
            << std::count_if(set.questions.begin(), set.questions.end(),
                             [&](const Question &q) { return q.category == category; })
            << "\n";
    out << set.questions.size() << " questions, " << set.problems.size() << " problems\n";
    return set.problems.isEmpty() ? 0 : 1;
}

int convert(const QString &oldPath, const QString &newPath) {
    QTextStream out(stdout);
    Conversion conversion;
    if (!convertFile(oldPath, newPath, &conversion)) {
        out << "Cannot read " << oldPath << " or " << newPath << " already exists.\n";
        return 1;
    }
    printProblems(out, conversion.problems);
    out << conversion.converted << " questions written to " << newPath << ", "
        << conversion.problems.size() << " lines need fixing (marked FIX in the file)\n";
    return 0;
}

// Returns no value when the window should be opened.
std::optional<int> runCommand(const QStringList &arguments) {
    if (arguments.size() < 2)
        return std::nullopt;
    attachConsole();
    if (arguments[1] == "check" && arguments.size() == 3)
        return check(arguments[2]);
    if (arguments[1] == "convert" && arguments.size() == 4)
        return convert(arguments[2], arguments[3]);
    if (arguments.size() == 2 && QFile::exists(arguments[1]))
        return std::nullopt;
    QTextStream(stdout) << Usage;
    return arguments[1] == "--help" || arguments[1] == "-h" ? 0 : 2;
}

void loadFonts() {
    for (const char *name : {"Inter-Regular.otf", "Inter-SemiBold.otf", "Inter-ExtraBold.otf",
                             "DSEG7Classic-Bold.ttf"})
        QFontDatabase::addApplicationFont(QString(":/assets/fonts/") + name);
    QGuiApplication::setFont(QFont("Inter"));
}
} // namespace

int main(int argc, char *argv[]) {
    QCoreApplication::setOrganizationName("CashBattle");
    QCoreApplication::setApplicationName("CashBattle");
    {
        // Commands must work without a display, so they run before the window system is touched.
        const QCoreApplication console(argc, argv);
        if (const std::optional<int> result = runCommand(QCoreApplication::arguments()))
            return *result;
    }

    QGuiApplication app(argc, argv);
    loadFonts();
    QGuiApplication::setWindowIcon(QIcon(":/assets/icon/cashbattle.png"));
    QQuickStyle::setStyle("Basic");
    Setup setup;
    if (app.arguments().size() > 1)
        setup.openPath(QFileInfo(app.arguments()[1]).absoluteFilePath());
    GameController game(&setup);

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("setup", &setup);
    engine.rootContext()->setContextProperty("game", &game);
    engine.load(QUrl("qrc:/CashBattleUi/Main.qml"));
    return engine.rootObjects().isEmpty() ? 1 : app.exec();
}
