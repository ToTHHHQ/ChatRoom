#include "clientwindow.h"

#include <QTcpSocket>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonParseError>
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>
#include <QPushButton>
#include <QComboBox>
#include <QPlainTextEdit>
#include <QListWidget>
#include <QShortcut>
#include <QTime>
#include <QFont>
#include <QColor>

ClientWindow::ClientWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setupUi();

    m_socket = new QTcpSocket(this);
    connect(m_socket, &QTcpSocket::connected, this, &ClientWindow::onConnected);
    connect(m_socket, &QTcpSocket::disconnected, this, &ClientWindow::onDisconnected);
    connect(m_socket, &QTcpSocket::readyRead, this, &ClientWindow::onReadyRead);
    connect(m_socket, &QAbstractSocket::errorOccurred, this, &ClientWindow::onSocketError);
}

void ClientWindow::setupUi()
{
    setWindowTitle(QStringLiteral("聊天室客户端"));
    resize(1080, 640);

    QWidget *central = new QWidget(this);
    QVBoxLayout *root = new QVBoxLayout(central);

    QGroupBox *connBox = new QGroupBox(QStringLiteral("连接设置"), central);
    QVBoxLayout *connBoxLayout = new QVBoxLayout(connBox);
    QHBoxLayout *connLayout = new QHBoxLayout();
    connLayout->setSpacing(10);

    connLayout->addWidget(new QLabel(QStringLiteral("昵称："), connBox));
    m_nameEdit = new QLineEdit(connBox);
    m_nameEdit->setMaxLength(16);
    m_nameEdit->setPlaceholderText(QStringLiteral("请输入昵称"));
    m_nameEdit->setMaximumWidth(150);
    connLayout->addWidget(m_nameEdit);

    connLayout->addWidget(new QLabel(QStringLiteral("服务器："), connBox));
    m_hostEdit = new QLineEdit(QStringLiteral("127.0.0.1"), connBox);
    m_hostEdit->setMaximumWidth(140);
    connLayout->addWidget(m_hostEdit);

    connLayout->addWidget(new QLabel(QStringLiteral("端口："), connBox));
    m_portBox = new QSpinBox(connBox);
    m_portBox->setRange(1024, 65535);
    m_portBox->setValue(8888);
    connLayout->addWidget(m_portBox);

    m_connectButton = new QPushButton(QStringLiteral("连接"), connBox);
    m_connectButton->setMinimumWidth(100);
    connLayout->addWidget(m_connectButton);

    m_statusLabel = new QLabel(QStringLiteral("状态：未连接"), connBox);
    m_statusLabel->setStyleSheet(QStringLiteral("color:#c0392b;font-weight:bold;"));

    connLayout->addStretch();
    connBoxLayout->addLayout(connLayout);
    connBoxLayout->addWidget(m_statusLabel);

    root->addWidget(connBox);

    QHBoxLayout *body = new QHBoxLayout();

    QGroupBox *chatBox = new QGroupBox(QStringLiteral("聊天记录"), central);
    QVBoxLayout *chatLayout = new QVBoxLayout(chatBox);
    m_chatView = new QPlainTextEdit(chatBox);
    m_chatView->setReadOnly(true);
    m_chatView->setMaximumBlockCount(3000);
    chatLayout->addWidget(m_chatView, 1);

    QHBoxLayout *sendLayout = new QHBoxLayout();
    m_targetBox = new QComboBox(chatBox);
    m_targetBox->setMinimumWidth(140);
    sendLayout->addWidget(new QLabel(QStringLiteral("发送给："), chatBox));
    sendLayout->addWidget(m_targetBox);

    m_inputEdit = new QPlainTextEdit(chatBox);
    m_inputEdit->setPlaceholderText(QStringLiteral("输入消息，Ctrl+Enter 发送"));
    m_inputEdit->setMaximumHeight(90);
    sendLayout->addWidget(m_inputEdit, 1);

    m_sendButton = new QPushButton(QStringLiteral("发送"), chatBox);
    m_sendButton->setMinimumWidth(90);
    m_sendButton->setEnabled(false);
    sendLayout->addWidget(m_sendButton);

    chatLayout->addLayout(sendLayout);
    body->addWidget(chatBox, 3);

    QGroupBox *userBox = new QGroupBox(QStringLiteral("在线用户"), central);
    QVBoxLayout *userLayout = new QVBoxLayout(userBox);
    m_userList = new QListWidget(userBox);
    m_userList->setMinimumWidth(160);
    userLayout->addWidget(m_userList);
    body->addWidget(userBox, 1);

    root->addLayout(body, 1);
    setCentralWidget(central);

    connect(m_connectButton, &QPushButton::clicked, this, &ClientWindow::onConnectClicked);
    connect(m_sendButton, &QPushButton::clicked, this, &ClientWindow::onSendClicked);

    QShortcut *sendShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+Return")), m_inputEdit);
    sendShortcut->setContext(Qt::WidgetWithChildrenShortcut);
    connect(sendShortcut, &QShortcut::activated, this, &ClientWindow::onMessageEntered);

    appendChat(QStringLiteral("=== 请填写昵称后点击“连接” ==="), QStringLiteral("#7f8c8d"));
    m_targetBox->addItem(QStringLiteral("所有人"));
}

