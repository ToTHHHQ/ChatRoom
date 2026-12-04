#ifndef SERVERWINDOW_H
#define SERVERWINDOW_H

#include <QMainWindow>

class ChatServer;
class QThread;
class QLabel;
class QPushButton;
class QSpinBox;
class QPlainTextEdit;
class QListWidget;

class ServerWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit ServerWindow(QWidget *parent = nullptr);
    ~ServerWindow() override;
    void startServer(quint16 port);

private slots:
    void onStartStopClicked();
    void onRunningChanged(bool running);
    void onLogMessage(const QString &line);
    void onUserListChanged(const QStringList &users);
    void onClientCountChanged(int count);

private:
    void setupUi();
    void appendLog(const QString &line);

    ChatServer *m_server = nullptr;
    QThread *m_ioThread = nullptr;

    QSpinBox *m_portBox = nullptr;
    QPushButton *m_startButton = nullptr;
    QLabel *m_statusLabel = nullptr;
    QLabel *m_countLabel = nullptr;
    QListWidget *m_userList = nullptr;
    QPlainTextEdit *m_logView = nullptr;
};

#endif // SERVERWINDOW_H
