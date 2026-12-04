#include "clientwindow.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QFont>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("ChatClient"));

    QFont font(QStringLiteral("Microsoft YaHei"), 10);
    app.setFont(font);

    QCommandLineParser parser;
    QCommandLineOption nameOption({QStringLiteral("n"), QStringLiteral("name")},
                                  QStringLiteral("昵称，启动后自动连接"), QStringLiteral("name"));
    QCommandLineOption hostOption({QStringLiteral("s"), QStringLiteral("host")},
                                  QStringLiteral("服务器地址"), QStringLiteral("host"),
                                  QStringLiteral("127.0.0.1"));
    QCommandLineOption portOption({QStringLiteral("p"), QStringLiteral("port")},
                                  QStringLiteral("服务器端口"), QStringLiteral("port"),
                                  QStringLiteral("8888"));
    parser.addOption(nameOption);
    parser.addOption(hostOption);
    parser.addOption(portOption);
    parser.addHelpOption();
    parser.process(app);

    ClientWindow window;
    window.show();

    if (parser.isSet(nameOption))
        window.autoConnect(parser.value(hostOption),
                           quint16(parser.value(portOption).toUShort()),
                           parser.value(nameOption));

    return app.exec();
}
