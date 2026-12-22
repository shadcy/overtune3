import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../components"

// CsvInspectorModal.qml — Clean CSV Dataset Inspector, Data Table & Column Configuration
Popup {
    id: root

    property var engineRef: null
    signal columnApplied(int index)

    width: Math.min(parent ? parent.width - 32 : 820, 860)
    height: Math.min(parent ? parent.height - 32 : 600, 620)
    anchors.centerIn: parent
    modal: true
    focus: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    dim: true

    Overlay.modal: Rectangle {
        color: Qt.rgba(0, 0, 0, 0.6)
    }

    background: Rectangle {
        radius: 8
        color: theme.surface
        border.color: theme.borderColor
        border.width: 1
    }

    readonly property var currentStats: simulation.selectedColumnStats

    contentItem: ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 12

        // ── Header ───────────────────────────────────────────────────────────
        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            Rectangle {
                width: 32
                height: 32
                radius: 6
                color: theme.surfaceHigh
                border.color: theme.borderColor
                border.width: 1

                Codicon {
                    anchors.centerIn: parent
                    icon: "database"
                    iconSize: 16
                    iconColor: theme.accent
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 1

                Text {
                    text: "CSV Dataset Inspector"
                    font.family: "Stack Sans Headline"
                    font.pixelSize: 15
                    font.weight: Font.Bold
                    color: theme.primaryText
                }

                Text {
                    text: simulation.currentCsvFileName + " (" + simulation.rawSampleCount.toLocaleString() + " samples, " + simulation.csvColumns.length + " columns)"
                    font.family: "Stack Sans Headline"
                    font.pixelSize: 12
                    color: theme.secondaryText
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }
            }

            // Close button
            Rectangle {
                width: 28
                height: 28
                radius: 4
                color: closeBtnMouse.containsMouse ? (theme.isDark ? "#32353A" : "#E2E5E9") : "transparent"
                border.color: closeBtnMouse.containsMouse ? theme.borderColor : "transparent"
                border.width: 1

                Codicon {
                    anchors.centerIn: parent
                    icon: "chrome-close"
                    iconSize: 13
                    iconColor: closeBtnMouse.containsMouse ? theme.primaryText : theme.secondaryText
                }

                MouseArea {
                    id: closeBtnMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.close()
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: theme.borderColor
        }

        // ── Dataset Metadata Metrics Strip ───────────────────────────────────
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            // Rows Metric
            Rectangle {
                Layout.fillWidth: true
                height: 48
                radius: 6
                color: theme.surfaceHigh
                border.color: theme.borderColor
                border.width: 1

                Column {
                    anchors.centerIn: parent
                    spacing: 2
                    Text {
                        text: "Total Rows"
                        font.family: "Stack Sans Headline"
                        font.pixelSize: 10
                        color: theme.secondaryText
                        anchors.horizontalCenter: parent.horizontalCenter
                    }
                    Text {
                        text: simulation.rawSampleCount.toLocaleString()
                        font.family: "Stack Sans Headline"
                        font.pixelSize: 13
                        font.weight: Font.SemiBold
                        color: theme.primaryText
                        anchors.horizontalCenter: parent.horizontalCenter
                    }
                }
            }

            // Columns Metric
            Rectangle {
                Layout.fillWidth: true
                height: 48
                radius: 6
                color: theme.surfaceHigh
                border.color: theme.borderColor
                border.width: 1

                Column {
                    anchors.centerIn: parent
                    spacing: 2
                    Text {
                        text: "Columns"
                        font.family: "Stack Sans Headline"
                        font.pixelSize: 10
                        color: theme.secondaryText
                        anchors.horizontalCenter: parent.horizontalCenter
                    }
                    Text {
                        text: simulation.csvColumns.length.toString()
                        font.family: "Stack Sans Headline"
                        font.pixelSize: 13
                        font.weight: Font.SemiBold
                        color: theme.primaryText
                        anchors.horizontalCenter: parent.horizontalCenter
                    }
                }
            }

            // Delimiter Metric
            Rectangle {
                Layout.fillWidth: true
                height: 48
                radius: 6
                color: theme.surfaceHigh
                border.color: theme.borderColor
                border.width: 1

                Column {
                    anchors.centerIn: parent
                    spacing: 2
                    Text {
                        text: "Delimiter"
                        font.family: "Stack Sans Headline"
                        font.pixelSize: 10
                        color: theme.secondaryText
                        anchors.horizontalCenter: parent.horizontalCenter
                    }
                    Text {
                        text: {
                            const d = simulation.csvDelimiter
                            if (d === "\t") return "Tab (\\t)"
                            if (d === ";") return "Semicolon (;)"
                            if (d === " ") return "Space"
                            if (d === "|") return "Pipe (|)"
                            return "Comma (,)"
                        }
                        font.family: "Stack Sans Headline"
                        font.pixelSize: 13
                        font.weight: Font.SemiBold
                        color: theme.primaryText
                        anchors.horizontalCenter: parent.horizontalCenter
                    }
                }
            }

            // Inferred Sample Rate Metric
            Rectangle {
                Layout.fillWidth: true
                height: 48
                radius: 6
                color: theme.surfaceHigh
                border.color: theme.borderColor
                border.width: 1

                Column {
                    anchors.centerIn: parent
                    spacing: 2
                    Text {
                        text: "Sample Rate (fs)"
                        font.family: "Stack Sans Headline"
                        font.pixelSize: 10
                        color: theme.secondaryText
                        anchors.horizontalCenter: parent.horizontalCenter
                    }
                    Text {
                        text: simulation.hasDetectedSampleRate
                            ? (simulation.detectedSampleRate >= 1000 ? (simulation.detectedSampleRate / 1000).toFixed(1) + " kHz" : Math.round(simulation.detectedSampleRate) + " Hz")
                            : "Auto / Default"
                        font.family: "Stack Sans Headline"
                        font.pixelSize: 13
                        font.weight: Font.SemiBold
                        color: simulation.hasDetectedSampleRate ? theme.accent : theme.primaryText
                        anchors.horizontalCenter: parent.horizontalCenter
                    }
                }
            }

            // Time Column
            Rectangle {
                Layout.fillWidth: true
                height: 48
                radius: 6
                color: theme.surfaceHigh
                border.color: theme.borderColor
                border.width: 1

                Column {
                    anchors.centerIn: parent
                    spacing: 2
                    Text {
                        text: "Time Axis"
                        font.family: "Stack Sans Headline"
                        font.pixelSize: 10
                        color: theme.secondaryText
                        anchors.horizontalCenter: parent.horizontalCenter
                    }
                    Text {
                        text: simulation.hasTimeColumn ? simulation.timeColumnName : "Indexed (dt=1/fs)"
                        font.family: "Stack Sans Headline"
                        font.pixelSize: 13
                        font.weight: Font.SemiBold
                        color: theme.primaryText
                        anchors.horizontalCenter: parent.horizontalCenter
                    }
                }
            }
        }

        // ── Main Content: Left Column Stats & Right Data Table ───────────────
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 12

            // Left Panel: Column Selector and Statistics
            Rectangle {
                Layout.preferredWidth: 260
                Layout.fillHeight: true
                radius: 6
                color: theme.surfaceHigh
                border.color: theme.borderColor
                border.width: 1

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 10

                    Text {
                        text: "Signal Column"
                        font.family: "Stack Sans Headline"
                        font.pixelSize: 12
                        font.weight: Font.SemiBold
                        color: theme.primaryText
                    }

                    StyledCombo {
                        id: colSelectCombo
                        Layout.fillWidth: true
                        implicitHeight: 30
                        model: simulation.csvColumns
                        currentIndex: simulation.selectedCsvColumn
                        onActivated: (index) => {
                            simulation.selectCsvColumn(index)
                            root.columnApplied(index)
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        height: 1
                        color: theme.borderColor
                    }

                    Text {
                        text: "Column Statistics"
                        font.family: "Stack Sans Headline"
                        font.pixelSize: 12
                        font.weight: Font.SemiBold
                        color: theme.primaryText
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        columns: 2
                        rowSpacing: 6
                        columnSpacing: 10

                        Text { text: "Min:"; font.pixelSize: 11; color: theme.secondaryText }
                        Text { text: root.currentStats.minFormatted || "0"; font.pixelSize: 11; font.weight: Font.Medium; color: theme.primaryText }

                        Text { text: "Max:"; font.pixelSize: 11; color: theme.secondaryText }
                        Text { text: root.currentStats.maxFormatted || "0"; font.pixelSize: 11; font.weight: Font.Medium; color: theme.primaryText }

                        Text { text: "Peak-to-Peak (Vpp):"; font.pixelSize: 11; color: theme.secondaryText }
                        Text { text: root.currentStats.vppFormatted || "0"; font.pixelSize: 11; font.weight: Font.Medium; color: theme.primaryText }

                        Text { text: "Mean (DC):"; font.pixelSize: 11; color: theme.secondaryText }
                        Text { text: root.currentStats.meanFormatted || "0"; font.pixelSize: 11; font.weight: Font.Medium; color: theme.primaryText }

                        Text { text: "RMS:"; font.pixelSize: 11; color: theme.secondaryText }
                        Text { text: root.currentStats.rmsFormatted || "0"; font.pixelSize: 11; font.weight: Font.Medium; color: theme.primaryText }
                    }

                    Item { Layout.fillHeight: true }

                    StyledButton {
                        Layout.fillWidth: true
                        implicitHeight: 30
                        text: "Apply to Simulation"
                        primary: true
                        onClicked: {
                            simulation.selectCsvColumn(colSelectCombo.currentIndex)
                            root.columnApplied(colSelectCombo.currentIndex)
                            root.close()
                        }
                    }
                }
            }

            // Right Panel: Raw Data Table Preview
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: 6
                color: theme.surfaceHigh
                border.color: theme.borderColor
                border.width: 1
                clip: true

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 8

                    RowLayout {
                        Layout.fillWidth: true
                        Text {
                            text: "Data Table Preview (First 20 Rows)"
                            font.family: "Stack Sans Headline"
                            font.pixelSize: 12
                            font.weight: Font.SemiBold
                            color: theme.primaryText
                        }
                        Item { Layout.fillWidth: true }
                        Text {
                            text: "Active: " + (simulation.csvColumns[simulation.selectedCsvColumn] || "Col 1")
                            font.family: "Stack Sans Headline"
                            font.pixelSize: 11
                            color: theme.accent
                        }
                    }

                    // Table Scroll View
                    ScrollView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        ScrollBar.horizontal.policy: ScrollBar.AsNeeded
                        ScrollBar.vertical.policy: ScrollBar.AsNeeded

                        ListView {
                            id: previewList
                            model: simulation.csvPreviewRows
                            spacing: 2
                            headerPositioning: ListView.OverlayHeader

                            header: Rectangle {
                                z: 2
                                width: Math.max(previewList.width, tableHeaderRow.implicitWidth + 16)
                                height: 26
                                color: theme.surface
                                border.color: theme.borderColor
                                border.width: 1
                                radius: 4

                                Row {
                                    id: tableHeaderRow
                                    anchors.verticalCenter: parent.verticalCenter
                                    anchors.left: parent.left
                                    anchors.leftMargin: 8
                                    spacing: 8

                                    Text {
                                        width: 36
                                        text: "#"
                                        font.bold: true
                                        font.pixelSize: 11
                                        color: theme.secondaryText
                                    }

                                    Repeater {
                                        model: simulation.csvColumns
                                        Rectangle {
                                            width: 85
                                            height: 20
                                            radius: 3
                                            color: index === simulation.selectedCsvColumn ? Qt.rgba(0.2, 0.5, 0.9, 0.15) : "transparent"
                                            border.color: index === simulation.selectedCsvColumn ? theme.accent : "transparent"
                                            border.width: 1

                                            Text {
                                                anchors.centerIn: parent
                                                text: modelData
                                                font.pixelSize: 11
                                                font.weight: index === simulation.selectedCsvColumn ? Font.Bold : Font.SemiBold
                                                color: index === simulation.selectedCsvColumn ? theme.accent : theme.primaryText
                                                elide: Text.ElideRight
                                                width: parent.width - 4
                                                horizontalAlignment: Text.AlignHCenter
                                            }
                                        }
                                    }
                                }
                            }

                            delegate: Rectangle {
                                width: Math.max(previewList.width, tableHeaderRow.implicitWidth + 16)
                                height: 22
                                radius: 3
                                color: index % 2 === 0 ? (theme.isDark ? "#1F2227" : "#F7F8FA") : "transparent"

                                Row {
                                    anchors.verticalCenter: parent.verticalCenter
                                    anchors.left: parent.left
                                    anchors.leftMargin: 8
                                    spacing: 8

                                    Text {
                                        width: 36
                                        text: (index + 1).toString()
                                        font.pixelSize: 11
                                        color: theme.secondaryText
                                    }

                                    Repeater {
                                        model: modelData
                                        Text {
                                            width: 85
                                            text: modelData
                                            font.pixelSize: 11
                                            color: index === simulation.selectedCsvColumn ? theme.primaryText : theme.secondaryText
                                            font.weight: index === simulation.selectedCsvColumn ? Font.Medium : Font.Normal
                                            elide: Text.ElideRight
                                            horizontalAlignment: Text.AlignHCenter
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: theme.borderColor
        }

        // ── Bottom Action Bar: Parser Options & Sync fs ──────────────────────
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Text {
                text: "Delimiter:"
                font.family: "Stack Sans Headline"
                font.pixelSize: 11
                color: theme.secondaryText
            }

            StyledCombo {
                id: delimCombo
                implicitWidth: 110
                implicitHeight: 28
                model: ["Auto-detect", "Comma (,)", "Semicolon (;)", "Tab (\\t)", "Space ( )", "Pipe (|)"]
                currentIndex: 0
            }

            Text {
                text: "Headers:"
                font.family: "Stack Sans Headline"
                font.pixelSize: 11
                color: theme.secondaryText
            }

            StyledCombo {
                id: headerCombo
                implicitWidth: 120
                implicitHeight: 28
                model: ["Auto-detect", "First row is header", "No header"]
                currentIndex: 0
            }

            StyledButton {
                text: "Re-parse"
                primary: false
                implicitWidth: 80
                implicitHeight: 28
                onClicked: {
                    let d = ""
                    if (delimCombo.currentIndex === 1) d = ","
                    else if (delimCombo.currentIndex === 2) d = ";"
                    else if (delimCombo.currentIndex === 3) d = "\t"
                    else if (delimCombo.currentIndex === 4) d = " "
                    else if (delimCombo.currentIndex === 5) d = "|"

                    simulation.loadCsvWithOptions(simulation.currentCsvPath, -1, d, headerCombo.currentIndex)
                }
            }

            Item { Layout.fillWidth: true }

            // Sync Filter Rate Button
            StyledButton {
                visible: simulation.hasDetectedSampleRate && root.engineRef && Math.abs(root.engineRef.sampleRate - simulation.detectedSampleRate) >= 1
                text: "Sync Filter fs (" + (simulation.detectedSampleRate >= 1000 ? (simulation.detectedSampleRate / 1000).toFixed(1) + " kHz" : Math.round(simulation.detectedSampleRate) + " Hz") + ")"
                primary: false
                implicitWidth: 160
                implicitHeight: 28
                onClicked: {
                    if (root.engineRef) {
                        simulation.syncFilterSampleRate(root.engineRef)
                        simulation.applyFilter(root.engineRef)
                    }
                }
            }

            StyledButton {
                text: "Close"
                primary: false
                implicitWidth: 70
                implicitHeight: 28
                onClicked: root.close()
            }
        }
    }
}
