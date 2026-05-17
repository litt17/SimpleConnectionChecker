#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QMessageBox>
#include <QDomDocument>
#include <QFile>
#include <QCloseEvent>

MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),
    tray(this),
    ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    clearForm();
    ui->address_table->setCurrentCell(-1, 0);
    loadXml();
    //tray.setIcon(QIcon(":/Resources/icon.png"));
    QMenu *tray_menu = new QMenu(this);
    tray_menu->addAction("Exit", this, &MainWindow::exitApps);
    tray.setContextMenu(tray_menu);
    connect(&tray, &QSystemTrayIcon::activated, this, &MainWindow::systemTrayActivated);
    tray.show();
    alert_sound.setSource(QUrl::fromLocalFile(":/Resources/failed.wav"));
}

MainWindow::~MainWindow()
{
    delete ui;
    delete tray.contextMenu();
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (tray.isVisible())
    {
        event->ignore();
        tray.showMessage("Simple Connection Checker", "Running in background mode");
        hide();
    }
    else
        event->accept();
}

void MainWindow::connectionConnected()
{
    TcpConnectionChecker *sender = static_cast<TcpConnectionChecker*>(QObject::sender());
    int i = searchSender(sender);
    ui->address_table->item(i, LAST_SUCCESS)->setText(sender->getLastSuccessString());
    ui->address_table->item(i, ATTEMPT)->setText(QString::number(sender->getRetryAttempt()));
    if (i == ui->address_table->currentRow())
    {
        ui->last_success->setText(sender->getLastSuccessString());
        ui->retry_attempt->setText(QString::number(sender->getRetryAttempt()));
    }
}

void MainWindow::connectionChangeSucceed()
{
    int row = searchSender(QObject::sender());
    changeRowColor(row, QColor(0, 255, 0));
}

void MainWindow::connectionChangeFailed()
{
    int row = searchSender(QObject::sender());
    changeRowColor(row, QColor(255, 0, 25));
    ui->address_table->scrollToItem(ui->address_table->item(row, 0));
}

void MainWindow::connectionAlert()
{
    if (isHidden())
        show();
    raise();
    activateWindow();

    if (!alert_sound.isPlaying())
        alert_sound.play();
}

void MainWindow::exitApps()
{
    tray.hide();
    close();
}

void MainWindow::systemTrayActivated(QSystemTrayIcon::ActivationReason reason)
{
    show();
}

void MainWindow::on_apply_clicked()
{

    int current_row;
    bool modified = false;
    if (ui->address_table->currentRow() < 0)
    {
        bool found = false;
        for (int i = 0; i < ui->address_table->rowCount() && !found; i++)
        {
            if (compareConnectionWithTable(i))
            {
                QMessageBox::information(this, "Already Exist", "Address & Port already exist");
                ui->address_table->setCurrentCell(i, 0);
                found = true;
            }
        }
        if (!found)
        {
            connections.push_back(QSharedPointer<TcpConnectionChecker>(newConnection()));

            current_row =  newRowTable();
            modified = true;
        }
    }
    else
    {
        TcpConnectionChecker *connection = newConnection();
        current_row  = ui->address_table->currentRow();
        connections[current_row].reset(connection);
        modified = true;
    }
    if (modified)
    {
        ui->address_table->item(current_row, ADDRESS)->setText(ui->address->text());
        ui->address_table->item(current_row, PORT)->setText(QString::number(ui->port->value()));
        ui->address_table->item(current_row, DESCRIPTION)->setText(ui->description->text());
        ui->address_table->setCurrentCell(current_row, 0);
    }
    saveXml();
}

TcpConnectionChecker *MainWindow::newConnection()
{
    return newConnection(ui->address->text(), ui->port->value());
}

TcpConnectionChecker *MainWindow::newConnection(const QString &address, quint16 port)
{
    TcpConnectionChecker *connection = new TcpConnectionChecker(this);
    connect(connection, &TcpConnectionChecker::changeToSucceed, this, &MainWindow::connectionChangeSucceed);
    connect(connection, &TcpConnectionChecker::changeToFailed, this, &MainWindow::connectionChangeFailed);
    connection->checkConnectionHost(address, port);
    connect(connection, &TcpConnectionChecker::connected, this, &MainWindow::connectionConnected);
    connect(connection, &TcpConnectionChecker::errorOccurred, this, &MainWindow::connectionConnected);
    connect(connection, &TcpConnectionChecker::triggerAlert, this, &MainWindow::connectionAlert);
    return connection;
}

