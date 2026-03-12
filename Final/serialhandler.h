#ifndef SERIALHANDLER_H
#define SERIALHANDLER_H

#include <QObject>
#include <QSerialPort>

class SerialHandler : public QObject
{
    Q_OBJECT
public:
    explicit SerialHandler(QObject *parent = nullptr);

    // Hàm gửi lệnh QML xuống ESP32
    Q_INVOKABLE void sendCommand(const QString &cmd);

signals:

    // 1. Tốc độ & Vòng tua
    void speedChanged(int value);
    void rpmChanged(int value);

    // 2. Xi-nhan & Hazard (0: Off, 1: Left, 2: Right, 3: Hazard)
    void indicatorChanged(int state);

    // 3. Yêu cầu sang số (1: Lên, -1: Xuống)
    void gearShiftRequested(int direction);

    // 4. Đèn Pha/Cos (0: Off, 1: Low, 2: High)
    void headlightChanged(int state);

private slots:
    void readSerial(); // Slot đọc dữ liệu

private:
    void parseLine(const QString &line); // Hàm tách chuỗi
    QSerialPort *m_serial;
    QByteArray m_buffer; // Bộ đệm lưu dữ liệu chưa đủ dòng
};

#endif // SERIALHANDLER_H
