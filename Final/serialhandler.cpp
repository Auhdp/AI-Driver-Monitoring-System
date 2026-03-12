#include "serialhandler.h"
#include <QDebug>
#include <QSerialPortInfo>

SerialHandler::SerialHandler(QObject *parent)
    : QObject(parent)
{
    m_serial = new QSerialPort(this);
    // 1.  (Auto-detect ESP32)
    QString portName;
    foreach (const QSerialPortInfo &info, QSerialPortInfo::availablePorts()) {
        if (info.portName().contains("USB") ||
            info.description().contains("CP210") ||
            info.description().contains("CH340") ||
            info.description().contains("USB Serial")) {

            portName = info.portName();
            qDebug() << "--> Found ESP32 at:" << portName;
            break;
        }
    }

    if (portName.isEmpty()) {
        qDebug() << "ESP32 not found! Trying default COM3...";
        portName = "COM3";
    }

    // 2. CẤU HÌNH KẾT NỐI
    m_serial->setPortName(portName);
    m_serial->setBaudRate(QSerialPort::Baud115200);
    m_serial->setDataBits(QSerialPort::Data8);
    m_serial->setParity(QSerialPort::NoParity);
    m_serial->setStopBits(QSerialPort::OneStop);
    m_serial->setFlowControl(QSerialPort::NoFlowControl);

    // 3. MỞ CỔNG

    if (m_serial->open(QIODevice::ReadWrite)) {
        connect(m_serial, &QSerialPort::readyRead, this, &SerialHandler::readSerial);
        qDebug() << "✅ Serial connected successfully to" << portName;
    } else {
        qDebug() << "❌ Serial open failed!" << m_serial->errorString();
    }
}

// Hàm gửi lệnh từ Máy tính -> ESP32
void SerialHandler::sendCommand(const QString &cmd) {
    if (m_serial->isOpen()) {
        QString fullCmd = cmd + "\n";
        m_serial->write(fullCmd.toUtf8());
    }
}

// Hàm đọc dữ liệu từ ESP32 -> Máy tính
void SerialHandler::readSerial() {
    m_buffer += m_serial->readAll();


    while (m_buffer.contains('\n')) {
        int index = m_buffer.indexOf('\n');
        QString line = m_buffer.left(index).trimmed();
        m_buffer = m_buffer.mid(index + 1);

        if (!line.isEmpty()) {
            parseLine(line);
        }
    }
}

// Hàm phân tích logic
void SerialHandler::parseLine(const QString &line) {

    // A. TỐC ĐỘ & RPM (Dạng: "S:50,R:2000")

    if (line.startsWith("S:")) {

        QStringList parts = line.split(',');

        for (const QString &part : parts) {

            if (part.startsWith("S:")) {
                bool ok;
                int speed = part.mid(2).toInt(&ok);
                if (ok) emit speedChanged(speed);
            }

            else if (part.startsWith("R:")) {
                bool ok;
                int rpm = part.mid(2).toInt(&ok);
                if (ok) emit rpmChanged(rpm);
            }
        }
        return;
    }


    // B.  XI-NHAN & HAZARD
    if (line.contains("IND:LEFT")) {
        emit indicatorChanged(1);
    }
    else if (line.contains("IND:RIGHT")) {
        emit indicatorChanged(2);
    }
    else if (line.contains("IND:HAZARD")) {
        emit indicatorChanged(3);
    }
    else if (line.contains("IND:OFF")) {
        emit indicatorChanged(0);
    }


    // C.  SỐ

    else if (line == "GEAR_UP") {
        emit gearShiftRequested(1);
    }
    else if (line == "GEAR_DOWN") {
        emit gearShiftRequested(-1);
    }


    // D.  PHA / COS

    else if (line.contains("LIGHT:HIGH")) {
        emit headlightChanged(2);
    }
    else if (line.contains("LIGHT:LOW")) {
        emit headlightChanged(1);
    }
    else if (line.contains("LIGHT:OFF")) {
        emit headlightChanged(0);
    }
}
