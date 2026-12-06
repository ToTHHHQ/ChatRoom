#include "chatserver.h"

#include <QTcpServer>
#include <QTcpSocket>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonParseError>
#include <QFile>
#include <QTime>
#include <QDir>
#include <QCoreApplication>
#include <utility>

ChatServer::ChatServer(QObject *parent)
    : QObject(parent)
{
}

ChatServer::~ChatServer()
{
    if (m_server)
        m_server->close();
    delete m_logFile;
}

void ChatServer::initServer()
{
    if (m_server)
        return;

    m_server = new QTcpServer(this);
    connect(m_server, &QTcpServer::newConnection, this, &ChatServer::onNewConnection);

    const QString path = QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("server.log"));
    m_logFile = new QFile(path, this);
    if (m_logFile->open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
        log(QStringLiteral("===== 服务器进程启动，日志写入 bin/server.log ====="));
    else
        log(QStringLiteral("日志文件打开失败：%1").arg(path));
}

void ChatServer::start(quint16 port)
{
    initServer();
    if (m_running)
        return;

    if (!m_server->listen(QHostAddress::Any, port)) {
        const QString reason = m_server->errorString();
        log(QStringLiteral("监听端口 %1 失败：%2").arg(port).arg(reason));
        emit runningChanged(false);
        return;
    }

    m_port = port;
    m_running = true;
    log(QStringLiteral("服务器已启动，监听端口 %1，当前在线连接 %2 个")
            .arg(port).arg(m_clients.size()));
    emit runningChanged(true);
}

void ChatServer::stop()
{
    if (!m_running)
        return;

    const int count = userNames().size();
    const QByteArray bye = QJsonDocument(QJsonObject{
        {QStringLiteral("type"), QStringLiteral("system")},
        {QStringLiteral("text"), QStringLiteral("服务器已关闭，连接断开")}}).toJson(QJsonDocument::Compact) + "\n";

    const QList<qint64> keys = m_clients.keys();
    for (qint64 key : keys) {
        QTcpSocket *socket = m_clients.value(key).socket;
        if (!socket)
            continue;
        if (socket->state() == QAbstractSocket::ConnectedState) {
            socket->write(bye);
            socket->flush();
            socket->disconnect(this);
            socket->disconnectFromHost();
        }
    }
    m_clients.clear();
    m_server->close();
    m_running = false;

    log(QStringLiteral("服务器已停止，断开 %1 个登录用户").arg(count));
    emit runningChanged(false);
    emit userListChanged(QStringList());
    emit clientCountChanged(0);
}

void ChatServer::onNewConnection()
{
    while (m_server->hasPendingConnections()) {
        QTcpSocket *socket = m_server->nextPendingConnection();
        if (!socket)
            break;

        const qint64 key = keyOf(socket);
        Client client;
        client.socket = socket;
        client.id = m_nextId++;
        m_clients.insert(key, client);

        log(QStringLiteral("新连接 #%1 来自 %2:%3，待登录")
                .arg(client.id)
                .arg(socket->peerAddress().toString().remove(QStringLiteral("::ffff:")))
                .arg(socket->peerPort()));

        connect(socket, &QTcpSocket::readyRead, this, &ChatServer::onReadyRead);
        connect(socket, &QTcpSocket::disconnected, this, &ChatServer::onDisconnected);
    }
}

void ChatServer::onReadyRead()
{
    QTcpSocket *socket = qobject_cast<QTcpSocket *>(sender());
    if (!socket)
        return;

    const qint64 key = keyOf(socket);
    if (!m_clients.contains(key))
        return;

    m_clients[key].buffer.append(socket->readAll());

    while (true) {
        auto it = m_clients.find(key);
        if (it == m_clients.end())
            return;

        const qint64 index = it.value().buffer.indexOf('\n');
        if (index < 0)
            break;

        const QByteArray line = it.value().buffer.left(int(index)).trimmed();
        it.value().buffer.remove(0, int(index) + 1);
        if (line.isEmpty())
            continue;
        if (line.size() > 8192) {
            log(QStringLiteral("连接 %1 发送超长报文 %2 字节，已丢弃").arg(key).arg(line.size()));
            continue;
        }

        ParsedMessage msg;
        if (!parseMessage(line, msg)) {
            log(QStringLiteral("连接 %1 消息被拒绝：%2").arg(key).arg(msg.error));
            sendObject(key, QJsonObject{
                {QStringLiteral("type"), QStringLiteral("error")},
                {QStringLiteral("text"), msg.error}});
            continue;
        }
        // 每轮重新查找：handleMessage 内部可能增删连接（logout、登录），
        // 旧的迭代器会失效，继续使用会导致崩溃
        handleMessage(key, msg);
    }
}

void ChatServer::onDisconnected()
{
    QTcpSocket *socket = qobject_cast<QTcpSocket *>(sender());
    if (!socket)
        return;

    const qint64 key = keyOf(socket);
    auto it = m_clients.find(key);
    if (it == m_clients.end())
        return;

    const QString reason = it.value().name.isEmpty()
            ? QStringLiteral("尚未登录即断开")
            : QStringLiteral("客户端断开连接");
    removeClient(key, reason);
}

