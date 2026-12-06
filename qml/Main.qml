import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs

import BurstRF
import BurstRF.Theme
import "components"


/*
  TODO: Make it so the spectrogram can handle zoom & pan, and make sure this doesn't effect the
  annotations adversely.
  TODO: break components into their own QML files:
    - Button & FileDialog (& error handling).
    - Spectrogram
*/
ApplicationWindow {
    id: root
    width: 1920
    height: 1080
    visible: true
    title: "BurstRF"

    color: Theme.bgWindow

    // Dataset Selection Button - used to pick a .sigmf-meta file from a File Dialog.
    Button {
        id: pickFile
        text: "Select SigMF Metadata File"
        onClicked: fileDialog.open()

        contentItem: Text {
            text: pickFile.text
            color: Theme.textPrimary
            font: pickFile.font
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }

        background: Rectangle {
            radius: 4
            color: pickFile.down ? Theme.btnPressed : pickFile.hovered ? Theme.btnHover : Theme.btnBg
            border.color: pickFile.activeFocus ? Theme.accent : "transparent"
            border.width: 1
        }
    }

    // Displays the name of the currently loaded SigMF Recording.
    Text {
        id: fileDescriptorText
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.margins: 12

        text: "No File Selected"
        font.family: "Atkinson Hyperlegible"
        font.pointSize: 14
        font.weight: Font.Medium
        color: Theme.textMuted
        elide: Text.ElideMiddle // shortens long names in the middle rather than cutting them off
    }

    // Creates a file dialog to pick a file from the user's device.
    FileDialog {
        id: fileDialog
        title: "Select SigMF Metadata File"
        fileMode: FileDialog.OpenFile
        nameFilters: ["SigMF Meta files (*.sigmf-meta)", "All files (*)"]
        onAccepted: {
            console.log("Here!")
            if (specViewer.loadFile(selectedFile)) {
                console.log("Successfully loaded: " + selectedFile)
                // set/trigger UI component updates based on loaded recording
                fileDescriptorText.text = specViewer.currentFileDescriptor
                flick.contentY = 0
                flick.returnToBounds()
                specViewer.handleGenerateView(flick.contentY, flick.height)
            } else {
                console.log("Failed to load file!")
            }
        }
    }

    readonly property int spectroBorderWidth: 5

    Rectangle {
        id: spectroFrame
        width: flick.width + 2 * root.spectroBorderWidth
        height: flick.height + 2 * root.spectroBorderWidth
        anchors.centerIn: flick

        color: Theme.bgSpectro
        border.color: Theme.spectroBorder
        border.width: root.spectroBorderWidth
    }


    // SpectrogramViewer
    Flickable {
        id: flick

        // Anchor to the center of its parent, fill vertical view.
        anchors.top: parent.top
        anchors.topMargin: 40 + root.spectroBorderWidth
        anchors.bottom: fileDescriptorText.top
        anchors.bottomMargin: 12 + root.spectroBorderWidth
        anchors.horizontalCenter: parent.horizontalCenter
        //anchors.horizontalCenterOffset: (timeAxis.width + 8) / 2

        // Set width & content based the column's values, which are set based on the spectrogram data.
        width: Math.min(column.width, parent.width)
        contentWidth: column.width
        contentHeight: column.height
        clip: true

        // TODO: Function to map current flickable view to chunk indices that should be loaded,
        // and handle generating chunks and firing the necessary signals.
        onContentYChanged: specViewer.handleGenerateView(flick.contentY, flick.height)
        Component.onCompleted: specViewer.handleGenerateView(flick.contentY, flick.height)

        Column {
            id: column
            width: specViewer.chunkWidth
            height: specViewer.rowCount

            Repeater {
                model: specViewer.chunkCount

                SpectrogramItem {
                    id: chunk
                    required property int index
                    width: specViewer.chunkWidth
                    height: specViewer.chunkHeight

                    // TODO: SpectrogramItem waits for signal from specViewer saying that its
                    // image should be cleared or loaded (for now, just doing loading logic).
                    Connections {
                        target: specViewer
                        function onChunkReady(chunkIndex, img) {
                            if (chunkIndex === chunk.index)
                                chunk.setImage(img)
                        }
                    }
                }
            }
        }
    }
}
