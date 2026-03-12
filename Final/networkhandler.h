#ifndef NETWORKHANDLER_H
#define NETWORKHANDLER_H

#include <QObject>
#include <QTcpSocket>

class NetworkHandler : public QObject
{
    Q_OBJECT
public:
    explicit NetworkHandler(QObject *parent = nullptr);

    // Hàm QML gửi lệnh
    Q_INVOKABLE void sendCommand(QString message);

signals:
    // Tín hiệu gửi về QML
    void aiResultReceived(QString status, QString msg, bool isBeltOk);

private slots:
    void onReadyRead(); // Đọc dữ liệu được gửi về

private:
    QTcpSocket *socket;
};

#endif // NETWORKHANDLER_H
