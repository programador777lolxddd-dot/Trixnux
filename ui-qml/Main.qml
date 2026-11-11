import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: desktop
    visible: true
    width: 1180
    height: 740
    minimumWidth: 820
    minimumHeight: 550
    title: "Trixnux UI 2.0 — QML"
    color: "#0b1020"

    property color accent: "#65f1ae"
    property bool dark: backend.getSetting("nightMode") !== "false"
    property color surface: dark ? "#f00e192b" : "#f7fbff"
    property color foreground: dark ? "#eef6fc" : "#162b41"
    property color muted: dark ? "#aac5d4" : "#4c6778"
    property int wallpaper: parseInt(backend.getSetting("wallpaper") || "0")
    property string activeApp: "terminal"
    property bool windowOpen: true
    property bool startOpen: false
    property string clock: Qt.formatDateTime(new Date(), "hh:mm")
    property string terminalLog: "Trixnux UI QML 2.0\nTerminal integrada en Linux. Para programas interactivos usa XTerm.\n\n"
    property string folder: backend.homePath
    property var files: backend.listDir(backend.homePath)
    property string editorPath: ""
    property string toast: ""

    function openApp(app) {
        activeApp = app
        windowOpen = true
        startOpen = false
    }
    function refreshFiles() { files = backend.listDir(folder) }
    function changeFolder(path) { folder = path; refreshFiles() }
    function execute(command) {
        if (!command.trim()) return
        terminalLog += "trixnux $ " + command + "\n"
        backend.runCommand(command)
    }
    function appIndex() {
        return ["terminal","files","editor","network","settings","about"].indexOf(activeApp)
    }
    function appName() {
        return ({ terminal:"Terminal", files:"Archivos", editor:"Editor de texto",
                  network:"Wi-Fi y redes", settings:"Configuración", about:"Acerca de Trixnux UI" })[activeApp] || "Trixnux"
    }
    Timer {
        interval: 1000; running: true; repeat: true
        onTriggered: desktop.clock = Qt.formatDateTime(new Date(), "hh:mm")
    }
    Connections {
        target: backend
        function onTerminalOutput(text) {
            desktop.terminalLog = text === "\f" ? "" : (desktop.terminalLog + text).slice(-28000)
        }
        function onStatusMessage(text) { desktop.toast = text }
    }

    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0; color: wallpaper === 0 ? "#132b4b" : wallpaper === 1 ? "#37174f" : "#133d45" }
            GradientStop { position: 0.55; color: wallpaper === 0 ? "#263d80" : wallpaper === 1 ? "#452062" : "#14605f" }
            GradientStop { position: 1; color: "#080f20" }
        }
    }
    Rectangle {
        width: 410; height: 410; radius: 205
        x: desktop.width - 330; y: 95
        color: "#263c9d"; opacity: 0.16
        border.width: 3; border.color: "#76d9f2"
    }
    Rectangle {
        width: 315; height: 315; radius: 160
        x: desktop.width - 285; y: 145
        color: "transparent"; border.width: 2; border.color: "#609be6"
        rotation: 25; opacity: 0.55
    }
    Text {
        x: 37; y: 35
        text: "TRIXNUX"; color: "#ffffff"; font.pixelSize: 40; font.bold: true; font.letterSpacing: 4
    }
    Text {
        x: 39; y: 86
        text: "QT QUICK 6  •  QML DESKTOP"
        color: "#b6d9df"; font.pixelSize: 12; font.letterSpacing: 2
    }
    Column {
        x: 30; y: 155; spacing: 12
        Repeater {
            model: [
                { label: "Terminal", icon: ">_", app: "terminal" },
                { label: "Archivos", icon: "▣", app: "files" },
                { label: "Editor", icon: "✎", app: "editor" },
                { label: "Red", icon: "⌁", app: "network" },
                { label: "Ajustes", icon: "⚙", app: "settings" }
            ]
            delegate: Rectangle {
                required property var modelData
                width: 112; height: 63; radius: 12
                color: iconMouse.containsMouse ? "#8020304b" : "transparent"
                Row {
                    spacing: 10; anchors.verticalCenter: parent.verticalCenter; anchors.left: parent.left; anchors.leftMargin: 9
                    Text { text: modelData.icon; color: desktop.accent; font.pixelSize: 23; font.bold: true }
                    Text { text: modelData.label; color: "#eff9fc"; font.pixelSize: 13; anchors.verticalCenter: parent.verticalCenter }
                }
                MouseArea {
                    id: iconMouse
                    anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                    onDoubleClicked: desktop.openApp(modelData.app)
                    onClicked: desktop.openApp(modelData.app)
                }
            }
        }
    }

    Rectangle {
        id: appWindow
        width: Math.min(740, desktop.width - 205)
        height: Math.min(480, desktop.height - 140)
        x: Math.max(145, (desktop.width - width) / 2)
        y: Math.max(95, (desktop.height - height) / 2 - 20)
        visible: desktop.windowOpen
        radius: 16; color: desktop.surface
        border.width: 1; border.color: "#6b8daeb8"
        clip: true
        Rectangle {
            id: titleBar
            width: parent.width; height: 51; radius: 16
            color: desktop.dark ? "#20354a" : "#dfe9f2"
            Text {
                x: 18; anchors.verticalCenter: parent.verticalCenter
                text: "●   " + desktop.appName()
                color: desktop.foreground; font.bold: true; font.pixelSize: 16
            }
            MouseArea { x: 0; y: 0; height: parent.height; width: parent.width - 125; drag.target: appWindow; cursorShape: Qt.SizeAllCursor }
            Button { anchors.right: parent.right; anchors.rightMargin: 10; anchors.verticalCenter: parent.verticalCenter; text: "×"; flat: true; onClicked: desktop.windowOpen = false }
        }
        StackLayout {
            anchors.top: titleBar.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.margins: 16
            currentIndex: Math.max(0, desktop.appIndex())

            Item {
                ColumnLayout {
                    anchors.fill: parent; spacing: 10
                    ScrollView {
                        Layout.fillWidth: true; Layout.fillHeight: true; clip: true
                        TextArea {
                            text: desktop.terminalLog
                            readOnly: true; wrapMode: TextEdit.WrapAnywhere
                            color: desktop.dark ? "#9af8be" : "#153a28"
                            font.family: "monospace"; font.pixelSize: 13
                            background: Rectangle { radius: 9; color: desktop.dark ? "#101a2e" : "#e8f2eb" }
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true; spacing: 8
                        Text { text: "$"; color: desktop.accent; font.pixelSize: 19 }
                        TextField {
                            id: commandField
                            Layout.fillWidth: true
                            placeholderText: "Comando de Linux"
                            onAccepted: { desktop.execute(text); text = "" }
                        }
                        Button { text: "Detener"; onClicked: backend.stopCommand() }
                        Button { text: "Limpiar"; onClicked: desktop.terminalLog = "" }
                    }
                }
            }

            Item {
                ColumnLayout {
                    anchors.fill: parent; spacing: 10
                    RowLayout {
                        Layout.fillWidth: true
                        Button { text: "⌂"; onClicked: desktop.changeFolder(backend.homePath) }
                        Button { text: "↑"; onClicked: desktop.changeFolder(desktop.folder + "/..") }
                        TextField {
                            Layout.fillWidth: true
                            text: desktop.folder
                            onAccepted: desktop.changeFolder(text)
                        }
                        Button { text: "↻"; onClicked: desktop.refreshFiles() }
                    }
                    ListView {
                        Layout.fillWidth: true; Layout.fillHeight: true
                        clip: true; spacing: 4; model: desktop.files
                        delegate: Rectangle {
                            required property var modelData
                            width: ListView.view.width; height: 43; radius: 7
                            color: fileMouse.containsMouse ? (desktop.dark ? "#2b455d" : "#dfedf5") : "transparent"
                            Row {
                                x: 15; anchors.verticalCenter: parent.verticalCenter; spacing: 14
                                Text { text: modelData.isDir ? "▣" : "▤"; color: desktop.accent; font.pixelSize: 21 }
                                Text { text: modelData.name; color: desktop.foreground; font.pixelSize: 15; width: appWindow.width - 110; elide: Text.ElideRight }
                            }
                            MouseArea {
                                id: fileMouse; anchors.fill: parent; hoverEnabled: true
                                onDoubleClicked: {
                                    if (modelData.isDir) desktop.changeFolder(modelData.path)
                                    else {
                                        desktop.editorPath = modelData.path
                                        editArea.text = backend.readText(modelData.path)
                                        desktop.openApp("editor")
                                    }
                                }
                            }
                        }
                    }
                    Text { text: "Doble clic: abrir carpeta o editar archivo de texto"; color: desktop.muted; font.pixelSize: 11 }
                }
            }

            Item {
                ColumnLayout {
                    anchors.fill: parent
                    RowLayout {
                        Layout.fillWidth: true
                        Text { text: desktop.editorPath || "Abre un archivo desde Archivos"; color: desktop.muted; elide: Text.ElideMiddle; Layout.fillWidth: true }
                        Button { text: "Guardar"; onClicked: backend.saveText(desktop.editorPath, editArea.text) }
                    }
                    ScrollView {
                        Layout.fillWidth: true; Layout.fillHeight: true; clip: true
                        TextArea {
                            id: editArea
                            selectByMouse: true; font.family: "monospace"; font.pixelSize: 14
                            color: desktop.foreground
                            background: Rectangle { radius: 8; color: desktop.dark ? "#14243a" : "#eef5fa" }
                        }
                    }
                }
            }

            Item {
                ColumnLayout {
                    anchors.fill: parent; spacing: 13
                    Text { text: "Conexiones"; font.pixelSize: 23; font.bold: true; color: desktop.accent }
                    Text { text: "Wi-Fi: " + backend.wifiStatus; color: desktop.foreground; font.pixelSize: 18 }
                    Row {
                        spacing: 8
                        Button { text: "Activar Wi-Fi"; onClicked: backend.toggleWifi(true) }
                        Button { text: "Desactivar"; onClicked: backend.toggleWifi(false) }
                        Button { text: "Buscar redes"; onClicked: networks.model = backend.wifiNetworks() }
                    }
                    Text { text: "Redes detectadas:"; color: desktop.foreground }
                    ListView {
                        id: networks
                        Layout.fillWidth: true; Layout.fillHeight: true; model: backend.wifiNetworks(); clip: true
                        delegate: Text { required property string modelData; text: "⌁  " + modelData; color: desktop.foreground; font.pixelSize: 14 }
                    }
                    Text { text: "NetworkManager se encarga de gestionar las conexiones y contraseñas."; color: desktop.muted; wrapMode: Text.Wrap; Layout.fillWidth: true; font.pixelSize: 11 }
                }
            }

            Item {
                ColumnLayout {
                    anchors.fill: parent; spacing: 19
                    Text { text: "Personalizar Trixnux UI"; color: desktop.accent; font.pixelSize: 22; font.bold: true }
                    RowLayout {
                        Layout.fillWidth: true
                        Text { text: "Tema claro"; color: desktop.foreground; Layout.fillWidth: true }
                        Switch {
                            checked: !desktop.dark
                            onToggled: {
                                desktop.dark = !checked
                                backend.setSetting("nightMode", String(desktop.dark))
                            }
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Text { text: "Fondo de pantalla"; color: desktop.foreground; Layout.fillWidth: true }
                        ComboBox {
                            model: ["Aurora", "Violeta", "Esmeralda"]
                            currentIndex: desktop.wallpaper
                            onActivated: (index) => {
                                desktop.wallpaper = index
                                backend.setSetting("wallpaper", String(index))
                            }
                        }
                    }
                    Text { text: "Las preferencias se guardan en esta sesión."; color: desktop.muted; font.pixelSize: 12 }
                }
            }

            Item {
                ColumnLayout {
                    anchors.fill: parent; spacing: 19
                    Text { text: "TRIXNUX UI 2.0"; font.pixelSize: 29; font.bold: true; color: desktop.accent }
                    Text { text: "Escritorio nativo Qt Quick 6 / QML para Linux."; color: desktop.foreground; font.pixelSize: 17; Layout.fillWidth: true; wrapMode: Text.Wrap }
                    Text { text: "La edición Live usa el kernel Linux y las bibliotecas Qt 6. No sustituye ni modifica el kernel original del proyecto Trixnux."; color: desktop.muted; Layout.fillWidth: true; wrapMode: Text.Wrap }
                    Button { text: "Repositorio de Trixnux"; onClicked: Qt.openUrlExternally("https://gitlab.com/Xevrion/Trixnux") }
                }
            }
        }
    }

    Rectangle {
        id: startMenu
        x: 17; y: desktop.height - height - 80
        width: 254; height: 340; radius: 17
        visible: desktop.startOpen; z: 5
        color: "#ef0b1a2e"; border.color: "#5d9bc1c5"
        Column {
            anchors.fill: parent; anchors.margins: 14; spacing: 6
            Text { text: "TRIXNUX"; color: desktop.accent; font.pixelSize: 21; font.bold: true }
            Repeater {
                model: ["Terminal","Archivos","Editor","Redes","Configuración","Acerca de","Firefox"]
                delegate: Button {
                    required property string modelData
                    width: parent.width; height: 36
                    text: modelData
                    onClicked: {
                        if (modelData === "Firefox") { Qt.openUrlExternally("https://www.mozilla.org"); desktop.startOpen = false }
                        else desktop.openApp(({Terminal:"terminal",Archivos:"files",Editor:"editor",Redes:"network",Configuración:"settings","Acerca de":"about"})[modelData])
                    }
                }
            }
        }
    }
    Rectangle {
        id: dock
        x: 15; y: desktop.height - height - 15
        width: desktop.width - 30; height: 55; radius: 16; z: 10
        color: "#e8112336"; border.color: "#5286a6a9"
        RowLayout {
            anchors.fill: parent; anchors.leftMargin: 12; anchors.rightMargin: 18
            spacing: 9
            Button { text: "T  Aplicaciones"; onClicked: desktop.startOpen = !desktop.startOpen }
            Button { text: ">_"; onClicked: desktop.openApp("terminal") }
            Button { text: "▣"; onClicked: desktop.openApp("files") }
            Button { text: "✎"; onClicked: desktop.openApp("editor") }
            Button { text: "⌁"; onClicked: desktop.openApp("network") }
            Button { text: "⚙"; onClicked: desktop.openApp("settings") }
            Item { Layout.fillWidth: true }
            Text { text: "Trixnux 2.0  •  Qt 6"; color: "#b6cfdd"; font.pixelSize: 12 }
            Text { text: desktop.clock; font.bold: true; font.pixelSize: 16; color: "#fff" }
            Button { text: "⏻"; onClicked: desktop.close() }
        }
    }
    Rectangle {
        width: 320; height: 44; x: desktop.width - width - 20; y: 16; z: 20
        visible: desktop.toast.length > 0; radius: 10
        color: "#e51a354a"; border.color: desktop.accent
        Text { anchors.fill: parent; anchors.margins: 10; text: desktop.toast; color: "white"; elide: Text.ElideRight }
        MouseArea { anchors.fill: parent; onClicked: desktop.toast = "" }
    }
}
