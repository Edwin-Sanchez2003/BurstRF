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
            if (specViewer.loadFile(selectedFile)) {
                console.log("Successfully loaded: " + selectedFile)
                // set/trigger UI component updates based on loaded recording
                fileDescriptorText.text = specViewer.currentFileDescriptor
                flick.contentY = 0
                flick.returnToBounds()
                specViewer.resetCurrentView()
                specViewer.handleGenerateView(flick.contentY, flick.height)
                freqAxis.sampleRateSps = specViewer.sampleRateSps
                freqAxis.centerHz = specViewer.centerFrequencyHz
                timeAxis.scrollOffsetPx = flick.contentY
                timeAxis.viewportPx = flick.height
                timeAxis.msPerRow = specViewer.msPerRow
            } else {
                console.log("Failed to load file!")
            }
        }
    }

    Rectangle {
        id: spectroFrame
        width: flick.width + 2 * Theme.spectroBorderWidth
        height: flick.height + 2 * Theme.spectroBorderWidth
        anchors.centerIn: flick

        color: Theme.bgSpectro
        border.color: Theme.spectroBorder
        border.width: Theme.spectroBorderWidth
    }

    FrequencyAxis {
        id: freqAxis
        sampleRateSps: specViewer.sampleRateSps
        centerHz: specViewer.centerFrequencyHz

        width: flick.width

        // Anchor to center top of screen, above flickable.
        anchors.top: parent.top
        anchors.topMargin: 10
        anchors.bottom: flick.top
        anchors.horizontalCenter: parent.horizontalCenter
    }

    TimeAxis {
        id: timeAxis
        scrollOffsetPx: flick.contentY
        viewportPx: flick.height
        msPerRow: specViewer.msPerRow

        height: flick.height

        anchors.top: flick.top
        anchors.bottom: flick.bottom
        anchors.right: flick.left
        anchors.rightMargin: + Theme.spectroBorderWidth
    }

    // SpectrogramViewer
    Flickable {
        id: flick

        // Anchor to the center of its parent, fill vertical view.
        anchors.top: parent.top
        anchors.topMargin: 40 + Theme.spectroBorderWidth
        anchors.bottom: fileDescriptorText.top
        anchors.bottomMargin: 12 + Theme.spectroBorderWidth
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.horizontalCenterOffset: (timeAxis.width + 8) / 2

        // Set width & content based the column's values, which are set based on the spectrogram data.
        width: Math.min(column.width, parent.width)
        contentWidth: column.width
        contentHeight: column.height
        clip: true

        // TODO: Function to map current flickable view to chunk indices that should be loaded,
        // and handle generating chunks and firing the necessary signals.
        onContentYChanged: { specViewer.handleGenerateView(flick.contentY, flick.height); timeAxis.scrollOffsetPx = flick.contentY; }
        Component.onCompleted: specViewer.handleGenerateView(flick.contentY, flick.height)

        Column {
            id: column
            width: specViewer.chunkWidth
            // no explicit height - sum of delegates generated by Repeater.

            Repeater {
                id: repeater
                model: specViewer.chunkCount

                delegate: SpectrogramItem {
                    id: chunk
                    width: specViewer.chunkWidth
                    height: { specViewer.rowCount; return specViewer.chunkRows(index) }
                }
            }
        }
    }

    // Vertical scrollbar, placed outside the spectrogram frame.
    ScrollBar {
        id: vbar
        orientation: Qt.Vertical
        policy: ScrollBar.AlwaysOn
        active: true

        // Bind to the flickable's vertical scroll state.
        size: flick.visibleArea.heightRatio
        position: flick.visibleArea.yPosition
        onPositionChanged: if (pressed) flick.contentY = position * flick.contentHeight

        anchors.top: flick.top
        anchors.bottom: flick.bottom
        anchors.left: spectroFrame.right
        anchors.leftMargin: 4
    }

    Connections {
        target: specViewer
        function onChunkReady(chunkIndex, img) {
            console.log("onChunkReady: " + chunkIndex)
            const item = repeater.itemAt(chunkIndex)
            if (item) item.setImage(img)
        }
    }

    Connections {
        target: specViewer
        function onClearChunk(chunkIndex) {
            console.log("onClearChunk: " + chunkIndex)
            const item = repeater.itemAt(chunkIndex)
            if (item) item.clearImage()
        }
    }
}
