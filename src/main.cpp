#include <QApplication>
#include <QCommandLineParser>
#include "MainWindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("Notepad++ Linux");
    QApplication::setApplicationDisplayName("Notepad++ Linux");
    QApplication::setOrganizationName("notepadpp-linux");
    QApplication::setApplicationVersion("0.1.0");

    QCommandLineParser parser;
    parser.setApplicationDescription("Notepad++ portado a Linux (Qt5)");
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addPositionalArgument("files", "Archivos a abrir.", "[files...]");
    parser.process(app);

    MainWindow w;
    w.resize(1100, 720);
    w.show();

    const QStringList files = parser.positionalArguments();
    for (const QString &f : files) {
        w.openFile(f);
    }
    if (files.isEmpty()) {
        w.newTab();
    }

    return app.exec();
}
