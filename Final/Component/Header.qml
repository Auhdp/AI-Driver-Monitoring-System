import QtQuick 2.9
import QtQuick.Controls 2.5
import QtQuick.Layouts 1.3
import Style 1.0

Image {
    id: headerRoot
    source: Style.isDark ? "qrc:/Icons/dark/top_dark.png" : "qrc:/Icons/topbar.svg"
    width: parent.width
    height: 80
    fillMode: Image.PreserveAspectCrop

    property string driverStatus: "STOPPED"
    property string currentGear: "P"
    // ============================================================
    // KẾT NỐI TÍN HIỆU TỪ ESP32 (BACKEND -> HMI)
    // ============================================================
    Connections {
        target: serialHandler

        // 1. Xử lý Xi-nhan / Hazard (Giữ nguyên)
        function onIndicatorChanged(status) {
            if (status === 0) {
                leftIndicator.checked = false
                rightIndicator.checked = false
                hazardBtn.checked = false
            } else if (status === 1) {
                leftIndicator.checked = true
                rightIndicator.checked = false
                hazardBtn.checked = false
            } else if (status === 2) {
                leftIndicator.checked = false
                rightIndicator.checked = true
                hazardBtn.checked = false
            } else if (status === 3) {
                leftIndicator.checked = true
                rightIndicator.checked = true
                hazardBtn.checked = true
            }
        }

        // 2. Xử lý Đèn Pha / Cos
        function onHeadlightChanged(status) {
            if (status === 0) {
                // Tắt hết
                lowBeamBtn.checked = false
                highBeamBtn.checked = false
            }
            else if (status === 1) {
                // Cos sáng - Pha tắt
                lowBeamBtn.checked = true
                highBeamBtn.checked = false
            }
            else if (status === 2) {

                lowBeamBtn.checked = false
                highBeamBtn.checked = true
            }
        }
    }

    RowLayout {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.verticalCenter: parent.verticalCenter
        width: parent.width * 0.85

        PrefsLabel {
            text: new Date().toLocaleDateString(Qt.locale(), "dd/MM/yyyy")
            color: "#cccccc"
        }

        Item { Layout.fillWidth: true }

        // DÃY ICON TRUNG TÂM
        RowLayout {
            Layout.preferredWidth: parent.width * 0.5
            spacing: 15
            Layout.alignment: Qt.AlignHCenter

            // --- A. XI-NHAN TRÁI ---
            IconButton {
                id: leftIndicator
                roundIcon: true; iconWidth: 60; iconHeight: 60; checkable: true
                setIcon: checked ? "qrc:/Icons/topIcons/icn_leftindicator_glow.svg" : "qrc:/Icons/topIcons/icn_leftindicator.svg"

                SequentialAnimation {
                    running: leftIndicator.checked; loops: Animation.Infinite
                    OpacityAnimator { target: leftIndicator.roundIcon ? leftIndicator.roundIconSource : leftIndicator.iconSource; from: 0.3; to: 1; duration: 400 }
                    OpacityAnimator { target: leftIndicator.roundIcon ? leftIndicator.roundIconSource : leftIndicator.iconSource; from: 1; to: 0.3; duration: 400 }
                    onRunningChanged: { if (!running) { var t = leftIndicator.roundIcon ? leftIndicator.roundIconSource : leftIndicator.iconSource; if(t) t.opacity = 1 } }
                }

                onClicked: {
                    if (checked) {
                        rightIndicator.checked = false; hazardBtn.checked = false;
                        serialHandler.sendCommand("CMD:IND_LEFT")
                    } else {
                        serialHandler.sendCommand("CMD:IND_OFF")
                    }
                }
            }

            // --- B. ĐÈN COS (LOW BEAM) ---
            IconButton {
                id: lowBeamBtn
                roundIcon: true; iconWidth: 60; iconHeight: 60; checkable: true

                // Icon: Xanh lá hoặc Vàng khi bật
                setIcon: checked ? "qrc:/Icons/topIcons/icn_lowbeam_glow.svg" : "qrc:/Icons/topIcons/icn_lowbeam.svg"

                onClicked: {
                    if (checked) {
                        // Bật Cos -> Gửi lệnh ON -> Tắt nút Pha đi (Logic loại trừ)
                        highBeamBtn.checked = false
                        serialHandler.sendCommand("CMD:LOWBEAM_ON")
                    } else {
                        // Tắt Cos -> Gửi lệnh OFF
                        serialHandler.sendCommand("CMD:LOWBEAM_OFF")
                    }
                }
            }

            // --- C. HAZARD ---
            IconButton {
                id: hazardBtn
                roundIcon: true; iconWidth: 40; iconHeight: 40; checkable: true
                setIcon: checked ? "qrc:/Icons/hazard_light_checked.png" : "qrc:/Icons/hazard_light.svg"

                SequentialAnimation {
                    running: hazardBtn.checked; loops: Animation.Infinite
                    OpacityAnimator { target: hazardBtn.roundIcon ? hazardBtn.roundIconSource : hazardBtn.iconSource; from: 0.5; to: 1; duration: 400 }
                    OpacityAnimator { target: hazardBtn.roundIcon ? hazardBtn.roundIconSource : hazardBtn.iconSource; from: 1; to: 0.5; duration: 400 }
                    onRunningChanged: { if (!running) { var t = hazardBtn.roundIcon ? hazardBtn.roundIconSource : hazardBtn.iconSource; if(t) t.opacity = 1 } }
                }

                onClicked: {
                    if (checked) {
                        leftIndicator.checked = true; rightIndicator.checked = true;
                        serialHandler.sendCommand("CMD:HAZARD_ON")
                    } else {
                        leftIndicator.checked = false; rightIndicator.checked = false;
                        serialHandler.sendCommand("CMD:HAZARD_OFF")
                    }
                }
            }
            // D. AI - KẾT NỐI VỚI NETWORK HANDLER
            Connections {
                target: networkHandler

                function onAiResultReceived(code, msg) {
                    console.log("AI Status: " + code + " | Msg: " + msg)

                    // 1. Xử lý DANGER
                    if (code === "DANGER") {
                        if (headerRoot.driverStatus !== "DANGER") {
                            headerRoot.driverStatus = "DANGER"
                            serialHandler.sendCommand("CMD:ALERT_DANGER")
                        }
                    }
                    // 2. Xử lý WARNING
                    else if (code.indexOf("WARN") === 0) {
                        if (headerRoot.driverStatus !== "WARNING") {
                            headerRoot.driverStatus = "WARNING"
                            serialHandler.sendCommand("CMD:ALERT_WARN")
                        }
                    }
                    // 3. Xử lý AN TOÀN
                    else if (code === "SAFE") {
                        if (headerRoot.driverStatus !== "STOPPED" && headerRoot.driverStatus !== "DRIVING") {
                            headerRoot.driverStatus = "DRIVING"
                            serialHandler.sendCommand("CMD:ALERT_OFF")
                        }
                    }
                }
            }

            IconButton {
                id: steeringBtn
                roundIcon: true
                iconWidth: 60; iconHeight: 60
                checkable: false

                setIcon: {
                    switch(headerRoot.driverStatus) {
                    case "DRIVING": return "qrc:/Icons/driving_blue.png"
                    case "WARNING": return "qrc:/Icons/driving_yellow.png"
                    case "DANGER":  return "qrc:/Icons/driving_red.png"
                    case "STOPPED": return "qrc:/Icons/driving.png"
                    default:        return "qrc:/Icons/driving.png"
                    }
                }

                SequentialAnimation {
                    running: headerRoot.driverStatus === "DANGER"
                    loops: Animation.Infinite
                    OpacityAnimator { target: steeringBtn; from: 1.0; to: 0.3; duration: 300 }
                    OpacityAnimator { target: steeringBtn; from: 0.3; to: 1.0; duration: 300 }
                    onRunningChanged: if (!running) steeringBtn.opacity = 1.0
                }

                onClicked: {
                    if (headerRoot.driverStatus === "STOPPED") {
                        headerRoot.driverStatus = "DRIVING"
                        // Gửi lệnh mở kết nối AI hoặc chuẩn bị hệ thống
                        networkHandler.sendCommand("CMD:START")
                    } else {
                        headerRoot.driverStatus = "STOPPED"
                        serialHandler.sendCommand("CMD:ALERT_OFF")
                        networkHandler.sendCommand("CMD:STOP")
                    }
                }
            }

            //     E. Parking
            IconButton {
                id: gearBtn
                roundIcon: true
                iconWidth: 60; iconHeight: 60
                checkable: false


                property bool isParked: (headerRoot.currentGear === "P")


                setIcon: isParked ? "qrc:/Icons/car_p2.png" : "qrc:/Icons/car_p.png"


                SequentialAnimation {
                    running: gearBtn.isParked
                    loops: Animation.Infinite
                    alwaysRunToEnd: true


                    ParallelAnimation {
                        NumberAnimation { target: gearBtn; property: "scale"; to: 1.1; duration: 800; easing.type: Easing.InOutQuad }
                        NumberAnimation { target: gearBtn; property: "opacity"; to: 0.7; duration: 800; easing.type: Easing.InOutQuad }
                    }

                    ParallelAnimation {
                        NumberAnimation { target: gearBtn; property: "scale"; to: 1.0; duration: 800; easing.type: Easing.InOutQuad }
                        NumberAnimation { target: gearBtn; property: "opacity"; to: 1.0; duration: 800; easing.type: Easing.InOutQuad }
                    }
                }


                onIsParkedChanged: {
                    if (!isParked) {
                        gearBtn.scale = 1.0
                        gearBtn.opacity = 1.0
                    }
                }
            }
            // --- F. ĐÈN PHA (HIGH BEAM) ---
            IconButton {
                id: highBeamBtn
                roundIcon: true; iconWidth: 60; iconHeight: 60; checkable: true
                setIcon: checked ? "qrc:/Icons/topIcons/icn_highbeam_glow.svg" : "qrc:/Icons/topIcons/icn_highbeam.svg"

                onClicked: {
                    if (checked) {
                        lowBeamBtn.checked = false
                        serialHandler.sendCommand("CMD:HIGHBEAM_ON")
                    } else {
                        // Tắt Pha -> Gửi lệnh OFF
                        serialHandler.sendCommand("CMD:HIGHBEAM_OFF")
                    }
                }
            }

            // --- G. XI-NHAN PHẢI ---
            IconButton {
                id: rightIndicator
                roundIcon: true; iconWidth: 60; iconHeight: 60; checkable: true
                setIcon: rightIndicator.checked ? "qrc:/Icons/topIcons/icn_rightindicator _glow.svg" : "qrc:/Icons/topIcons/icn_rightindicator.svg"

                SequentialAnimation {
                    running: rightIndicator.checked; loops: Animation.Infinite
                    OpacityAnimator { target: rightIndicator.roundIcon ? rightIndicator.roundIconSource : rightIndicator.iconSource; from: 0.3; to: 1; duration: 400 }
                    OpacityAnimator { target: rightIndicator.roundIcon ? rightIndicator.roundIconSource : rightIndicator.iconSource; from: 1; to: 0.3; duration: 400 }
                    onRunningChanged: { if (!running) { var t = rightIndicator.roundIcon ? rightIndicator.roundIconSource : rightIndicator.iconSource; if(t) t.opacity = 1 } }
                }

                onClicked: {
                    if (checked) {
                        leftIndicator.checked = false; hazardBtn.checked = false;
                        serialHandler.sendCommand("CMD:IND_RIGHT")
                    } else {
                        serialHandler.sendCommand("CMD:IND_OFF")
                    }
                }
            }
        }

        Item { Layout.fillWidth: true }

        PrefsLabel {
            text: new Date().toLocaleTimeString(Qt.locale(), "hh:mm AP")
            color: "#ffffff"
            font.bold: true
        }
    }
}