bool ChatServer::parseMessage(const QByteArray &line, ParsedMessage &msg) const
{
    QJsonParseError error;
    const QJsonDocument doc = QJsonDocument::fromJson(line, &error);
    if (error.error != QJsonParseError::NoError) {
        msg.error = QStringLiteral("JSON 解析失败：") + error.errorString();
        return false;
    }
    if (!doc.isObject()) {
        msg.error = QStringLiteral("消息不是 JSON 对象");
        return false;
    }

    const QJsonObject obj = doc.object();
    msg.type = obj.value(QStringLiteral("type")).toString().trimmed();
    msg.name = obj.value(QStringLiteral("name")).toString().trimmed();
    msg.to = obj.value(QStringLiteral("to")).toString().trimmed();
    msg.text = obj.value(QStringLiteral("text")).toString();

    if (msg.type.isEmpty()) {
        msg.error = QStringLiteral("缺少 type 字段");
    } else if (msg.type == QLatin1String("login")) {
        if (msg.name.isEmpty())
            msg.error = QStringLiteral("用户名为空");
        else if (msg.name.size() > 16)
            msg.error = QStringLiteral("用户名过长（最多 16 个字符）");
    } else if (msg.type == QLatin1String("chat")) {
        if (msg.text.trimmed().isEmpty())
            msg.error = QStringLiteral("消息内容为空");
    } else if (msg.type == QLatin1String("private")) {
        if (msg.to.isEmpty())
            msg.error = QStringLiteral("私聊缺少目标用户");
        else if (msg.text.trimmed().isEmpty())
            msg.error = QStringLiteral("消息内容为空");
    } else if (msg.type != QLatin1String("logout")) {
        msg.error = QStringLiteral("不支持的消息类型：") + msg.type;
    }

    msg.ok = msg.error.isEmpty();
    return msg.ok;
}

void ChatServer::handleMessage(qint64 key, const ParsedMessage &msg)
{
    auto it = m_clients.find(key);
    if (it == m_clients.end())
        return;

    if (msg.type == QLatin1String("login"))
        handleLogin(key, it.value(), msg);
    else if (msg.type == QLatin1String("chat"))
        handleChat(key, it.value(), msg);
    else if (msg.type == QLatin1String("private"))
        handlePrivate(key, it.value(), msg);
    else if (msg.type == QLatin1String("logout"))
        removeClient(key, QStringLiteral("客户端主动退出"));
}

void ChatServer::handleLogin(qint64 key, Client &client, const ParsedMessage &msg)
{
    if (!client.name.isEmpty()) {
        sendObject(key, QJsonObject{
            {QStringLiteral("type"), QStringLiteral("error")},
            {QStringLiteral("text"), QStringLiteral("该连接已登录，请勿重复登录")}});
        log(QStringLiteral("连接 %1 重复登录被拒绝（当前用户 %2）").arg(key).arg(client.name));
        return;
    }

    const qint64 occupied = findKeyByName(msg.name);
    if (occupied >= 0 && occupied != key) {
        sendObject(key, QJsonObject{
            {QStringLiteral("type"), QStringLiteral("error")},
            {QStringLiteral("text"), QStringLiteral("用户名 \"%1\" 已被占用").arg(msg.name)}});
        log(QStringLiteral("连接 %1 使用了重复用户名 %2，已拒绝").arg(key).arg(msg.name));
        return;
    }

    client.name = msg.name;
    log(QStringLiteral("用户 %1 上线（连接 #%2，来自 %3:%4），在线 %5 人")
            .arg(client.name).arg(client.id)
            .arg(client.socket ? client.socket->peerAddress().toString().remove(QStringLiteral("::ffff:")) : QStringLiteral("-"))
            .arg(client.socket ? client.socket->peerPort() : 0)
            .arg(userNames().size()));

    sendObject(key, QJsonObject{
        {QStringLiteral("type"), QStringLiteral("login_ok")},
        {QStringLiteral("name"), client.name}});

    broadcastObject(QJsonObject{
        {QStringLiteral("type"), QStringLiteral("system")},
        {QStringLiteral("text"), QStringLiteral("用户 %1 加入了聊天室").arg(client.name)}},
        key);

    publishUserList();
}

void ChatServer::handleChat(qint64 key, Client &client, const ParsedMessage &msg)
{
    if (client.name.isEmpty()) {
        sendObject(key, QJsonObject{
            {QStringLiteral("type"), QStringLiteral("error")},
            {QStringLiteral("text"), QStringLiteral("请先登录再发送消息")}});
        return;
    }

    log(QStringLiteral("%1 广播：%2（目标 %3 个连接）")
            .arg(client.name, msg.text).arg(m_clients.size()));

    broadcastObject(QJsonObject{
        {QStringLiteral("type"), QStringLiteral("chat")},
        {QStringLiteral("from"), client.name},
        {QStringLiteral("text"), msg.text},
        {QStringLiteral("time"), QTime::currentTime().toString(QStringLiteral("HH:mm:ss"))}});
}

