#include "networkhandler.h"
#include <QDebug>
#include <QHostAddress>

// Cấu hình Server
const QString SERVER_IP = "127.0.0.1";
const quint16 SERVER_PORT = 65432;

NetworkHandler::NetworkHandler(QObject *parent) : QObject(parent)
{
    socket = new QTcpSocket(this);

    // Kết nối tín hiệu
    connect(socket, &QTcpSocket::readyRead, this, &NetworkHandler::onReadyRead);

    // Xử lý sự kiện kết nối/ngắt kết nối n
    connect(socket, &QTcpSocket::connected, this, [](){
        qDebug() << "Successfully connected to the AI Server!!!";
    });
    connect(socket, &QTcpSocket::disconnected, this, [](){
        qDebug() << "Disconnected from AI Server!";
    });

    // Bắt đầu kết nối
    qDebug() << "Searching for Server at " << SERVER_IP << ":" << SERVER_PORT << "...";
    socket->connectToHost(QHostAddress(SERVER_IP), SERVER_PORT);
}

void NetworkHandler::sendCommand(QString message)
{
    if (socket->state() == QAbstractSocket::ConnectedState) {
        socket->write(message.toUtf8());
        socket->flush();
        qDebug() << "Client sent:" << message;
    } else {
        qDebug() << "Socket not connected! Trying to reconnect...";
        socket->connectToHost(QHostAddress(SERVER_IP), SERVER_PORT);
    }
}

void NetworkHandler::onReadyRead()
{
    // 1. Đọc dữ liệu thô
    QByteArray data = socket->readAll();
    QString message = QString::fromUtf8(data);

    // Xử lý trường hợp dính ký tự xuống dòng (\n)
    message = message.trimmed();

    // 2. Xử lý giao thức "CODE|MESSAGE|BELT"
    if (message.contains("|")) {
        QStringList parts = message.split('|');

        if (parts.size() >= 3) {
            QString code = parts[0];
            QString msg = parts[1];

            bool isBeltOk = (parts[2].trimmed() == "1");

            emit aiResultReceived(code, msg, isBeltOk);
        }
        else if (parts.size() >= 2) {
            emit aiResultReceived(parts[0], parts[1], true);
        }
    }
}
