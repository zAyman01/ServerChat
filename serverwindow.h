#ifndef SERVERWINDOW_H
#define SERVERWINDOW_H

#include <QMainWindow>
#include <QTcpServer>
#include <QTcpSocket>
#include <QList>

namespace Ui {
class ServerWindow;
}

class ServerWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit ServerWindow(QWidget *parent = nullptr);
    ~ServerWindow();

private slots:
    void startServer();
    void stopServer();
    void newConnection();
    void clientDisconnected();
    void readyRead();
    void sendMessage();

private:
    Ui::ServerWindow *ui;
    QTcpServer *tcpServer;
    QList<QTcpSocket*> clients;

    void logMessage(const QString &message);
    void broadcastMessage(const QString &message, QTcpSocket *exclude = nullptr);
    void updateClientList();
};

#endif
