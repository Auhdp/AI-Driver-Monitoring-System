TEMPLATE = app
TARGET = Final
QT += core gui quick serialport core5compat quickcontrols2 network multimedia texttospeech

greaterThan(QT_MAJOR_VERSION, 5): QT += core5compat

CONFIG += c++17

SOURCES += \
    main.cpp \
    networkhandler.cpp \
    serialhandler.cpp

HEADERS += \
    networkhandler.h \
    serialhandler.h

RESOURCES += qml.qrc

QML_IMPORT_PATH += $$PWD

unix:!android {
    target.path = /opt/$${TARGET}/bin
    !isEmpty(target.path): INSTALLS += target
}
