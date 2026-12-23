import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.kirigamiaddons.formcard as FormCard

Kirigami.ApplicationWindow {
    id: root

    width: 420
    height: 760
    minimumWidth: 320
    minimumHeight: 520
    visible: true
    title: "Nura Tricks"

    property bool showReposPreview: false
    property bool showTaskLog: false
    property string pendingUninstallId: ""
    property string pendingUninstallName: ""

    function tr(zh, en) {
        return backend.chineseUi ? zh : en
    }

    pageStack.initialPage: FormCard.FormCardPage {
        id: mainPage
        title: "Nura Tricks"

        actions: [
            Kirigami.Action {
                icon.name: "view-refresh"
                text: root.tr("检查更新", "Check Updates")
                enabled: !backend.busy && !backend.checkingUpdates
                onTriggered: backend.checkUpdates()
            },
            Kirigami.Action {
                icon.name: "languages"
                text: backend.chineseUi ? "EN" : "中文"
                onTriggered: backend.chineseUi = !backend.chineseUi
            }
        ]

        // 1. Hero Header Card
        FormCard.FormCard {
            Layout.topMargin: Kirigami.Units.largeSpacing

            Item {
                Layout.fillWidth: true
                implicitHeight: heroRow.implicitHeight + Kirigami.Units.largeSpacing * 2

                Rectangle {
                    anchors.fill: parent
                    radius: Kirigami.Units.cornerRadius
                    gradient: Gradient {
                        orientation: Gradient.Horizontal
                        GradientStop { position: 0.0; color: "#1A237E" }
                        GradientStop { position: 0.55; color: "#006064" }
                        GradientStop { position: 1.0; color: "#00838F" }
                    }
                    opacity: 0.94
                }

                RowLayout {
                    id: heroRow
                    anchors {
                        left: parent.left
                        right: parent.right
                        top: parent.top
                        margins: Kirigami.Units.largeSpacing
                    }
                    spacing: Kirigami.Units.largeSpacing

                    Image {
                        Layout.preferredWidth: 52
                        Layout.preferredHeight: 52
                        source: "qrc:/qt/qml/NuraTricks/eco.nura.Tricks.svg"
                        sourceSize.width: 104
                        sourceSize.height: 104
                        fillMode: Image.PreserveAspectFit
                        smooth: true
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 3

                        Controls.Label {
                            text: root.tr("Nura Tricks", "Nura Tricks")
                            color: "#FFFFFF"
                            font.bold: true
                            font.pointSize: Kirigami.Theme.defaultFont.pointSize + 3
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }

                        Controls.Label {
                            text: root.tr(
                                "配置容器国内加速源，一键安装常用桌面与 AI 软件。",
                                "Configure container mirrors and install everyday desktop & AI apps."
                            )
                            color: "#E0F7FA"
                            font.pointSize: Kirigami.Theme.smallFont.pointSize
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }
                    }
                }
            }
        }

        // 2. Notification Banner
        Kirigami.InlineMessage {
            Layout.fillWidth: true
            Layout.maximumWidth: Kirigami.Units.gridUnit * 30
            Layout.alignment: Qt.AlignHCenter
            Layout.leftMargin: Kirigami.Units.largeSpacing
            Layout.rightMargin: Kirigami.Units.largeSpacing
            Layout.topMargin: Kirigami.Units.smallSpacing
            visible: backend.bannerMessage.length > 0
            text: backend.bannerMessage
            showCloseButton: true
            type: {
                if (backend.bannerType === "positive") return Kirigami.MessageType.Positive
                if (backend.bannerType === "negative") return Kirigami.MessageType.Error
                return Kirigami.MessageType.Information
            }
            onVisibleChanged: {
                if (!visible && backend.bannerMessage.length > 0) {
                    backend.dismissBanner()
                }
            }
        }

        // 3. Active Task & Live Log Card
        FormCard.FormCard {
            visible: backend.busy || backend.checkingUpdates || backend.taskLog.length > 0
            Layout.topMargin: Kirigami.Units.smallSpacing

            Item {
                Layout.fillWidth: true
                implicitHeight: taskCol.implicitHeight + Kirigami.Units.largeSpacing * 2

                ColumnLayout {
                    id: taskCol
                    anchors {
                        left: parent.left
                        right: parent.right
                        top: parent.top
                        margins: Kirigami.Units.largeSpacing
                    }
                    spacing: Kirigami.Units.smallSpacing

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: Kirigami.Units.smallSpacing

                        Controls.BusyIndicator {
                            visible: backend.busy || backend.checkingUpdates
                            running: visible
                            Layout.preferredWidth: 22
                            Layout.preferredHeight: 22
                        }

                        Controls.Label {
                            Layout.fillWidth: true
                            font.bold: true
                            elide: Text.ElideRight
                            text: backend.checkingUpdates
                                ? root.tr("正在检查更新…", "Checking for updates...")
                                : (backend.taskTitle.length > 0
                                    ? backend.taskTitle
                                    : root.tr("运行记录", "Activity Log"))
                        }

                        Controls.Button {
                            visible: backend.busy
                            flat: true
                            icon.name: "dialog-cancel"
                            text: root.tr("取消", "Cancel")
                            onClicked: backend.cancelActiveTask()
                        }

                        Controls.Button {
                            visible: backend.taskLog.length > 0
                            flat: true
                            icon.name: root.showTaskLog ? "arrow-up" : "arrow-down"
                            text: root.showTaskLog ? root.tr("收起详情", "Hide Details") : root.tr("查看详情", "Details")
                            onClicked: root.showTaskLog = !root.showTaskLog
                        }
                    }

                    Controls.Label {
                        visible: backend.taskStep.length > 0 && !backend.checkingUpdates
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        color: Kirigami.Theme.disabledTextColor
                        font.pointSize: Kirigami.Theme.smallFont.pointSize
                        text: backend.taskStep
                    }

                    Item {
                        id: progressTrack
                        visible: backend.busy || backend.checkingUpdates
                        Layout.fillWidth: true
                        implicitHeight: 6

                        readonly property bool isIndeterminate: backend.checkingUpdates || backend.taskProgress < 0
                        readonly property real clampedProgress: Math.max(0.0, Math.min(1.0, backend.taskProgress >= 0 ? backend.taskProgress : 0.0))
                        property real indetX: -progressFill.width

                        Rectangle {
                            anchors.fill: parent
                            radius: height / 2
                            color: Qt.rgba(Kirigami.Theme.textColor.r, Kirigami.Theme.textColor.g, Kirigami.Theme.textColor.b, 0.14)
                            clip: true

                            Rectangle {
                                id: progressFill
                                height: parent.height
                                radius: height / 2
                                color: Kirigami.Theme.highlightColor
                                width: progressTrack.isIndeterminate
                                    ? Math.max(48, parent.width * 0.35)
                                    : parent.width * progressTrack.clampedProgress
                                x: progressTrack.isIndeterminate ? progressTrack.indetX : 0

                                Behavior on width {
                                    enabled: !progressTrack.isIndeterminate
                                    NumberAnimation { duration: 160 }
                                }
                            }
                        }

                        SequentialAnimation {
                            running: progressTrack.visible && progressTrack.isIndeterminate
                            loops: Animation.Infinite
                            NumberAnimation {
                                target: progressTrack
                                property: "indetX"
                                from: -progressFill.width
                                to: progressTrack.width
                                duration: 1200
                                easing.type: Easing.InOutQuad
                            }
                        }
                    }

                    ColumnLayout {
                        visible: root.showTaskLog && backend.taskLog.length > 0
                        Layout.fillWidth: true
                        spacing: 4

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 180
                            radius: 6
                            color: Qt.rgba(0, 0, 0, 0.07)
                            border.width: 1
                            border.color: Qt.rgba(Kirigami.Theme.textColor.r, Kirigami.Theme.textColor.g, Kirigami.Theme.textColor.b, 0.14)

                            Controls.ScrollView {
                                anchors.fill: parent
                                anchors.margins: 6
                                clip: true

                                Controls.TextArea {
                                    id: logArea
                                    readOnly: true
                                    wrapMode: TextEdit.WrapAnywhere
                                    text: backend.taskLog
                                    font.family: "monospace"
                                    font.pointSize: Math.max(8, Kirigami.Theme.smallFont.pointSize - 1)
                                    background: null
                                    onTextChanged: cursorPosition = length
                                }
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            Item { Layout.fillWidth: true }
                            Controls.Button {
                                flat: true
                                icon.name: "edit-copy"
                                text: root.tr("复制", "Copy")
                                onClicked: backend.copyLogToClipboard()
                            }
                        }
                    }
                }
            }
        }

        // 4. Container China Mirror Switch (Immutable RootFS-aware)
        FormCard.FormHeader {
            title: root.tr("容器软件源", "Container Mirror")
        }

        FormCard.FormCard {
            FormCard.FormSwitchDelegate {
                id: chinaMirrorSwitch
                enabled: !backend.busy
                text: root.tr("容器内部使用国内源（清华 TUNA）", "Use China Mirror in Container (TUNA)")
                description: backend.containerChinaMirror
                    ? root.tr(
                        "已开启：应用容器 (Ubuntu 24.04) 使用清华大学 TUNA 镜像，国内下载更稳定更快。",
                        "Enabled: app container (Ubuntu 24.04) uses Tsinghua TUNA mirror for faster downloads in China."
                      )
                    : root.tr(
                        "已关闭：应用容器 (Ubuntu 24.04) 使用官方源 (ports.ubuntu.com)。",
                        "Disabled: app container (Ubuntu 24.04) uses official Ubuntu mirrors (ports.ubuntu.com)."
                      )
                checked: backend.containerChinaMirror
                onToggled: backend.setContainerChinaMirror(checked)
            }

            FormCard.FormDelegateSeparator {}

            Item {
                Layout.fillWidth: true
                implicitHeight: mirrorNoteCol.implicitHeight + Kirigami.Units.largeSpacing * 2

                ColumnLayout {
                    id: mirrorNoteCol
                    anchors {
                        left: parent.left
                        right: parent.right
                        top: parent.top
                        margins: Kirigami.Units.largeSpacing
                    }
                    spacing: Kirigami.Units.smallSpacing

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: Kirigami.Units.smallSpacing

                        Controls.Label {
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                            color: Kirigami.Theme.disabledTextColor
                            font.pointSize: Kirigami.Theme.smallFont.pointSize
                            text: root.tr(
                                "宿主机为不可变只读系统（由系统 OTA 统一更新），此开关仅配置应用容器内部的 Ubuntu APT 软件源，无需管理员密码。",
                                "Host rootfs is immutable (updated via system OTA). This switch only configures Ubuntu APT mirrors inside the app container."
                            )
                        }

                        Controls.Button {
                            flat: true
                            icon.name: root.showReposPreview ? "arrow-up" : "document-preview"
                            text: root.showReposPreview
                                ? root.tr("收起", "Hide")
                                : root.tr("详情", "Info")
                            onClicked: root.showReposPreview = !root.showReposPreview
                        }
                    }

                    Rectangle {
                        visible: root.showReposPreview
                        Layout.fillWidth: true
                        implicitHeight: repoPreviewLabel.implicitHeight + 16
                        radius: 6
                        color: Qt.rgba(0, 0, 0, 0.06)

                        Controls.Label {
                            id: repoPreviewLabel
                            anchors {
                                left: parent.left
                                right: parent.right
                                top: parent.top
                                margins: 8
                            }
                            text: backend.repositoriesPreview.length > 0
                                ? backend.repositoriesPreview
                                : root.tr("暂时无法读取容器源配置", "Unable to read container mirror config")
                            font.family: "monospace"
                            font.pointSize: Math.max(8, Kirigami.Theme.smallFont.pointSize - 1)
                            wrapMode: Text.WrapAnywhere
                        }
                    }
                }
            }
        }

        // 5. Featured Apps Section
        FormCard.FormHeader {
            title: root.tr("常用软件", "Apps")
        }

        FormCard.FormCard {
            Item {
                Layout.fillWidth: true
                implicitHeight: appsBarRow.implicitHeight + Kirigami.Units.largeSpacing * 2

                Flow {
                    id: appsBarRow
                    anchors {
                        left: parent.left
                        right: parent.right
                        top: parent.top
                        margins: Kirigami.Units.largeSpacing
                    }
                    spacing: Kirigami.Units.smallSpacing

                    Controls.Button {
                        enabled: !backend.busy && !backend.checkingUpdates
                        icon.name: "view-refresh"
                        text: backend.checkingUpdates
                            ? root.tr("正在检查…", "Checking...")
                            : root.tr("检查更新", "Check Updates")
                        onClicked: backend.checkUpdates()
                    }

                    Controls.Button {
                        visible: backend.availableUpdateCount > 0
                        highlighted: true
                        enabled: !backend.busy && !backend.checkingUpdates
                        icon.name: "system-software-update"
                        text: root.tr("全部更新 (%1)", "Update All (%1)").arg(backend.availableUpdateCount)
                        onClicked: backend.upgradeAllApps()
                    }
                }
            }

            Repeater {
                model: backend.apps

                delegate: ColumnLayout {
                    required property var modelData
                    required property int index
                    Layout.fillWidth: true
                    spacing: 0

                    FormCard.FormDelegateSeparator {}

                    AppCard {
                        appData: modelData
                        zh: backend.chineseUi
                        busy: backend.busy
                        isActiveApp: backend.busy && (backend.activeAppId === modelData.id || backend.activeAppId === "all")
                        checkingUpdates: backend.checkingUpdates

                        onInstallClicked: function(appId) {
                            backend.installApp(appId)
                        }
                        onUpgradeClicked: function(appId) {
                            backend.upgradeApp(appId)
                        }
                        onLaunchClicked: function(appId) {
                            backend.launchApp(appId)
                        }
                        onUninstallClicked: function(appId, displayName) {
                            root.pendingUninstallId = appId
                            root.pendingUninstallName = displayName
                            uninstallDialog.open()
                        }
                    }
                }
            }
        }

        // Bottom Tip
        FormCard.FormSectionText {
            Layout.bottomMargin: Kirigami.Units.largeSpacing * 2
            text: root.tr(
                "首次安装应用时会自动初始化无根容器运行环境；建议开启上方的容器国内源以加快依赖下载。",
                "The first app install initializes the rootless container automatically. Enable the China mirror switch above for faster downloads in China."
            )
        }
    }

    Kirigami.PromptDialog {
        id: uninstallDialog
        title: root.tr("卸载 %1", "Remove %1").arg(root.pendingUninstallName)
        subtitle: root.tr(
            "确定要卸载 %1 吗？你的个人数据和存档都会保留。",
            "Remove %1? Your personal data and saves will be kept."
        ).arg(root.pendingUninstallName)
        standardButtons: Kirigami.Dialog.Ok | Kirigami.Dialog.Cancel
        onAccepted: {
            if (root.pendingUninstallId.length > 0) {
                backend.uninstallApp(root.pendingUninstallId)
            }
        }
    }
}
