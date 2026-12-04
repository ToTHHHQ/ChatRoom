p = r"C:\Users\25900\Doubao\chats\2026-12-04\new-chat\ChatRoom\server\chatserver.cpp"
s = open(p, encoding="utf-8").read()

reps = [
(
'''    if (m_logFile->open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
        log(QStringLiteral("===== 服务器进程启动，日志文件 %1 =====").arg(path));''',
'''    if (m_logFile->open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
        log(QStringLiteral("===== 服务器进程启动，日志写入 bin/server.log ====="));'''
),
(
'''        Client client;
        client.socket = socket;
        m_clients.insert(key, client);

        log(QStringLiteral("新连接 %1:%2（连接句柄 %3），待登录")
                .arg(socket->peerAddress().toString())
                .arg(socket->peerPort())
                .arg(key));''',
'''        Client client;
        client.socket = socket;
        client.id = m_nextId++;
        m_clients.insert(key, client);

        log(QStringLiteral("新连接 #%1 来自 %2:%3，待登录")
                .arg(client.id)
                .arg(socket->peerAddress().toString().remove(QStringLiteral("::ffff:")))
                .arg(socket->peerPort()));'''
),
(
'''    log(QStringLiteral("用户 %1 上线（连接句柄 %2，来自 %3:%4），在线 %5 人")
            .arg(client.name).arg(key)''',
'''    log(QStringLiteral("用户 %1 上线（连接 #%2，来自 %3:%4），在线 %5 人")
            .arg(client.name).arg(client.id)'''
),
(
'''    const QString name = it.value().name;
    QPointer<QTcpSocket> socket = it.value().socket;
    m_clients.erase(it);''',
'''    const QString name = it.value().name;
    const int id = it.value().id;
    QPointer<QTcpSocket> socket = it.value().socket;
    m_clients.erase(it);'''
),
(
'''        log(QStringLiteral("用户 %1 离开（连接句柄 %2，原因：%3），在线 %4 人")
                .arg(name).arg(key).arg(reason).arg(userNames().size()));''',
'''        log(QStringLiteral("用户 %1 离开（连接 #%2，原因：%3），在线 %4 人")
                .arg(name).arg(id).arg(reason).arg(userNames().size()));'''
),
(
'''        log(QStringLiteral("连接 %1 关闭（%2），在线 %3 人")
                .arg(key).arg(reason).arg(userNames().size()));''',
'''        log(QStringLiteral("连接 #%1 关闭（%2），在线 %3 人")
                .arg(id).arg(reason).arg(userNames().size()));'''
),
]

for a, b in reps:
    if a not in s:
        print("MISS:", a[:50])
        continue
    s = s.replace(a, b)

open(p, "w", encoding="utf-8").write(s)
print("done")
