import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs

//1234567890ABCDEF

ApplicationWindow {
    id: root

    width: 640
    height: 390
    minimumWidth: 640
    minimumHeight: 100
    visible: true
    title: qsTr("XOR File Encoder")

    palette.window:     "#ffffff"
    palette.windowText: "#000000"
    palette.base:       "#f5f5f5"
    palette.text:       "#000000"
    palette.button:     "#e0e0e0"
    palette.buttonText: "#000000"

    ButtonGroup { id: conflictGroup }
    ButtonGroup { id: launchGroup }

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 8

            GroupBox {
                title: "Настройки"
                Layout.fillWidth: true

                GridLayout {
                    columns: 2
                    columnSpacing: 12
                    rowSpacing: 8
                    width: parent.width

                    Label { text: "Маска файлов:" }
                    TextField {
                        id: maskField
                        Layout.fillWidth: true
                        placeholderText: "Через запятую, например *.txt, *.bin"
                        enabled: !controller.running
                    }

                    Label { text: "Папка поиска:" }
                    RowLayout {
                        Layout.fillWidth: true
                        TextField {
                            id: inputPathField
                            Layout.fillWidth: true
                            placeholderText: "Папка, где искать файлы"
                            enabled: !controller.running
                        }
                        Button {
                            text: "Обзор"
                            enabled: !controller.running
                            onClicked: inputFolderDialog.open()
                        }
                    }

                    Label { text: "Папка сохранения:" }
                    RowLayout {
                        Layout.fillWidth: true
                        TextField {
                            id: outputPathField
                            Layout.fillWidth: true
                            placeholderText: "Папка для сохранения"
                            enabled: !controller.running
                        }
                        Button {
                            text: "Обзор"
                            enabled: !controller.running
                            onClicked: outputFolderDialog.open()
                        }
                    }

                    Label { text: "XOR ключ:" }
                    TextField {
                        id: xorKeyField
                        Layout.fillWidth: true
                        maximumLength: 16
                        placeholderText: "До 16 HEX символов"
                        enabled: !controller.running
                        validator: RegularExpressionValidator {
                           regularExpression: /[0-9A-Fa-f]{0,16}/
                        }
                    }

                    Item { width: 1; height: 1 }
                    CheckBox {
                        id: deleteCheck
                        text: "Удалять входные файлы после обработки"
                        enabled: !controller.running
                    }

                    Label { text: "При конфликте имён:" }
                    RowLayout {
                        enabled: !controller.running
                        RadioButton {
                            id: overwriteRadio
                            text: "Перезаписать"
                            checked: true
                            ButtonGroup.group: conflictGroup
                        }
                        RadioButton {
                            id: counterRadio
                            text: "Добавить счётчик"
                            ButtonGroup.group: conflictGroup
                        }
                    }

                    Label { text: "Режим запуска:" }
                    RowLayout {
                        enabled: !controller.running
                        RadioButton {
                            id: onceRadio
                            text: "Разовый"
                            checked: true
                            ButtonGroup.group: launchGroup
                        }
                        RadioButton {
                            id: timerRadio
                            text: "По таймеру"
                            ButtonGroup.group: launchGroup
                        }
                    }


                    Label {
                        text: "Периодичность:"
                        color: timerRadio.checked ? "#000000" : "#aaaaaa"
                    }
                    RowLayout {
                        enabled: timerRadio.checked && !controller.running
                        TextField {
                            id: timerField
                            maximumLength: 5
                            placeholderText: "10"
                            validator: RegularExpressionValidator {
                               regularExpression: /[0-9]{0,5}/
                            }
                        }
                        Label { text: "секунд" }
                    }
                }
            }

            GroupBox {
                Layout.fillWidth: true
                ColumnLayout {
                    width: parent.width
                    spacing: 8

                    RowLayout {
                        width: parent.width
                        spacing: 8

                        Button {
                            text: "Пуск"
                            Layout.fillWidth: true
                            enabled: !controller.running
                            onClicked: controller.start(
                                maskField.text,
                                inputPathField.text,
                                outputPathField.text,
                                xorKeyField.text,
                                deleteCheck.checked,
                                overwriteRadio.checked,
                                timerRadio.checked,
                                parseInt(timerField.text) || 10
                            )
                        }

                        Button {
                            text: controller.paused ? "Продолжить" : "Пауза"
                            Layout.fillWidth: true
                            enabled: controller.running
                            onClicked: controller.onPaused()
                        }

                        Button {
                            text: "Стоп"
                            Layout.fillWidth: true
                            enabled: controller.running
                            onClicked: controller.stop()
                        }
                    }

                    ProgressBar {
                        id: progressBar
                        Layout.fillWidth: true
                        value: controller.progress / 100.0
                    }

                    RowLayout {
                        Layout.fillWidth: true

                        Label {
                            text: controller.status
                            Layout.fillWidth: true
                            elide: Text.ElideRight
                        }

                        Label {
                            text: controller.progress + "%"
                            font.bold: true
                        }
                    }
                }
            }


            Item { Layout.fillHeight: true }
        }

        FolderDialog {
            id: inputFolderDialog
            title: "Выберите папку для поиска файлов"
            onAccepted: inputPathField.text = controller.urlToNativePath(selectedFolder.toString())        }

        FolderDialog {
            id: outputFolderDialog
            title: "Выберите папку для сохранения результатов"
            onAccepted: outputPathField.text = controller.urlToNativePath(selectedFolder.toString())
        }

        onClosing: function(close) {
            if (controller.running) {
                close.accepted = false
                exitDialog.open()
            }
        }

        Dialog {
            id: exitDialog
            title: "Выход"
            modal: true
            anchors.centerIn: Overlay.overlay
            standardButtons: Dialog.Yes | Dialog.No

            Label {
                text: "Идёт обработка файлов.\nОстановить и выйти?"
                padding: 8
            }

            onAccepted: {
                controller.stop()
                Qt.quit()
            }
        }
}