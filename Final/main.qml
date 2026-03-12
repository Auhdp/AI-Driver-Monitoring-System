import QtQuick 2.15
import QtQuick.Window 2.15
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.3
import Style 1.0

import "./Component"
import "./Pages"

ApplicationWindow {
    id: root
    width: 1920
    height: 1080
    visible: true
    color: "#020824"

    property bool isSystemReady: false

    Component.onCompleted: root.showMaximized()


    // 1. STARTUP SCREEN

    Loader {
        id: startupLoader
        anchors.fill: parent
        z: 9999
        source: "qrc:/Pages/Startup.qml"
        active: true
        Connections {
            target: startupLoader.item
            function onLoadingFinished() {
                startupFadeOut.start()
            }
        }


        NumberAnimation on opacity {
            id: startupFadeOut
            to: 0
            duration: 800
            running: false


            onStarted: {
                root.isSystemReady = true
            }

            onFinished: {
                startupLoader.active = false
            }
        }
    }


    // 2. BACKGROUND

    background: Item {
        anchors.fill: parent
        visible: true

        Image {
            anchors.fill: parent
            source: "qrc:/Icons/dark/background.png"
            fillMode: Image.PreserveAspectCrop
        }
    }


    // 3. HEADER

    header: Header {
        id: appHeader
        visible: root.isSystemReady
        opacity: root.isSystemReady ? 1.0 : 0.0
        Behavior on opacity { NumberAnimation { duration: 500 } }
        currentGear: {
            if (mainLoader.item && mainLoader.item.currentItem && mainLoader.item.currentItem.currentGear !== undefined) {
                return mainLoader.item.currentItem.currentGear
            }
            return "P"
        }
    }


    // 4. FOOTER

    footer: Footer {
        id: footerLayout
        visible: root.isSystemReady
        opacity: root.isSystemReady ? 1.0 : 0.0
        Behavior on opacity { NumberAnimation { duration: 500 } }


        onHomeClicked: mainLoader.item.replace(null, homePageComponent)
        onContactClicked: mainLoader.item.replace(null, contactsPage)
        onMesClicked: mainLoader.item.replace(null, mesPage)

    }


    // 5. PAGES

    Component {
        id: homePageComponent
        HomePage {
            objectName: "HomePage"
        }
    }
    Component { id: mesPage; Messenger { objectName: "MessengerPage" } }
    Component { id: contactsPage; Contacts { objectName: "ContactsPage" } }

    Loader {
        id: mainLoader
        anchors.fill: parent
        active: root.isSystemReady


        opacity: active ? 1.0 : 0.0
        Behavior on opacity { NumberAnimation { duration: 800 } }

        sourceComponent: StackView {
            id: mainStack
            initialItem: homePageComponent

            Component.onCompleted: {
                root.gEagleStack = mainStack
            }
        }
    }
    }