void ClientWindow::autoConnect(const QString &host, quint16 port, const QString &name)
{
    m_nameEdit->setText(name);
    m_hostEdit->setText(host);
    m_portBox->setValue(int(port));
    connectToServer(host, port, name);
}

void ClientWindow::onConnectClicked()
{
    if (m_socket->state() != QAbstractSocket::UnconnectedState) {
        m_socket->disconnectFromHost();
        return;
    }

    const QString name = m_nameEdit->text().trimmed();
    if (name.isEmpty()) {
        appendChat(QStringLiteral("=== 昵称不能为空 ==="), QStringLiteral("#c0392b"));
        return;
    }

    connectToServer(m_hostEdit->text().trimmed(), quint16(m_portBox->value()), name);
}

void ClientWindow::connectToServer(const QString &host, quint16 port, const QString &name)
{
    m_name = name;
    m_loggedIn = false;
    m_buffer.clear();

    m_statusLabel->setText(QStringLiteral("状态：正在连接 %1:%2 ...").arg(host).arg(port));
    m_statusLabel->setStyleSheet(QStringLiteral("color:#b9770e;font-weight:bold;"));
    m_socket->abort();
    m_socket->connectToHost(host, port);
}

void ClientWindow::onConnected()
{
    m_statusLabel->setText(QStringLiteral("状态：已连接，正在登录 ..."));
    m_statusLabel->setStyleSheet(QStringLiteral("color:#b9770e;font-weight:bold;"));
    sendLogin();
}

void ClientWindow::sendLogin()
{
    QJsonObject object{
        {QStringLiteral("type"), QStringLiteral("login")},
        {QStringLiteral("name"), m_name}};
    m_socket->write(QJsonDocument(object).toJson(QJsonDocument::Compact) + "\n");
}

void ClientWindow::onDisconnected()
{
    const bool wasLoggedIn = m_loggedIn;
    m_loggedIn = false;
    setConnectedState(false, wasLoggedIn ? QStringLiteral("状态：与服务器断开连接")
                                         : QStringLiteral("状态：未连接"));
}

void ClientWindow::onSocketError()
{
    if (m_socket->state() == QAbstractSocket::ConnectedState)
        return;

    const QString error = m_socket->errorString();
    setConnectedState(false, QStringLiteral("状态：连接失败"));
    appendChat(QStringLiteral("=== 错误：%1 ===").arg(error), QStringLiteral("#c0392b"));
    appendChat(QStringLiteral("=== 请确认服务器已启动、地址与端口正确 ==="), QStringLiteral("#c0392b"));
}

void ClientWindow::setConnectedState(bool connected, const QString &tip)
{
    m_connectButton->setText(connected ? QStringLiteral("断开") : QStringLiteral("连接"));
    m_connectButton->setEnabled(true);
    m_sendButton->setEnabled(connected && m_loggedIn);
    m_nameEdit->setEnabled(!connected);
    m_hostEdit->setEnabled(!connected);
    m_portBox->setEnabled(!connected);

    if (!tip.isEmpty())
        m_statusLabel->setText(tip);

    if (connected)
        m_statusLabel->setStyleSheet(QStringLiteral("color:#1e8449;font-weight:bold;"));
    else
        m_statusLabel->setStyleSheet(QStringLiteral("color:#c0392b;font-weight:bold;"));

    if (!connected) {
        m_userList->clear();
        m_targetBox->clear();
        m_targetBox->addItem(QStringLiteral("所有人"));
    }
}

void ClientWindow::onReadyRead()
{
    m_buffer.append(m_socket->readAll());

    while (true) {
        const int index = m_buffer.indexOf('\n');
        if (index < 0)
            break;
        const QByteArray line = m_buffer.left(index).trimmed();
        m_buffer.remove(0, index + 1);
        if (line.isEmpty())
            continue;

        QJsonParseError error;
        const QJsonDocument doc = QJsonDocument::fromJson(line, &error);
        if (error.error != QJsonParseError::NoError || !doc.isObject()) {
            appendChat(QStringLiteral("=== 收到无法解析的数据 ==="), QStringLiteral("#c0392b"));
            continue;
        }
        handleObject(doc.object());
    }
}