bool MainWindow::compareConnectionWithTable(int i)
{
    return ui->address_table->item(i, ADDRESS)->text() == ui->address->text() && ui->address_table->item(i, PORT)->text().toInt() == ui->port->value();
}

int MainWindow::newRowTable()
{
    int current_row = ui->address_table->rowCount();
    ui->address_table->insertRow(current_row);
    for (int i = 0; i < ui->address_table->columnCount(); i++)
        ui->address_table->setItem(current_row, i, new QTableWidgetItem);
    return current_row;
}

void MainWindow::saveXml()
{
    QDomDocument doc;
    QDomElement root = doc.createElement("connections");
    doc.appendChild(root);

    for (int i = 0; i < ui->address_table->rowCount(); i++)
    {
        QDomElement element = doc.createElement("connection");
        element.setAttribute("address", ui->address_table->item(i, ADDRESS)->text());
        element.setAttribute("port", ui->address_table->item(i, PORT)->text().toInt());
        element.setAttribute("description", ui->address_table->item(i, DESCRIPTION)->text());
        root.appendChild(element);
    }
    QFile file("address_list.xml");
    if (file.open(QFile::WriteOnly))
    {
        QTextStream out(&file);
        out << doc.toString();
    }

}

void MainWindow::loadXml()
{
    QFile file("address_list.xml");
    file.open(QFile::ReadOnly);
    QDomDocument doc;
    doc.setContent(&file);
    QDomElement root = doc.documentElement();

    for (QDomElement element = root.firstChildElement("connection"); !element.isNull(); element = element.nextSiblingElement("connection"))
    {
        int current_row = newRowTable();
        ui->address_table->item(current_row, ADDRESS)->setText(element.attribute("address"));
        ui->address_table->item(current_row, PORT)->setText(element.attribute("port"));
        ui->address_table->item(current_row, DESCRIPTION)->setText(element.attribute("description"));
        connections.push_back(QSharedPointer<TcpConnectionChecker>(newConnection(element.attribute("address"), element.attribute("port").toInt())));
    }
}

int MainWindow::searchSender(QObject *sender)
{
    bool found = false;
    for (int i = 0; i < connections.size() && !found; i++)
    {
        if (connections[i].data() == sender)
            return i;
    }
    return connections.size();
}

void MainWindow::changeRowColor(int row, const QColor &color)
{
    if (row < ui->address_table->rowCount())
        for (int i = 0; i < ui->address_table->columnCount(); i++)
        {
            QBrush brush(color);
            ui->address_table->item(row, i)->setBackground(brush);
        }
}

void MainWindow::clearForm()
{
    ui->address->clear();
    ui->description->clear();
    ui->status->clear();
    ui->last_success->clear();
    ui->retry_attempt->clear();
}

void MainWindow::on_new_item_clicked()
{
    ui->address_table->setCurrentCell(-1, 0);
}

void MainWindow::on_delete_item_clicked()
{
    int current_row = ui->address_table->currentRow();
    if (current_row >= 0)
    {
        ui->address_table->setCurrentCell(-1, 0);
        ui->address_table->removeRow(current_row);
        connections.remove(current_row);
        saveXml();
    }
    else
        QMessageBox::information(this, "Information", "Select Item to delete");
}

void MainWindow::on_address_table_currentCellChanged(int currentRow, int currentColumn, int previousRow, int previousColumn)
{
    if (currentRow < 0)
    {
        clearForm();
    }
    else
    {
        auto connection = connections[currentRow].data();
        ui->address->setText(connection->getAddress());
        ui->port->setValue(connection->getPort());
        ui->description->setText(ui->address_table->item(currentRow, DESCRIPTION)->text());
        ui->last_success->setText(connection->getLastSuccessString());
        ui->retry_attempt->setText(QString::number(connection->getRetryAttempt()));
        ui->new_item->setEnabled(true);
    }
    bool selected = currentRow >= 0;
    ui->new_item->setEnabled(selected);
    ui->delete_item->setEnabled(selected);
}
