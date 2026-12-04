#ifndef CLIENTWINDOW_H
#define CLIENTWINDOW_H

#include <QMainWindow>
#include <QByteArray>
#include <QJsonObject>

class QTcpSocket;
class QLabel;
class QLineEdit;
class QSpinBox;
class QPushButton;
class QComboBox;
class QPlainTextEdit;
class QListWidget;

class ClientWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit ClientWindow(QWidget *parent = nullptr);

    void autoConnect(const QString &host, quint16 port, const QString &name);

private slots:
    void onConnectClicked();
    void onSendClicked();
    void onConnected();
    void onDisconnected();
    void onReadyRead();
    void onSocketError();
    void onMessageEntered();

private:
    void setupUi();
    void connectToServer(const QString &host, quint16 port, const QString &name);
    void sendLogin();
    void appendChat(const QString &line, const QString &color = QString());
    void handleObject(const QJsonObject &object);
    void updateUserList(const QStringList &users);
    void setConnectedState(bool connected, const QString &tip = QString());

    QTcpSocket *m_socket = nullptr;
    QByteArray m_buffer;
    QString m_name;
    bool m_loggedIn = false;

    QLineEdit *m_nameEdit = nullptr;
    QLineEdit *m_hostEdit = nullptr;
    QSpinBox *m_portBox = nullptr;
    QPushButton *m_connectButton = nullptr;
    QPushButton *m_sendButton = nullptr;
    QLabel *m_statusLabel = nullptr;
    QComboBox *m_targetBox = nullptr;
    QPlainTextEdit *m_chatView = nullptr;
    QPlainTextEdit *m_inputEdit = nullptr;
    QListWidget *m_userList = nullptr;
};

#endif // CLIENTWINDOW_H
