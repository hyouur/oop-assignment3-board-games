#include "core/AppSettings.h"
#include "core/GameSelection.h"
#include "ui/MainWindow.h"
#include "ui/Theme.h"
#include <QApplication>
#include <QDir>
#include <QFile>
#include <cstdlib>
#include <ctime>

int main(int argc, char* argv[]) {
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QCoreApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
#endif
    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("FCAI-OOP"));
    QApplication::setApplicationName(QStringLiteral("Blink"));
    QApplication::setLayoutDirection(Qt::LeftToRight);

    // WordBoard opens "dic.txt" relative to the working directory.
    // If the file was left behind, unpack the built-in copy.
    QDir::setCurrent(QCoreApplication::applicationDirPath());
    if (!QFile::exists(QStringLiteral("dic.txt"))) {
        const QString folder = QDir::temp().filePath(QStringLiteral("Blink"));
        QDir().mkpath(folder);
        QDir::setCurrent(folder);
        if (!QFile::exists(QStringLiteral("dic.txt")))
            QFile::copy(QStringLiteral(":/dic.txt"), QStringLiteral("dic.txt"));
    }
    std::srand(static_cast<unsigned>(std::time(nullptr)));   // used by WordRandomPlayer

    Theme::loadFonts();
    QApplication::setFont(Theme::body(16));

    GameSelection selection;
    AppSettings settings;
    MainWindow window(&selection, &settings);
    window.resize(1280, 800);
    window.show();
    return app.exec();
}
