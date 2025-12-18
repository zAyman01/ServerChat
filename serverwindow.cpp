#include "serverwindow.h"
#include "ui_serverwindow.h"
#include <QMessageBox>
#include <QDateTime>
#include <QScrollBar>

ServerWindow::ServerWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::ServerWindow)
    , tcpServer(new QTcpServer(this))
{
    ui->setupUi(this);

    // Setup UI connections
    connect(ui->startButton, &QPushButton::clicked, this, &ServerWindow::startServer);
    connect(ui->stopButton, &QPushButton::clicked, this, &ServerWindow::stopServer);
    connect(ui->sendButton, &QPushButton::clicked, this, &ServerWindow::sendMessage);
    connect(ui->messageEdit, &QLineEdit::returnPressed, this, &ServerWindow::sendMessage);

    // Setup server connections
    connect(tcpServer, &QTcpServer::newConnection, this, &ServerWindow::newConnection);

    // Initial state
    logMessage("Server ready. Click 'Start Server' to begin.");
}

ServerWindow::~ServerWindow()
{
    delete ui;
}

void ServerWindow::startServer()
{
    quint16 port = ui->portEdit->text().toUShort();

    if (tcpServer->listen(QHostAddress::Any, port)) {
        logMessage("Server started on port " + QString::number(port));
        ui->startButton->setEnabled(false);
        ui->stopButton->setEnabled(true);
        ui->messageEdit->setEnabled(true);
        ui->statusLabel->setText("Running");
        ui->statusLabel->setStyleSheet("color: green; font-weight: bold;");
    } else {
        logMessage("Failed to start server: " + tcpServer->errorString());
        QMessageBox::critical(this, "Error", "Failed to start server!");
    }
}

void ServerWindow::stopServer()
{
    // Disconnect all clients
    for (QTcpSocket *client : clients) {
        client->disconnectFromHost();
        client->deleteLater();
    }
    clients.clear();

    // Stop server
    tcpServer->close();

    logMessage("Server stopped.");
    ui->startButton->setEnabled(true);
    ui->stopButton->setEnabled(false);
    ui->statusLabel->setText("Stopped");
    ui->statusLabel->setStyleSheet("color: red; font-weight: bold;");
    updateClientList();
}

void ServerWindow::newConnection()
{
    QTcpSocket *clientSocket = tcpServer->nextPendingConnection();
    if (!clientSocket) return;

    QString clientInfo = clientSocket->peerAddress().toString() + ":" +
                         QString::number(clientSocket->peerPort());

    clients.append(clientSocket);

    connect(clientSocket, &QTcpSocket::readyRead, this, &ServerWindow::readyRead);
    connect(clientSocket, &QTcpSocket::disconnected, this, &ServerWindow::clientDisconnected);

    logMessage("Client connected: " + clientInfo);
    updateClientList();

    // Send welcome message
    clientSocket->write(("[Server] Welcome! Connected clients: " +
                         QString::number(clients.size())).toUtf8());
}

void ServerWindow::clientDisconnected()
{
    QTcpSocket *client = qobject_cast<QTcpSocket*>(sender());
    if (!client) return;

    QString clientInfo = client->peerAddress().toString() + ":" +
                         QString::number(client->peerPort());

    clients.removeAll(client);
    client->deleteLater();

    logMessage("Client disconnected: " + clientInfo);
    updateClientList();
}

void ServerWindow::readyRead()
{
    QTcpSocket *client = qobject_cast<QTcpSocket*>(sender());
    if (!client) return;

    QByteArray data = client->readAll();
    QString message = QString::fromUtf8(data).trimmed();

    if (message.isEmpty()) return;

    QString clientInfo = client->peerAddress().toString() + ":" +
                         QString::number(client->peerPort());

    // Log and broadcast message
    logMessage(message);
    broadcastMessage(message, client);
}

void ServerWindow::sendMessage()
{
    QString message = ui->messageEdit->text().trimmed();
    if (message.isEmpty()) return;

    QString formattedMessage = "[Server] " + message;
    logMessage(formattedMessage);
    broadcastMessage(formattedMessage);

    ui->messageEdit->clear();
}

void ServerWindow::broadcastMessage(const QString &message, QTcpSocket *exclude)
{
    QByteArray data = (message + "\n").toUtf8();

    for (QTcpSocket *client : clients) {
        if (client != exclude && client->state() == QAbstractSocket::ConnectedState) {
            client->write(data);
        }
    }
}

void ServerWindow::updateClientList()
{
    ui->clientList->clear();
    for (QTcpSocket *client : clients) {
        QString clientInfo = client->peerAddress().toString() + ":" +
                             QString::number(client->peerPort());
        ui->clientList->addItem(clientInfo);
    }
    ui->clientCountLabel->setText(QString::number(clients.size()));
}

void ServerWindow::logMessage(const QString &message)
{
    QString timestamp = QDateTime::currentDateTime().toString("hh:mm:ss");
    QString logEntry = "[" + timestamp + "] " + message;

    ui->logText->append(logEntry);

    // Auto-scroll
    QScrollBar *scrollbar = ui->logText->verticalScrollBar();
    scrollbar->setValue(scrollbar->maximum());
}
