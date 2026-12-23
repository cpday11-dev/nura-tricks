import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Item {
    id: cardRoot

    required property var appData
    required property bool zh
    required property bool busy
    required property bool isActiveApp
    required property bool checkingUpdates

    signal installClicked(string appId)
    signal upgradeClicked(string appId)
    signal launchClicked(string appId)
    signal uninstallClicked(string appId, string displayName)

    readonly property string appId: appData.id ?? ""
    readonly property string displayName: zh ? (appData.nameZh ?? appData.name ?? "") : (appData.name ?? "")
    readonly property string descText: zh ? (appData.descriptionZh ?? appData.description ?? "") : (appData.description ?? "")
    readonly property bool isInstalled: Boolean(appData.installed)
    readonly property bool hasUpdate: Boolean(appData.updateAvailable)
    readonly property string installedVer: appData.installedVersion ?? ""
    readonly property string latestVer: appData.latestVersion ?? ""

    implicitHeight: contentCol.implicitHeight + Kirigami.Units.largeSpacing * 2
    Layout.fillWidth: true

    ColumnLayout {
        id: contentCol
        anchors {
            left: parent.left
            right: parent.right
            top: parent.top
            margins: Kirigami.Units.largeSpacing
        }
        spacing: Kirigami.Units.smallSpacing + 2

        RowLayout {
            Layout.fillWidth: true
            spacing: Kirigami.Units.largeSpacing

            Item {
                Layout.preferredWidth: 48
                Layout.preferredHeight: 48
                Layout.alignment: Qt.AlignTop

                Image {
                    anchors.fill: parent
                    source: appData.iconResource ?? ""
                    sourceSize.width: 96
                    sourceSize.height: 96
                    fillMode: Image.PreserveAspectFit
                    smooth: true
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 4

                RowLayout {
                    Layout.fillWidth: true
                    spacing: Kirigami.Units.smallSpacing

                    Controls.Label {
                        text: cardRoot.displayName
                        font.bold: true
                        font.pointSize: Kirigami.Theme.defaultFont.pointSize + 1
                        elide: Text.ElideRight
                        Layout.fillWidth: true
                    }

                    Controls.Label {
                        visible: cardRoot.isActiveApp || cardRoot.hasUpdate || cardRoot.isInstalled
                        font.pointSize: Kirigami.Theme.smallFont.pointSize
                        font.bold: cardRoot.isActiveApp || cardRoot.hasUpdate
                        color: {
                            if (cardRoot.isActiveApp) {
                                return Kirigami.Theme.highlightColor
                            }
                            if (cardRoot.hasUpdate) {
                                return Kirigami.Theme.neutralTextColor
                            }
                            return Kirigami.Theme.positiveTextColor
                        }
                        text: {
                            if (cardRoot.isActiveApp) {
                                return cardRoot.zh ? "正在处理…" : "Working..."
                            }
                            if (cardRoot.hasUpdate) {
                                return cardRoot.latestVer.length > 0
                                    ? (cardRoot.zh ? "有新版本 " : "Update ") + cardRoot.latestVer
                                    : (cardRoot.zh ? "有新版本" : "Update")
                            }
                            if (cardRoot.installedVer.length > 0) {
                                return (cardRoot.zh ? "已安装 · " : "Installed · ") + cardRoot.installedVer
                            }
                            return cardRoot.zh ? "已安装" : "Installed"
                        }
                    }
                }

                Controls.Label {
                    text: cardRoot.descText
                    wrapMode: Text.WordWrap
                    opacity: 0.85
                    Layout.fillWidth: true
                }
            }
        }

        // Action buttons
        Flow {
            Layout.fillWidth: true
            Layout.topMargin: 2
            spacing: Kirigami.Units.smallSpacing

            Controls.Button {
                visible: !cardRoot.isInstalled
                highlighted: true
                enabled: !cardRoot.busy
                icon.name: "download"
                text: cardRoot.zh ? "安装" : "Install"
                onClicked: cardRoot.installClicked(cardRoot.appId)
            }

            Controls.Button {
                visible: cardRoot.isInstalled && cardRoot.hasUpdate
                highlighted: true
                enabled: !cardRoot.busy
                icon.name: "system-software-update"
                text: cardRoot.zh ? "更新" : "Update"
                onClicked: cardRoot.upgradeClicked(cardRoot.appId)
            }

            Controls.Button {
                visible: cardRoot.isInstalled
                highlighted: !cardRoot.hasUpdate
                enabled: !cardRoot.busy
                icon.name: "system-run"
                text: cardRoot.zh ? "打开" : "Open"
                onClicked: cardRoot.launchClicked(cardRoot.appId)
            }

            Controls.Button {
                visible: cardRoot.isInstalled && !cardRoot.hasUpdate
                enabled: !cardRoot.busy && !cardRoot.checkingUpdates
                icon.name: "view-refresh"
                text: cardRoot.zh ? "更新" : "Update"
                onClicked: cardRoot.upgradeClicked(cardRoot.appId)
            }

            Controls.Button {
                visible: cardRoot.isInstalled
                enabled: !cardRoot.busy
                icon.name: "edit-delete"
                text: cardRoot.zh ? "卸载" : "Remove"
                onClicked: cardRoot.uninstallClicked(cardRoot.appId, cardRoot.displayName)
            }
        }
    }
}
