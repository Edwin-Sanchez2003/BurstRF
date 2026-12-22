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
                overlay.generateExampleBoxes(100)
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

    // Put second Flickable that maps to size & shape of the Spectrogram Flickable.
    // Each list item is an annotation - each annotation
    // Overlay that sits exactly on top of 'flick' and mirrors its scrolling.
    Flickable {
        id: overlay

        // Same geometry as 'flick'
        x: flick.x
        y: flick.y
        width: flick.width
        height: flick.height

        // Same content space as 'flick'
        contentWidth: flick.contentWidth
        contentHeight: flick.contentHeight

        // Follow the background scroll position
        contentX: flick.contentX
        contentY: flick.contentY

        // Pass all input through to 'flick' underneath:
        // a disabled item receives no mouse/touch events, so 'flick' gets every drag and wheel event.
        enabled: true       // allows boxes to be clickable/editable
        interactive: false  // allows mouse/touch events to pass through to spectrogram flickable underneath.
        clip: true

        // ---- Box data: MUST be sorted by y ascending ----
        // Each entry: { x, y, width, height }
        property var boxes: []
        // Large boxes: maxBoxHeight must be an upper bound on every box's height.
        // If a box is taller than that value, it can disappear at the top edge of the viewport!!!!
        property real maxBoxHeight: 0

        // First index whose y >= v (binary search)
        function lowerBound(v) {
            var lo = 0, hi = boxes.length;
            while (lo < hi) {
                var mid = (lo + hi) >> 1;
                if (boxes[mid].y < v) lo = mid + 1;
                else hi = mid;
            }
            return lo;
        }

        // Recompute which boxes are instantiated for the current viewport
        function refresh() {
            if (boxes.length === 0) {
                boxRepeater.model = [];
                return;
            }
            var top = contentY;
            var bottom = contentY + height;
            // A box starting above 'top' may still reach into the view,
            // so begin the search maxBoxHeight above the viewport.
            var start = lowerBound(top - maxBoxHeight);
            var end = lowerBound(bottom);
            boxRepeater.model = boxes.slice(start, end);
        }

        // Writes a label to the original box data, which survives Repeater rebuilds
        function setLabel(id, text) {
            boxes[id].label = text;
        }

        onContentYChanged: refresh()
        onHeightChanged: refresh()
        onBoxesChanged: refresh()

        // Only the boxes near the viewport exist as objects
        // Only the boxes near the viewport exist as objects
        Repeater {
            id: boxRepeater
            model: []

            delegate: Rectangle {
                id: boxRect
                required property var modelData

                x: modelData.x
                y: modelData.y
                width: modelData.width
                height: modelData.height

                color: Qt.rgba(1, 0, 0, 0.15)     // translucent red body
                border.color: "red"                // solid red border
                border.width: 2

                // ---- Label settings ----
                readonly property int labelHeight: 18
                readonly property int labelPadding: 4
                property int labelMaxWidth: 160     // label never grows past this
                // Current label shown on screen. A QML property, so bindings update.
                property string labelValue: modelData.label || "core:label"

                // Label sits directly above the box, flush with its top-left corner.
                // Stored on the shared data object so edits survive delegate recycling.
                Rectangle {
                    id: labelBox
                    x: 0
                    y: -height
                    height: boxRect.labelHeight
                    width: Math.min(boxRect.labelMaxWidth,
                                    boxRect.width,
                                    measure.implicitWidth + 2 * boxRect.labelPadding)
                    color: "red"
                    clip: true

                    // Measures the full text width so the label can size itself
                    Text {
                        id: measure
                        visible: false
                        text: boxRect.labelValue
                        font.pixelSize: 12
                    }

                    // Shown with an ellipsis while the label is not being edited
                    Text {
                        id: labelText
                        visible: !labelEdit.activeFocus
                        anchors.verticalCenter: parent.verticalCenter
                        x: boxRect.labelPadding
                        width: labelBox.width - 2 * boxRect.labelPadding
                        text: boxRect.labelValue
                        elide: Text.ElideRight
                        color: "white"
                        font.pixelSize: 12
                    }

                    // Always present so it can receive focus on click.
                    // Transparent until focused, so the elided Text shows through.
                    TextInput {
                        id: labelEdit
                        anchors.verticalCenter: parent.verticalCenter
                        x: boxRect.labelPadding
                        width: labelBox.width - 2 * boxRect.labelPadding
                        text: boxRect.labelValue    // initial value only; the user's typing takes over
                        color: "white"
                        selectionColor: "white"
                        selectedTextColor: "red"
                        font.pixelSize: 12
                        clip: true
                        opacity: activeFocus ? 1 : 0
                        selectByMouse: true

                        onTextEdited: {
                            boxRect.labelValue = text;             // updates the visible label now
                            overlay.setLabel(boxRect.modelData.id, text);  // persists it
                        }
                        onEditingFinished: focus = false
                    }
                }
            }
        } // end boxRepeater

        // ---- Example data ----
        function generateExampleBoxes(count) {
            var list = [];
            var y = 50;
            var maxH = 0;
            for (var i = 0; i < count; ++i) {
                var h = 40 + Math.random() * 120;
                var w = 80 + Math.random() * 200;
                var x = Math.random() * Math.max(0, flick.contentWidth - w);
                list.push({ id: i, x: x, y: y, width: w, height: h });
                maxH = Math.max(maxH, h);
                // Advance y so the list stays sorted; gaps keep boxes apart
                y += 20 + Math.random() * 150;
            }
            maxBoxHeight = maxH;
            boxes = list;   // triggers refresh() via onBoxesChanged
        }

        Component.onCompleted: generateExampleBoxes(10)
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
