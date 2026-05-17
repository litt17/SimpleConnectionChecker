#include "tcpconnectionchecker.h"
#include <QDebug>

TcpConnectionChecker::TcpConnectionChecker(QObject *parent) : QTcpSocket(parent), timer(this)
{
    timer.setSingleShot(true);
    connect(&timer, &QTimer::timeout, this, &TcpConnectionChecker::checkConnection);
    connect(this, &TcpConnectionChecker::connected, this, &TcpConnectionChecker::connectionSuccess);
    connect(this, &QTcpSocket::errorOccurred, this, &TcpConnectionChecker::connectionFailed);
}

void TcpConnectionChecker::checkConnectionHost(const QString &address, quint16 port)
{
    if (timer.isActive())
        timer.stop();
    this->address = address;
    this->port = port;
    checkConnection();
}

QString TcpConnectionChecker::getAddress()
{
    return address;
}

quint16 TcpConnectionChecker::getPort()
{
    return port;
}

QString TcpConnectionChecker::getLastSuccessString()
{
    return last_success.toString("dd-MMM-yyyy hh:mm:ss");
}

int TcpConnectionChecker::getRetryAttempt()
{
    return (reconnect_failed_attempt < 0) ? 0 : reconnect_failed_attempt;
}

TcpConnectionChecker::~TcpConnectionChecker()
{
    qDebug() << "Destructed " + address;
}

void TcpConnectionChecker::checkConnection()
{
    connectToHost(address, port);
}

void TcpConnectionChecker::connectionSuccess()
{
    disconnectFromHost();
    timer.start(RECHECK_INTERVAL);
    last_success = QDateTime::currentDateTime();
    if (reconnect_failed_attempt != 0)
        emit changeToSucceed();
    reconnect_failed_attempt = 0;

    //prevent memory leak
    readAll();
}

void TcpConnectionChecker::connectionFailed(SocketError error)
{
    timer.start(RECHECK_INTERVAL / 6);
    if (reconnect_failed_attempt <= 0)
        emit changeToFailed();

    if (reconnect_failed_attempt < 0)
        reconnect_failed_attempt = 0;
    reconnect_failed_attempt++;

    if (reconnect_failed_attempt != 0 && reconnect_failed_attempt == 3)
    {
        emit triggerAlert();
    }
}
