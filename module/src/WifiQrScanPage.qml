// SPDX-License-Identifier: BSD-3-Clause
import QtQuick 2.6
import QtMultimedia 5.6
import Sailfish.Silica 1.0
import Sailfish.Pickers 1.0
import bigbob.fun.wlanqr 1.0

Page {
    id: page

    // Emitted with QrScanner.parseWifi() once a Wi-Fi QR code has been read.
    signal wifiFound(var info)
    // Emitted when the image picker was closed without choosing an image (image-only mode).
    signal cancelled()
    property bool startWithImage
    // Image only: the camera is never opened (entry "Add a network from an image").
    property bool imageOnly
    property bool _done
    property bool _startHandled
    property string _message
    property bool _torchOn
    property var _pending   // result read while another page (image picker) was on top

    allowedOrientations: Orientation.Portrait

    readonly property bool _cameraWanted: !imageOnly && status === PageStatus.Active && Qt.application.active && !_done

    function _handle(text) {
        var info = scanner.parseWifi(text)
        if (info.valid) {
            _done = true
            if (_torchOn)
                _setTorch(false)
            if (status === PageStatus.Active && !pageStack.busy)
                page.wifiFound(info)
            else
                _pending = info
        } else {
            _message = WifiQr.tr("Ce code QR ne décrit pas un réseau Wi-Fi :\n",
                                 "This QR code is not a Wi-Fi network:\n")
                    + (text.length > 120 ? text.substring(0, 120) + "…" : text)
        }
    }

    // gst-droid: the cached flash mode can differ from the real LED after a change, so a
    // second set of the same value is ignored (WQT4 20/12/2026). Always force a real change.
    function _setTorch(on) {
        _torchOn = on
        camera.flash.mode = on ? Camera.FlashOff : Camera.FlashTorch
        camera.flash.mode = on ? Camera.FlashTorch : Camera.FlashOff
    }

    function _pickImage() {
        var picker = pageStack.push("Sailfish.Pickers.ImagePickerPage", {
            title: WifiQr.tr("Image contenant le code QR", "Image with the QR code")
        })
        picker.selectedContentPropertiesChanged.connect(function() {
            _message = ""
            scanner.scanFile(picker.selectedContentProperties.filePath)
        })
    }

    onStatusChanged: {
        if (status === PageStatus.Active && _pending) {
            var info = _pending
            _pending = undefined
            page.wifiFound(info)
            return
        }
        if (status === PageStatus.Active && (startWithImage || imageOnly) && !_startHandled) {
            _startHandled = true
            _pickImage()
        } else if (status === PageStatus.Active && imageOnly && !_done && !scanner.busy && _message === "") {
            // Picker closed without an image: nothing to show here, go back.
            page.cancelled()
        }
    }

    Connections {
        target: pageStack
        onBusyChanged: if (!pageStack.busy && page.status === PageStatus.Active && page._pending) {
            var info = page._pending
            page._pending = undefined
            page.wifiFound(info)
        }
    }

    QrScanner {
        id: scanner
        target: viewfinder
        onFound: page._handle(text)
        onNotFound: if (!scanTimer.running) {
            // Only reported for images: the camera retries silently.
            page._message = WifiQr.tr("Aucun code QR trouvé dans cette image.",
                                      "No QR code found in this image.")
        }
        onFileError: page._message = WifiQr.tr("Image illisible.", "Cannot read this image.")
    }

    Camera {
        id: camera
        captureMode: Camera.CaptureVideo
        cameraState: page._cameraWanted ? Camera.ActiveState : Camera.UnloadedState
        onCameraStateChanged: if (cameraState !== Camera.ActiveState) page._torchOn = false
        focus.focusMode: Camera.FocusContinuous
        flash.mode: Camera.FlashOff
    }

    Timer {
        id: scanTimer
        interval: 300
        repeat: true
        running: page._cameraWanted && camera.cameraStatus === Camera.ActiveStatus
        onTriggered: scanner.scanTarget()
    }

    SilicaFlickable {
        anchors.fill: parent
        contentHeight: column.height

        PullDownMenu {
            MenuItem {
                text: page.imageOnly ? WifiQr.tr("Choisir une autre image", "Choose another image")
                                     : WifiQr.tr("Lire le code QR d'une image", "Read the QR code from an image")
                onClicked: page._pickImage()
            }
        }

        Column {
            id: column
            width: parent.width
            spacing: Theme.paddingLarge

            PageHeader {
                title: WifiQr.tr("Code QR Wi-Fi", "Wi-Fi QR code")
            }

            Item {
                id: frame
                visible: !page.imageOnly
                width: parent.width - 2 * Theme.horizontalPageMargin
                height: width
                anchors.horizontalCenter: parent.horizontalCenter
                clip: true

                Rectangle {
                    anchors.fill: parent
                    color: "black"
                }

                VideoOutput {
                    id: viewfinder
                    anchors.fill: parent
                    source: camera
                    fillMode: VideoOutput.PreserveAspectCrop
                    orientation: camera.orientation
                    // Jolla Phone 2026: in video mode the droid viewfinder comes 90° clockwise
                    // (seen 20/12/2026, WQT3); the frame is square so the scanned area is unchanged.
                    rotation: camera.captureMode === Camera.CaptureVideo ? -90 : 0
                    visible: page._cameraWanted
                }

                Rectangle {
                    anchors.centerIn: parent
                    width: parent.width * 0.7
                    height: width
                    color: "transparent"
                    border.color: Theme.highlightColor
                    border.width: Math.max(2, Theme.paddingSmall / 2)
                    radius: Theme.paddingSmall
                    opacity: 0.8
                }

                IconButton {
                    anchors { right: parent.right; bottom: parent.bottom; margins: Theme.paddingMedium }
                    icon.source: page._torchOn
                                 ? "image://theme/icon-camera-flash-on"
                                 : "image://theme/icon-camera-flash-off"
                    visible: page._cameraWanted
                    onClicked: page._setTorch(!page._torchOn)
                }
            }

            Label {
                x: Theme.horizontalPageMargin
                width: parent.width - 2 * x
                wrapMode: Text.Wrap
                horizontalAlignment: Text.AlignHCenter
                color: page._message !== "" ? Theme.highlightColor : Theme.secondaryHighlightColor
                text: page._message !== ""
                      ? page._message + (page.imageOnly ? WifiQr.tr("\nTirez vers le bas pour choisir une autre image.", "\nPull down to choose another image.") : "")
                      : page.imageOnly
                        ? WifiQr.tr("Lecture de l'image…", "Reading the image…")
                        : WifiQr.tr("Visez le code QR du réseau Wi-Fi (box, autre téléphone, affiche).\nTirez vers le bas pour lire une image ou une capture d'écran.",
                                  "Point the camera at the Wi-Fi QR code (router, another phone, poster).\nPull down to read an image or a screenshot.")
            }
        }
    }
}
