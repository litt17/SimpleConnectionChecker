#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QSystemTrayIcon>
#include <QSoundEffect>

#include "tcpconnectionchecker.h"

namespace Ui {
class MainWindow;
}

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = 0);
    ~MainWindow();

protected:
    void closeEvent(QCloseEvent *event);

private slots:
    void connectionConnected();

    void connectionChangeSucceed();

    void connectionChangeFailed();

    void connectionAlert();

    void exitApps();

    void systemTrayActivated(QSystemTrayIcon::ActivationReason reason);

    void on_apply_clicked();

    void on_new_item_clicked();

    void on_delete_item_clicked();

    void on_address_table_currentCellChanged(int currentRow, int currentColumn, int previousRow, int previousColumn);

private:
    enum ItemColumn
    {
        ADDRESS = 0,
        PORT = 1,
        DESCRIPTION = 2,
        LAST_SUCCESS = 3,
        ATTEMPT = 4
    };

    Ui::MainWindow *ui;
    QVector<QSharedPointer<TcpConnectionChecker>>connections;
    QSoundEffect alert_sound;
    QSystemTrayIcon tray;

    TcpConnectionChecker *newConnection();
    TcpConnectionChecker *newConnection(const QString& address, quint16 port);
    bool compareConnectionWithTable(int i);
    int newRowTable();
    void saveXml();
    void loadXml();
    int searchSender(QObject *sender);
    void changeRowColor(int row, const QColor &color);
    void clearForm();
};

#endif // MAINWINDOW_H
