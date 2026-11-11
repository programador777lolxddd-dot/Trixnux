import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: root
    visible: true
    width: 1100
    height: 700
    minimumWidth: 800
    minimumHeight: 520
    title: "Trixnux UI 2.0 — QML"
    property bool dark: true
    property int backgroundStyle: 0
    property string activeApp: "Terminal"
    property string timeLabel: Qt.formatDateTime(new Date(), "hh:mm")
    property string history: "Trixnux QML — terminal de demostración\nEscribe help para ver los comandos.\n\n"
    property color accent: "#65f3ae"
    function command(text) {
        var c = text.trim()
        if (c === "clear") { history = ""; return }
        if (!c) return
        var answer = c === "help" ? "help, clear, echo TEXTO, whoami, version, ls, date" :
                     c === "whoami" ? "trixnux" :
                     c === "version" ? "Trixnux QML — 1.0.0 (prototipo)" :
                     c === "date" ? new Date().toLocaleString() :
                     c === "ls" ? "Escritorio/  Documentos/  Descargas/ (virtual)" :
                     c.startsWith("echo ") ? c.slice(5) : "Comando desconocido: " + c
        history += "trixnux $ " + c + "\n" + answer + "\n\n"
    }
    Timer { running: true; repeat: true; interval: 1000; onTriggered: root.timeLabel = Qt.formatDateTime(new Date(), "hh:mm") }
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0; color: root.backgroundStyle === 0 ? "#142c4f" : "#321548" }
            GradientStop { position: 0.5; color: root.backgroundStyle === 0 ? "#273889" : "#682576" }
            GradientStop { position: 1; color: "#090e1d" }
        }
    }
    Rectangle { width: 490; height: 490; radius: 245; x: root.width - 420; y: 80; color: "#353999"; opacity: 0.2; border.color: "#8fe3eb" }
    Text { x: 30; y: 32; text: "TRIXNUX"; color: "#ffffff"; font.bold: true; font.pixelSize: 37; font.letterSpacing: 4 }
    Text { x: 32; y: 80; text: "QML DESKTOP / QT QUICK"; color: "#b3d4db"; font.pixelSize: 12 }
    Column {
        x: 30; y: 165; spacing: 20
        Repeater {
            model: ["Terminal", "Archivos", "Ajustes", "Acerca de"]
            delegate: Button {
                required property string modelData
                width: 110; height: 44
                text: modelData
                onClicked: root.activeApp = modelData
            }
        }
    }
    Rectangle {
        id: appWin
        x: Math.max(160, (root.width - width) / 2)
        y: Math.max(100, (root.height - height) / 2 - 20)
        width: Math.min(620, root.width - 205)
        height: Math.min(425, root.height - 135)
        radius: 16
        color: root.dark ? "#ed101a2c" : "#f8faff"
        border.width: 1
        border.color: "#648ba4b6"
        Rectangle {
            id: header
            width: parent.width; height: 50; radius: 16
            color: root.dark ? "#20344b" : "#dae7f0"
            Text { x: 20; anchors.verticalCenter: parent.verticalCenter; text: root.activeApp; font.bold: true; font.pixelSize: 17; color: root.dark ? "#fff" : "#263747" }
            MouseArea { width: parent.width; height: parent.height; drag.target: appWin; cursorShape: Qt.SizeAllCursor }
        }
        Column {
            x: 22; y: 68; width: parent.width - 44; height: parent.height - 82; spacing: 12
            visible: root.activeApp === "Terminal"
            ScrollView {
                width: parent.width; height: parent.height - 55; clip: true
                TextArea { text: root.history; readOnly: true; color: root.dark ? "#9df1bb" : "#134929"; font.family: "monospace"; font.pixelSize: 13; wrapMode: Text.Wrap; background: null }
            }
            TextField { width: parent.width; placeholderText: "Comando de demostración"; onAccepted: { root.command(text); text = "" } }
        }
        Column {
            x: 25; y: 82; spacing: 20; visible: root.activeApp === "Archivos"
            Text { text: "Carpetas virtuales"; color: root.accent; font.pixelSize: 21 }
            Repeater {
                model: ["▣ Escritorio", "▣ Documentos", "▣ Descargas"]
                delegate: Text { required property string modelData; text: modelData; color: root.dark ? "#fff" : "#12253b"; font.pixelSize: 17 }
            }
            Text { text: "Esta vista no accede al sistema de archivos real."; color: "#afc0ce" }
        }
        Column {
            x: 25; y: 85; spacing: 19; visible: root.activeApp === "Ajustes"
            Text { text: "Personalización"; font.pixelSize: 22; color: root.accent }
            Row {
                spacing: 15
                Text { text: "Tema claro"; color: root.dark ? "#fff" : "#11263b" }
                Switch { checked: !root.dark; onToggled: root.dark = !checked }
            }
            Row {
                spacing: 15
                Text { text: "Fondo"; color: root.dark ? "#fff" : "#11263b" }
                ComboBox { model: ["Aurora", "Violeta"]; currentIndex: root.backgroundStyle; onActivated: (index) => root.backgroundStyle = index }
            }
        }
        Column {
            x: 25; y: 88; width: parent.width - 50; spacing: 18; visible: root.activeApp === "Acerca de"
            Text { text: "Trixnux UI QML"; color: root.accent; font.pixelSize: 26; font.bold: true }
            Text { width: parent.width; wrapMode: Text.Wrap; text: "Interfaz nativa de demostración para Qt 6. No es la interfaz del kernel bare-metal original ni la edición web."; color: root.dark ? "#e2f1f8" : "#293748" }
            Text { text: "Trixnux Project · QML 1.0.0"; color: root.accent }
        }
    }
    Rectangle {
        x: 15; y: root.height - height - 15; width: root.width - 30; height: 54
        radius: 16; color: "#e3112233"; border.color: "#447e9cad"
        RowLayout {
            anchors.fill: parent; anchors.leftMargin: 18; anchors.rightMargin: 20
            spacing: 10
            Repeater {
                model: ["Terminal", "Archivos", "Ajustes", "Acerca de"]
                delegate: Button { required property string modelData; text: modelData; onClicked: root.activeApp = modelData }
            }
            Item { Layout.fillWidth: true }
            Text { text: "Trixnux 2.0 · Qt 6"; color: "#b1c2d2"; font.pixelSize: 12 }
            Text { text: root.timeLabel; color: "#fff"; font.pixelSize: 16; font.bold: true }
            Button { text: "⏻"; onClicked: root.close() }
        }
    }
    function runCommand(line) {
        if (!line.trim()) return
        terminalOutput += "trixnux $ " + line + "\n"
        backend.runCommand(line)
    }
    function refreshFiles() { fileEntries = backend.listDir(currentPath) }
    function goDirectory(path) { currentPath = path; refreshFiles() }
    Connections {
        target: backend
        function onTerminalOutput(data) {
            desktop.terminalOutput = data === "\f" ? "" : (desktop.terminalOutput + data).slice(-25000)
        }
        function onStatusMessage(data) { desktop.notice = data }
    }

    Timer { running: true; repeat: true; interval: 1000; onTriggered: root.timeLabel = Qt.formatDateTime(new Date(), "hh:mm") }
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0; color: root.backgroundStyle === 0 ? "#142c4f" : "#321548" }
            GradientStop { position: 0.5; color: root.backgroundStyle === 0 ? "#273889" : "#682576" }
            GradientStop { position: 1; color: "#090e1d" }
        }
    }
    Rectangle { width: 490; height: 490; radius: 245; x: root.width - 420; y: 80; color: "#353999"; opacity: 0.2; border.color: "#8fe3eb" }
    Text { x: 30; y: 32; text: "TRIXNUX"; color: "#ffffff"; font.bold: true; font.pixelSize: 37; font.letterSpacing: 4 }
    Text { x: 32; y: 80; text: "QML DESKTOP / QT QUICK"; color: "#b3d4db"; font.pixelSize: 12 }
    Column {
        x: 30; y: 165; spacing: 20
        Repeater {
            model: ["Terminal", "Archivos", "Ajustes", "Acerca de"]
            delegate: Button {
                required property string modelData
                width: 110; height: 44
                text: modelData
                onClicked: root.activeApp = modelData
            }
        }
    }
    Rectangle {
        id: appWin
        x: Math.max(160, (root.width - width) / 2)
        y: Math.max(100, (root.height - height) / 2 - 20)
        width: Math.min(620, root.width - 205)
        height: Math.min(425, root.height - 135)
        radius: 16
        color: root.dark ? "#ed101a2c" : "#f8faff"
        border.width: 1
        border.color: "#648ba4b6"
        Rectangle {
            id: header
            width: parent.width; height: 50; radius: 16
            color: root.dark ? "#20344b" : "#dae7f0"
            Text { x: 20; anchors.verticalCenter: parent.verticalCenter; text: root.activeApp; font.bold: true; font.pixelSize: 17; color: root.dark ? "#fff" : "#263747" }
            MouseArea { width: parent.width; height: parent.height; drag.target: appWin; cursorShape: Qt.SizeAllCursor }
        }
        Column {
            x: 22; y: 68; width: parent.width - 44; height: parent.height - 82; spacing: 12
            visible: root.activeApp === "Terminal"
            ScrollView {
                width: parent.width; height: parent.height - 55; clip: true
                TextArea { text: root.history; readOnly: true; color: root.dark ? "#9df1bb" : "#134929"; font.family: "monospace"; font.pixelSize: 13; wrapMode: Text.Wrap; background: null }
            }
            TextField { width: parent.width; placeholderText: "Comando de demostración"; onAccepted: { root.command(text); text = "" } }
        }
        Column {
            x: 25; y: 82; spacing: 20; visible: root.activeApp === "Archivos"
            Text { text: "Carpetas virtuales"; color: root.accent; font.pixelSize: 21 }
            Repeater {
                model: ["▣ Escritorio", "▣ Documentos", "▣ Descargas"]
                delegate: Text { required property string modelData; text: modelData; color: root.dark ? "#fff" : "#12253b"; font.pixelSize: 17 }
            }
            Text { text: "Esta vista no accede al sistema de archivos real."; color: "#afc0ce" }
        }
        Column {
            x: 25; y: 85; spacing: 19; visible: root.activeApp === "Ajustes"
            Text { text: "Personalización"; font.pixelSize: 22; color: root.accent }
            Row {
                spacing: 15
                Text { text: "Tema claro"; color: root.dark ? "#fff" : "#11263b" }
                Switch { checked: !root.dark; onToggled: root.dark = !checked }
            }
            Row {
                spacing: 15
                Text { text: "Fondo"; color: root.dark ? "#fff" : "#11263b" }
                ComboBox { model: ["Aurora", "Violeta"]; currentIndex: root.backgroundStyle; onActivated: (index) => root.backgroundStyle = index }
            }
        }
        Column {
            x: 25; y: 88; width: parent.width - 50; spacing: 18; visible: root.activeApp === "Acerca de"
            Text { text: "Trixnux UI QML"; color: root.accent; font.pixelSize: 26; font.bold: true }
            Text { width: parent.width; wrapMode: Text.Wrap; text: "Interfaz nativa de demostración para Qt 6. No es la interfaz del kernel bare-metal original ni la edición web."; color: root.dark ? "#e2f1f8" : "#293748" }
            Text { text: "Trixnux Project · QML 1.0.0"; color: root.accent }
        }
    }
    Rectangle {
        x: 15; y: root.height - height - 15; width: root.width - 30; height: 54
        radius: 16; color: "#e3112233"; border.color: "#447e9cad"
        RowLayout {
            anchors.fill: parent; anchors.leftMargin: 18; anchors.rightMargin: 20
            spacing: 10
            Repeater {
                model: ["Terminal", "Archivos", "Ajustes", "Acerca de"]
                delegate: Button { required property string modelData; text: modelData; onClicked: root.activeApp = modelData }
            }
            Item { Layout.fillWidth: true }
            Text { text: "Qt Quick 6"; color: "#b1c2d2"; font.pixelSize: 12 }
            Text { text: root.timeLabel; color: "#fff"; font.pixelSize: 16; font.bold: true }
            Button { text: "⏻"; onClicked: root.close() }
        }
    }
        RowLayout {
            x: 16; y: 57; width: parent.width - 32; height: 45
            Button { text: "⌂"; onClicked: desktop.goDirectory(backend.homePath) }
            Button { text: "↑"; onClicked: desktop.goDirectory(desktop.currentPath + "/..") }
            TextField { Layout.fillWidth: true; text: desktop.currentPath; onAccepted: desktop.goDirectory(text) }
            Button { text: "↻"; onClicked: desktop.refreshFiles() }
        }
        ListView {
            x: 16; y: 112; width: parent.width - 32; height: parent.height - 126
            clip: true; spacing: 4; model: desktop.fileEntries
            delegate: Rectangle {
                required property var modelData
                width: ListView.view.width; height: 38; radius: 6
                color: hoverHere.containsMouse ? "#35475e" : "transparent"
                Row {
                    anchors.left: parent.left; anchors.leftMargin: 12
                    anchors.verticalCenter: parent.verticalCenter; spacing: 14
                    Text { text: modelData.isDir ? "▣" : "▤"; color: desktop.accent; font.pixelSize: 20 }
                    Text { text: modelData.name; width: fileWin.width - 110; elide: Text.ElideRight; color: nightMode ? "#eff7fe" : "#213446"; font.pixelSize: 15 }
                }
                MouseArea {
                    id: hoverHere; anchors.fill: parent; hoverEnabled: true
                    onDoubleClicked: {
                        if (modelData.isDir) desktop.goDirectory(modelData.path)
                        else { desktop.selectedFile = modelData.path; editorArea.text = backend.readText(modelData.path); desktop.editorOpen = true }
                    }
                }
            }
        }}