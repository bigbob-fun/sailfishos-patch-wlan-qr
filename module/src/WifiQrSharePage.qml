// SPDX-License-Identifier: BSD-3-Clause
import QtQuick 2.6
import Sailfish.Silica 1.0
import bigbob.fun.wlanqr 1.0

Page {
    id: page

    property QtObject network
    property bool _showPassword
    readonly property string _payload: network ? (WifiQr.payload(network) || "") : ""

    allowedOrientations: Orientation.Portrait

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height + Theme.paddingLarge

        Column {
            id: column
            width: parent.width
            spacing: Theme.paddingLarge

            PageHeader {
                title: WifiQr.tr("Partager le Wi-Fi", "Share Wi-Fi")
                description: network ? network.name : ""
            }

            Rectangle {
                // White frame: quiet zone, readable even with a dark ambience.
                width: Math.min(page.width, page.height) - 2 * Theme.horizontalPageMargin
                height: width + ssidText.height + Theme.paddingMedium
                anchors.horizontalCenter: parent.horizontalCenter
                color: "white"
                radius: Theme.paddingSmall
                visible: qr.valid

                QrCodeItem {
                    id: qr
                    x: Theme.paddingMedium
                    y: Theme.paddingMedium
                    width: parent.width - 2 * Theme.paddingMedium
                    height: width
                    text: page._payload
                }

                // Network name in clear under the code, readable without scanning.
                Text {
                    id: ssidText
                    anchors { top: qr.bottom; horizontalCenter: parent.horizontalCenter }
                    width: qr.width
                    horizontalAlignment: Text.AlignHCenter
                    elide: Text.ElideRight
                    color: "#333333"
                    font { pixelSize: Theme.fontSizeLarge; family: Theme.fontFamily }
                    text: network ? network.name : ""
                }
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                wrapMode: Text.Wrap
                horizontalAlignment: Text.AlignHCenter
                color: Theme.highlightColor
                text: qr.valid
                      ? WifiQr.tr("Scannez ce code avec l'appareil photo de l'autre téléphone pour rejoindre le réseau.",
                                  "Scan this code with the other phone's camera to join the network.")
                      : WifiQr.tr("Ce réseau ne peut pas être partagé (mot de passe non enregistré ou réseau d'entreprise 802.1X).",
                                  "This network cannot be shared (no saved password, or enterprise 802.1X network).")
            }

            DetailItem {
                label: WifiQr.tr("Nom du réseau", "Network name")
                value: network ? network.name : ""
            }

            BackgroundItem {
                visible: qr.valid && network && network.passphrase !== ""
                height: passwordItem.height
                onClicked: page._showPassword = !page._showPassword

                DetailItem {
                    id: passwordItem
                    label: WifiQr.tr("Mot de passe", "Password")
                    value: page._showPassword ? network.passphrase
                                              : WifiQr.tr("Toucher pour afficher", "Tap to show")
                }
            }
        }

        VerticalScrollDecorator {}
    }
}
