#ifndef CHATSERVER_H
#define CHATSERVER_H

#include <QObject>
#include <QPointer>
#include <QHash>
#include <QStringList>
#include <QJsonObject>

class QTcpServer;
class QTcpSocket;
class QFile;

struct ParsedMessage
{
    bool ok = false;
    QString error;
    QString type;
    QString name;
    QString to;
    QString text;
};

class ChatServer : public QObject
{
    Q_OBJECT
public:
    explicit ChatServer(QObject *parent = nullptr);
    ~ChatServer() override;

    bool isRunning() const { return m_running; }
    quint16 port() const { return m_port; }

public slots:
    void initServer();
    void start(quint16 port);
    void stop();

signals:
    void logMessage(const QString &line);
    void userListChanged(const QStringList &users);
    void runningChanged(bool running);
    void clientCountChanged(int count);

private slots:
    void onNewConnection();
    void onReadyRead();
    void onDisconnected();

private:
    struct Client
    {
        QPointer<QTcpSocket> socket;
        QString name;
        QByteArray buffer;
        int id = 0;
    };

    qint64 keyOf(QTcpSocket *socket) const;
    bool parseMessage(const QByteArray &line, ParsedMessage &msg) const;
    void handleMessage(qint64 key, const ParsedMessage &msg);
    void handleLogin(qint64 key, Client &client, const ParsedMessage &msg);
    void handleChat(qint64 key, Client &client, const ParsedMessage &msg);
    void handlePrivate(qint64 key, Client &client, const ParsedMessage &msg);
    void removeClient(qint64 key, const QString &reason);
    void sendObject(qint64 key, const QJsonObject &obj);
    void broadcastObject(const QJsonObject &obj, qint64 exceptKey = -1);
    void publishUserList();
    QStringList userNames() const;
    qint64 findKeyByName(const QString &name) const;
    void log(const QString &text);

    QTcpServer *m_server = nullptr;
    QHash<qint64, Client> m_clients;
    QFile *m_logFile = nullptr;
    bool m_running = false;
    quint16 m_port = 0;
    int m_nextId = 1;
};

#endif // CHATSERVER_H
