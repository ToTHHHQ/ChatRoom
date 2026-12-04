#include "serverwindow.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QFont>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("ChatServer"));

    QFont font(QStringLiteral("Microsoft YaHei"), 10);
    app.setFont(font);

    QCommandLineParser parser;
    QCommandLineOption portOption({QStringLiteral("p"), QStringLiteral("port")},
                                  QStringLiteral("监听端口"), QStringLiteral("port"),
                                  QStringLiteral("8888"));
    QCommandLineOption autoOption({QStringLiteral("a"), QStringLiteral("autostart")},
                                  QStringLiteral("启动后自动开始监听"));
    parser.addOption(portOption);
    parser.addOption(autoOption);
    parser.addHelpOption();
    parser.process(app);

    ServerWindow window;
    window.show();

    if (parser.isSet(autoOption))
        window.startServer(quint16(parser.value(portOption).toUShort()));

    return app.exec();
}
