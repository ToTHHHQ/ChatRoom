#include "serverwindow.h"
#include "chatserver.h"

#include <QThread>
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QFont>
#include <QMessageBox>

ServerWindow::ServerWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setupUi();

    m_server = new ChatServer();
    m_ioThread = new QThread(this);
    m_ioThread->setObjectName(QStringLiteral("ServerIOThread"));
    m_server->moveToThread(m_ioThread);

    connect(m_server, &ChatServer::logMessage, this, &ServerWindow::onLogMessage, Qt::QueuedConnection);
    connect(m_server, &ChatServer::runningChanged, this, &ServerWindow::onRunningChanged, Qt::QueuedConnection);
    connect(m_server, &ChatServer::userListChanged, this, &ServerWindow::onUserListChanged, Qt::QueuedConnection);
    connect(m_server, &ChatServer::clientCountChanged, this, &ServerWindow::onClientCountChanged, Qt::QueuedConnection);

    m_ioThread->start();

    appendLog(QStringLiteral("界面线程就绪，服务器 IO 线程已启动"));
}

ServerWindow::~ServerWindow()
{
    if (m_server) {
        if (m_server->isRunning())
            QMetaObject::invokeMethod(m_server, "stop", Qt::BlockingQueuedConnection);
        QMetaObject::invokeMethod(m_server, "deleteLater", Qt::QueuedConnection);
        m_server = nullptr;
    }
    if (m_ioThread) {
        m_ioThread->quit();
        m_ioThread->wait(3000);
        delete m_ioThread;
        m_ioThread = nullptr;
    }
}

void ServerWindow::setupUi()
{
    setWindowTitle(QStringLiteral("聊天室服务器 - 多线程版"));

    QWidget *central = new QWidget(this);
    QVBoxLayout *root = new QVBoxLayout(central);

    QGroupBox *controlBox = new QGroupBox(QStringLiteral("服务器控制"), central);
    QHBoxLayout *controlLayout = new QHBoxLayout(controlBox);
    controlLayout->setSpacing(14);
    controlLayout->addWidget(new QLabel(QStringLiteral("监听端口："), controlBox));
    m_portBox = new QSpinBox(controlBox);
    m_portBox->setRange(1024, 65535);
    m_portBox->setValue(8888);
    controlLayout->addWidget(m_portBox);

    m_startButton = new QPushButton(QStringLiteral("启动服务器"), controlBox);
    m_startButton->setMinimumWidth(120);
    controlLayout->addWidget(m_startButton);

    m_statusLabel = new QLabel(QStringLiteral("状态：未启动"), controlBox);
    m_statusLabel->setStyleSheet(QStringLiteral("color:#c0392b;font-weight:bold;"));
    controlLayout->addWidget(m_statusLabel);

    m_countLabel = new QLabel(QStringLiteral("在线用户：0"), controlBox);
    controlLayout->addWidget(m_countLabel);
    controlLayout->addStretch();

    root->addWidget(controlBox);

    QHBoxLayout *body = new QHBoxLayout();

    QGroupBox *userBox = new QGroupBox(QStringLiteral("在线用户"), central);
    QVBoxLayout *userLayout = new QVBoxLayout(userBox);
    m_userList = new QListWidget(userBox);
    m_userList->setMinimumWidth(180);
    userLayout->addWidget(m_userList);
    body->addWidget(userBox, 1);

    QGroupBox *logBox = new QGroupBox(QStringLiteral("服务器日志"), central);
    QVBoxLayout *logLayout = new QVBoxLayout(logBox);
    m_logView = new QPlainTextEdit(logBox);
    m_logView->setReadOnly(true);
    m_logView->setMaximumBlockCount(2000);
    QFont logFont = m_logView->font();
    logFont.setFamily(QStringLiteral("Consolas"));
    logFont.setPointSize(9);
    m_logView->setFont(logFont);
    logLayout->addWidget(m_logView);
    body->addWidget(logBox, 3);

    root->addLayout(body, 1);
    setCentralWidget(central);
    resize(1150, 560);

    connect(m_startButton, &QPushButton::clicked, this, &ServerWindow::onStartStopClicked);
}

void ServerWindow::startServer(quint16 port)
{
    if (!m_server)
        return;
    m_portBox->setValue(int(port));
    m_portBox->setEnabled(false);
    m_startButton->setEnabled(false);
    QMetaObject::invokeMethod(m_server, "start", Qt::QueuedConnection, Q_ARG(quint16, port));
}

void ServerWindow::onStartStopClicked()
{
    if (!m_server)
        return;

    if (m_server->isRunning()) {
        QMetaObject::invokeMethod(m_server, "stop", Qt::QueuedConnection);
        return;
    }

    const quint16 port = quint16(m_portBox->value());
    m_startButton->setEnabled(false);
    m_portBox->setEnabled(false);
    QMetaObject::invokeMethod(m_server, "start", Qt::QueuedConnection, Q_ARG(quint16, port));
}

void ServerWindow::onRunningChanged(bool running)
{
    if (running) {
        m_portBox->setEnabled(false);
        m_startButton->setEnabled(true);
        m_startButton->setText(QStringLiteral("停止服务器"));
        m_statusLabel->setText(QStringLiteral("状态：正在监听端口 %1").arg(m_portBox->value()));
        m_statusLabel->setStyleSheet(QStringLiteral("color:#1e8449;font-weight:bold;"));
    } else {
        m_portBox->setEnabled(true);
        m_startButton->setEnabled(true);
        m_startButton->setText(QStringLiteral("启动服务器"));
        m_statusLabel->setText(QStringLiteral("状态：已停止"));
        m_statusLabel->setStyleSheet(QStringLiteral("color:#c0392b;font-weight:bold;"));
    }
}

void ServerWindow::onLogMessage(const QString &line)
{
    appendLog(line);
}

void ServerWindow::appendLog(const QString &line)
{
    m_logView->appendPlainText(line);
}

void ServerWindow::onUserListChanged(const QStringList &users)
{
    m_userList->clear();
    m_userList->addItems(users);
}

void ServerWindow::onClientCountChanged(int count)
{
    m_countLabel->setText(QStringLiteral("在线用户：%1").arg(count));
}


