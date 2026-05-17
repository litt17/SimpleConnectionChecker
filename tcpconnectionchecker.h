#ifndef TCPCONNECTIONCHECKER_H
#define TCPCONNECTIONCHECKER_H

#include <QTcpSocket>
#include <QTimer>
#include <QDateTime>

class TcpConnectionChecker : public QTcpSocket
{
    Q_OBJECT
public:
    TcpConnectionChecker(QObject *parent = nullptr);
    void checkConnectionHost(const QString &address, quint16 port);
    QString getAddress();
    quint16 getPort();
    QString getLastSuccessString();
    int getRetryAttempt();
    virtual ~TcpConnectionChecker();
signals:
    void changeToSucceed();
    void changeToFailed();
    void triggerAlert();
private slots:
    void checkConnection();

    void connectionSuccess();

    void connectionFailed(QAbstractSocket::SocketError error);
private:
    QTimer timer;
    QString address;
    quint16 port;
    QDateTime last_success;
    int RECHECK_INTERVAL = 60000;
    int reconnect_failed_attempt = -1;
};

#endif // TCPCONNECTIONCHECKER_H