void ChatServer::handlePrivate(qint64 key, Client &client, const ParsedMessage &msg)
{
    if (client.name.isEmpty()) {
        sendObject(key, QJsonObject{
            {QStringLiteral("type"), QStringLiteral("error")},
            {QStringLiteral("text"), QStringLiteral("请先登录再发送消息")}});
        return;
    }

    const qint64 targetKey = findKeyByName(msg.to);
    if (targetKey < 0 || targetKey == key) {
        sendObject(key, QJsonObject{
            {QStringLiteral("type"), QStringLiteral("error")},
            {QStringLiteral("text"), QStringLiteral("私聊失败：用户 \"%1\" 不在线").arg(msg.to)}});
        log(QStringLiteral("%1 私聊 %2 失败：目标不在线").arg(client.name, msg.to));
        return;
    }

    const QJsonObject body{
        {QStringLiteral("type"), QStringLiteral("private")},
        {QStringLiteral("from"), client.name},
        {QStringLiteral("to"), msg.to},
        {QStringLiteral("text"), msg.text},
        {QStringLiteral("time"), QTime::currentTime().toString(QStringLiteral("HH:mm:ss"))}};

    sendObject(targetKey, body);
    sendObject(key, body);
    log(QStringLiteral("%1 私聊 %2：%3（仅转发 1 个目标）").arg(client.name, msg.to, msg.text));
}

void ChatServer::removeClient(qint64 key, const QString &reason)
{
    auto it = m_clients.find(key);
    if (it == m_clients.end())
        return;

    const QString name = it.value().name;
    const int id = it.value().id;
    QPointer<QTcpSocket> socket = it.value().socket;
    m_clients.erase(it);

    if (socket) {
        socket->disconnect(this);
        if (socket->state() != QAbstractSocket::UnconnectedState)
            socket->abort();
    }

    if (name.isEmpty()) {
        log(QStringLiteral("连接 #%1 关闭（%2），在线 %3 人")
                .arg(id).arg(reason).arg(userNames().size()));
    } else {
        log(QStringLiteral("用户 %1 离开（连接 #%2，原因：%3），在线 %4 人")
                .arg(name).arg(id).arg(reason).arg(userNames().size()));
        broadcastObject(QJsonObject{
            {QStringLiteral("type"), QStringLiteral("system")},
            {QStringLiteral("text"), QStringLiteral("用户 %1 离开了聊天室").arg(name)}});
    }

    publishUserList();
}

void ChatServer::sendObject(qint64 key, const QJsonObject &obj)
{
    auto it = m_clients.find(key);
    if (it == m_clients.end() || !it.value().socket)
        return;
    if (it.value().socket->state() != QAbstractSocket::ConnectedState)
        return;

    it.value().socket->write(QJsonDocument(obj).toJson(QJsonDocument::Compact) + "\n");
}

void ChatServer::broadcastObject(const QJsonObject &obj, qint64 exceptKey)
{
    const QByteArray payload = QJsonDocument(obj).toJson(QJsonDocument::Compact) + "\n";
    QList<qint64> dead;

    const QList<qint64> keys = m_clients.keys();
    for (qint64 key : keys) {
        if (key == exceptKey)
            continue;
        auto it = m_clients.find(key);
        if (it == m_clients.end())
            continue;
        QTcpSocket *socket = it.value().socket;
        if (!socket || socket->state() != QAbstractSocket::ConnectedState) {
            dead.append(key);
            continue;
        }
        socket->write(payload);
    }

    for (qint64 key : std::as_const(dead))
        removeClient(key, QStringLiteral("广播时发现连接已失效"));
}

void ChatServer::publishUserList()
{
    QJsonArray array;
    for (const QString &name : userNames())
        array.append(name);

    broadcastObject(QJsonObject{
        {QStringLiteral("type"), QStringLiteral("userlist")},
        {QStringLiteral("users"), array}});

    emit userListChanged(userNames());
    emit clientCountChanged(userNames().size());
}

QStringList ChatServer::userNames() const
{
    QStringList list;
    for (const Client &client : m_clients) {
        if (!client.name.isEmpty())
            list.append(client.name);
    }
    list.sort(Qt::CaseInsensitive);
    return list;
}

qint64 ChatServer::findKeyByName(const QString &name) const
{
    for (auto it = m_clients.constBegin(); it != m_clients.constEnd(); ++it) {
        if (it.value().name == name)
            return it.key();
    }
    return -1;
}

qint64 ChatServer::keyOf(QTcpSocket *socket) const
{
    return qint64(reinterpret_cast<qintptr>(socket));
}

void ChatServer::log(const QString &text)
{
    const QString line = QStringLiteral("[%1] %2")
            .arg(QTime::currentTime().toString(QStringLiteral("HH:mm:ss.zzz")), text);
    if (m_logFile && m_logFile->isOpen()) {
        m_logFile->write((line + QStringLiteral("\n")).toUtf8());
        m_logFile->flush();
    }
    emit logMessage(line);
}