void ClientWindow::handleObject(const QJsonObject &object)
{
    const QString type = object.value(QStringLiteral("type")).toString();

    if (type == QLatin1String("login_ok")) {
        m_loggedIn = true;
        setConnectedState(true, QStringLiteral("状态：已登录为 %1").arg(m_name));
        setWindowTitle(QStringLiteral("聊天室客户端 - %1").arg(m_name));
        appendChat(QStringLiteral("=== 登录成功，欢迎 %1 ===").arg(m_name), QStringLiteral("#1e8449"));
        return;
    }

    if (type == QLatin1String("error")) {
        const QString text = object.value(QStringLiteral("text")).toString();
        appendChat(QStringLiteral("=== 服务器提示：%1 ===").arg(text), QStringLiteral("#c0392b"));
        if (text.contains(QStringLiteral("用户名"))) {
            m_socket->disconnectFromHost();
            setConnectedState(false, QStringLiteral("状态：登录被拒绝"));
        }
        return;
    }

    if (type == QLatin1String("system")) {
        appendChat(QStringLiteral("*** %1").arg(object.value(QStringLiteral("text")).toString()),
                   QStringLiteral("#7f8c8d"));
        return;
    }

    if (type == QLatin1String("chat")) {
        const QString from = object.value(QStringLiteral("from")).toString();
        const QString text = object.value(QStringLiteral("text")).toString();
        const QString time = object.value(QStringLiteral("time")).toString();
        const QString colour = (from == m_name) ? QStringLiteral("#1f618d") : QStringLiteral("#117a65");
        appendChat(QStringLiteral("[%1] %2：%3").arg(time, from, text), colour);
        return;
    }

    if (type == QLatin1String("private")) {
        const QString from = object.value(QStringLiteral("from")).toString();
        const QString to = object.value(QStringLiteral("to")).toString();
        const QString text = object.value(QStringLiteral("text")).toString();
        const QString time = object.value(QStringLiteral("time")).toString();
        const QString prefix = (from == m_name)
                ? QStringLiteral("[%1] 私聊 → %2").arg(time, to)
                : QStringLiteral("[%1] 私聊 %2 → 我").arg(time, from);
        appendChat(QStringLiteral("%1：%2").arg(prefix, text), QStringLiteral("#8e44ad"));
        return;
    }

    if (type == QLatin1String("userlist")) {
        QStringList users;
        const QJsonArray array = object.value(QStringLiteral("users")).toArray();
        for (const QJsonValue &value : array)
            users.append(value.toString());
        updateUserList(users);
    }
}

void ClientWindow::updateUserList(const QStringList &users)
{
    m_userList->clear();
    for (const QString &name : users) {
        QListWidgetItem *item = new QListWidgetItem(name, m_userList);
        if (name == m_name)
            item->setText(name + QStringLiteral("（我）"));
    }

    const QString current = m_targetBox->currentText();
    m_targetBox->clear();
    m_targetBox->addItem(QStringLiteral("所有人"));
    for (const QString &name : users) {
        if (name != m_name)
            m_targetBox->addItem(name);
    }
    const int index = m_targetBox->findText(current);
    if (index >= 0)
        m_targetBox->setCurrentIndex(index);
}

void ClientWindow::onSendClicked()
{
    if (!m_loggedIn || m_socket->state() != QAbstractSocket::ConnectedState) {
        appendChat(QStringLiteral("=== 尚未连接服务器，无法发送 ==="), QStringLiteral("#c0392b"));
        return;
    }

    const QString text = m_inputEdit->toPlainText().trimmed();
    if (text.isEmpty())
        return;

    const QString target = m_targetBox->currentText();
    QJsonObject object;
    if (target.isEmpty() || target == QLatin1String("所有人")) {
        object = QJsonObject{
            {QStringLiteral("type"), QStringLiteral("chat")},
            {QStringLiteral("text"), text}};
    } else {
        object = QJsonObject{
            {QStringLiteral("type"), QStringLiteral("private")},
            {QStringLiteral("to"), target},
            {QStringLiteral("text"), text}};
    }

    m_socket->write(QJsonDocument(object).toJson(QJsonDocument::Compact) + "\n");
    m_inputEdit->clear();
}

void ClientWindow::onMessageEntered()
{
    onSendClicked();
}

void ClientWindow::appendChat(const QString &line, const QString &color)
{
    if (color.isEmpty())
        m_chatView->appendHtml(QStringLiteral("<span>%1</span>")
                                       .arg(line.toHtmlEscaped()));
    else
        m_chatView->appendHtml(QStringLiteral("<span style=\"color:%1\">%2</span>")
                                       .arg(color, line.toHtmlEscaped()));
}

