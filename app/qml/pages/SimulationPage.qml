import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import "../components"

// SimulationPage.qml — Interactive signal generator, CSV data analyzer & live filter simulation
Item {
    id: root
    Layout.fillWidth: true
    Layout.fillHeight: true
    implicitWidth: 800
    implicitHeight: 600
    clip: true

    readonly property int pageMargin: width < 700 ? 10 : 16
    property alias signalPlot: sigPlot
    property int currentSignalIndex: 0

    function showNotification(msg, isError) {
        const w = Window.window
        if (w && typeof w.showNotification === "function") {
            w.showNotification(msg, !!isError)
        }
    }

    function generateSyntheticSignal(index) {
        currentSignalIndex = index
        signalCombo.currentIndex = index
        switch (index) {
        case 0: { // Dual-Tone Wave
            const f1 = Math.max(200, Math.round(filterEngine.cutoffFreq * 0.4))
            const f2 = Math.min(filterEngine.sampleRate * 0.45, Math.round(filterEngine.cutoffFreq * 2.2))
            simulation.generateMultiTone(f1, f2, filterEngine.sampleRate, 0.04)
            break
        }
        case 1: { // Sine Wave
            const f = Math.max(100, Math.round(filterEngine.cutoffFreq * 0.75))
            simulation.generateSine(f, filterEngine.sampleRate, 0.04)
            break
        }
        case 2: { // Chirp Sweep
            simulation.generateChirp(100, Math.min(22000, filterEngine.sampleRate * 0.45), filterEngine.sampleRate, 0.05)
            break
        }
        case 3: { // Square Wave
            const f = Math.max(100, Math.round(filterEngine.cutoffFreq * 0.5))
            simulation.generateSquare(f, filterEngine.sampleRate, 0.04)
            break
        }
        case 4: { // White Noise
            simulation.generateNoise(0.04, filterEngine.sampleRate)
            break
        }
        }
        simulation.applyFilter(filterEngine)
        sigPlot.restartAnimation()
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: root.pageMargin
        spacing: 10

        // ── Header ────────────────────────────────────────────────────────────
        PageHeader {
            Layout.fillWidth: true
            title: "Signal Simulation Studio"
            badgeText: filterEngine.responseName + " " + filterEngine.typeName + " (" + filterEngine.orderLabel + ")"

            Rectangle {
                implicitHeight: 28
                implicitWidth: popScopeRow.implicitWidth + 16
                radius: 5
                color: popScopeMouse.containsMouse ? (theme.isDark ? "#32353A" : "#E2E5E9") : theme.surfaceHigh
                border.color: theme.borderColor
                border.width: 1

                Row {
                    id: popScopeRow
                    anchors.centerIn: parent
                    spacing: 6
                    Codicon {
                        icon: "link-external"
                        iconSize: 12
                        iconColor: theme.primaryText
                        anchors.verticalCenter: parent.verticalCenter
                    }
                    Text {
                        text: "Pop-out Scope"
                        font.family: "Stack Sans Headline"
                        font.pixelSize: 11
                        font.weight: Font.Medium
                        color: theme.primaryText
                        anchors.verticalCenter: parent.verticalCenter
                    }
                }

                MouseArea {
                    id: popScopeMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        const w = Window.window
                        if (w && typeof w.openStandalonePlot === "function") {
                            w.openStandalonePlot(3, {})
                        }
                    }
                }
            }
        }

        // ── Toolbar ───────────────────────────────────────────────────────────
        Flickable {
            Layout.fillWidth: true
            Layout.preferredHeight: 32
            contentWidth: toolRow.implicitWidth
            contentHeight: 32
            clip: true
            flickableDirection: Flickable.HorizontalFlick
            boundsBehavior: Flickable.StopAtBounds
            interactive: contentWidth > width

            Row {
                id: toolRow
                spacing: 8
                height: 32

                Text {
                    text: "Signal Source:"
                    font.family: "Stack Sans Headline"
                    font.pixelSize: 12
                    font.weight: Font.Medium
                    color: theme.secondaryText
                    height: 30
                    verticalAlignment: Text.AlignVCenter
                }

                StyledCombo {
                    id: signalCombo
                    implicitWidth: 190
                    implicitHeight: 30
                    model: [
                        "Dual-Tone Wave",
                        "Sine Wave",
                        "Chirp Sweep",
                        "Square Wave",
                        "White Noise"
                    ]
                    currentIndex: simulation.isCsvLoaded || simulation.isWavLoaded ? -1 : root.currentSignalIndex
                    displayText: simulation.isCsvLoaded ? ("CSV: " + simulation.currentCsvFileName) : (simulation.isWavLoaded ? ("WAV: " + simulation.signalLabel) : currentText)
                    onActivated: (index) => root.generateSyntheticSignal(index)
                }

                // Quick Column Switcher for multi-column CSV datasets
                StyledCombo {
                    id: csvColCombo
                    visible: simulation.isCsvLoaded && simulation.csvColumns.length > 1
                    implicitWidth: 130
                    implicitHeight: 30
                    model: simulation.csvColumns
                    currentIndex: simulation.selectedCsvColumn
                    onActivated: (index) => {
                        simulation.selectCsvColumn(index)
                        simulation.applyFilter(filterEngine)
                        sigPlot.restartAnimation()
                    }
                }

                StyledButton {
                    text: "Run Simulation"
                    primary: true
                    implicitWidth: 124
                    implicitHeight: 30
                    onClicked: {
                        if (simulation.isCsvLoaded || simulation.isWavLoaded) {
                            simulation.applyFilter(filterEngine)
                            sigPlot.restartAnimation()
                        } else {
                            root.generateSyntheticSignal(signalCombo.currentIndex >= 0 ? signalCombo.currentIndex : 0)
                        }
                    }
                }

                StyledButton {
                    text: "Re-apply Filter"
                    primary: false
                    implicitWidth: 110
                    implicitHeight: 30
                    enabled: simulation.hasData
                    onClicked: {
                        simulation.applyFilter(filterEngine)
                        sigPlot.restartAnimation()
                    }
                }

                Rectangle {
                    width: 1
                    height: 18
                    color: theme.borderColor
                    opacity: 0.6
                    y: 6
                }

                StyledButton {
                    text: "Load CSV..."
                    primary: false
                    implicitWidth: 96
                    implicitHeight: 30
                    onClicked: {
                        if (Qt.platform.os === "windows") {
                            const file = simulation.browseOpenFile("Open CSV Data File", "csv")
                            if (file && file.length > 0) {
                                if (simulation.loadCsv(file, -1)) {
                                    simulation.applyFilter(filterEngine)
                                    sigPlot.restartAnimation()
                                }
                            }
                        } else {
                            csvDialog.open()
                        }
                    }
                }

                StyledButton {
                    text: "Load WAV..."
                    primary: false
                    implicitWidth: 96
                    implicitHeight: 30
                    onClicked: {
                        if (Qt.platform.os === "windows") {
                            const file = simulation.browseOpenFile("Open WAV Audio File", "wav")
                            if (file && file.length > 0) {
                                simulation.loadWav(file)
                                simulation.applyFilter(filterEngine)
                                sigPlot.restartAnimation()
                            }
                        } else {
                            wavDialog.open()
                        }
                    }
                }

                // CSV Dataset Table & Inspector Button
                StyledButton {
                    visible: simulation.isCsvLoaded
                    text: "Inspect CSV..."
                    primary: false
                    implicitWidth: 104
                    implicitHeight: 30
                    onClicked: csvInspectorModal.open()
                }

                // One-click Sample Rate Sync (active when CSV has detected time base differing from filter)
                Rectangle {
                    visible: simulation.isCsvLoaded && simulation.hasDetectedSampleRate && Math.abs(filterEngine.sampleRate - simulation.detectedSampleRate) >= 1
                    height: 30
                    radius: 5
                    color: syncFsMouse.containsMouse ? (theme.isDark ? "#2A3644" : "#E1ECF7") : theme.surfaceHigh
                    border.color: theme.accent
                    border.width: 1
                    implicitWidth: syncFsRow.implicitWidth + 14

                    Row {
                        id: syncFsRow
                        anchors.centerIn: parent
                        spacing: 5
                        Codicon {
                            icon: "pulse"
                            iconSize: 12
                            iconColor: theme.accent
                            anchors.verticalCenter: parent.verticalCenter
                        }
                        Text {
                            text: "Sync fs: " + (simulation.detectedSampleRate >= 1000 ? (simulation.detectedSampleRate / 1000).toFixed(1) + " kHz" : Math.round(simulation.detectedSampleRate) + " Hz")
                            font.family: "Stack Sans Headline"
                            font.pixelSize: 11
                            font.weight: Font.SemiBold
                            color: theme.accent
                            anchors.verticalCenter: parent.verticalCenter
                        }
                    }

                    MouseArea {
                        id: syncFsMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            simulation.syncFilterSampleRate(filterEngine)
                            simulation.applyFilter(filterEngine)
                            sigPlot.restartAnimation()
                            root.showNotification("Filter sampling rate synchronized to CSV: " + Math.round(simulation.detectedSampleRate).toLocaleString() + " Hz", false)
                        }
                    }
                }

                StyledButton {
                    text: "Clear"
                    primary: false
                    implicitWidth: 64
                    implicitHeight: 30
                    enabled: simulation.hasData
                    onClicked: simulation.clear()
                }
            }
        }

        // ── Active Signal Status Bar ──────────────────────────────────────────
        Rectangle {
            Layout.fillWidth: true
            height: 32
            radius: 6
            color: theme.surfaceHigh
            border.color: theme.borderColor
            border.width: 1

            Row {
                anchors.left: parent.left
                anchors.leftMargin: 12
                anchors.right: popScopeButton.left
                anchors.rightMargin: 8
                anchors.verticalCenter: parent.verticalCenter
                spacing: 8

                Codicon {
                    icon: simulation.isCsvLoaded ? "database" : (simulation.isWavLoaded ? "file-media" : "pulse")
                    iconSize: 13
                    iconColor: theme.accent
                    anchors.verticalCenter: parent.verticalCenter
                }

                Text {
                    text: {
                        if (simulation.isCsvLoaded) {
                            return "CSV: " + simulation.currentCsvFileName + "  ·  "
                                + simulation.rawSampleCount.toLocaleString() + " samples"
                                + (simulation.csvColumns.length > 0 && simulation.selectedCsvColumn < simulation.csvColumns.length
                                    ? "  ·  Channel: [" + simulation.csvColumns[simulation.selectedCsvColumn] + "]" : "")
                                + (simulation.hasDetectedSampleRate
                                    ? "  ·  fs: " + (simulation.detectedSampleRate >= 1000 ? (simulation.detectedSampleRate / 1000).toFixed(1) + " kHz" : Math.round(simulation.detectedSampleRate) + " Hz") : "")
                                + "  ·  Delimiter: '" + simulation.csvDelimiter + "'"
                        }
                        if (simulation.isWavLoaded) {
                            return "Audio: " + simulation.signalLabel + "  ·  DSP filtered"
                        }
                        if (simulation.hasData) {
                            return "Input: " + simulation.signalLabel + "  ·  Filtered with current DSP design"
                        }
                        return "No signal active — select a preset or load a CSV/WAV file."
                    }
                    font.family: "Stack Sans Headline"
                    font.pixelSize: 12
                    color: theme.primaryText
                    anchors.verticalCenter: parent.verticalCenter
                    elide: Text.ElideRight
                    width: parent.width - 24
                }
            }

            Rectangle {
                id: popScopeButton
                anchors.right: parent.right
                anchors.rightMargin: 6
                anchors.verticalCenter: parent.verticalCenter
                width: 26
                height: 22
                radius: 4
                color: popStripMouse.containsMouse ? (theme.isDark ? "#32353A" : "#E2E5E9") : "transparent"
                border.color: theme.borderColor
                border.width: 1

                Codicon {
                    anchors.centerIn: parent
                    icon: "link-external"
                    iconSize: 11
                    iconColor: popStripMouse.containsMouse ? theme.primaryText : theme.secondaryText
                }

                ToolTip.visible: popStripMouse.containsMouse
                ToolTip.text: "Open Oscilloscope in Dedicated Window"
                ToolTip.delay: 300

                MouseArea {
                    id: popStripMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        const w = Window.window
                        if (w && typeof w.openStandalonePlot === "function") {
                            w.openStandalonePlot(3, {})
                        }
                    }
                }
            }
        }

        // ── Plot Canvas ───────────────────────────────────────────────────────
        FilterCard {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 200
            clip: true
            SignalPlot {
                id: sigPlot
                anchors.fill: parent
            }
        }
    }

    // Dedicated CSV Dataset Inspector & Column Setup Modal
    CsvInspectorModal {
        id: csvInspectorModal
        engineRef: filterEngine
        onColumnApplied: (colIndex) => {
            simulation.applyFilter(filterEngine)
            sigPlot.restartAnimation()
        }
    }

    // Drag and Drop Area for CSV and audio files
    DropArea {
        id: pageDropArea
        anchors.fill: parent
        onEntered: (drag) => drag.accept(Qt.LinkAction)
        onDropped: (drop) => {
            if (drop.hasUrls && drop.urls.length > 0) {
                const rawUrl = drop.urls[0].toString()
                const clean = rawUrl.toLowerCase()
                if (clean.endsWith(".csv") || clean.endsWith(".tsv") || clean.endsWith(".txt") || clean.endsWith(".dat")) {
                    if (simulation.loadCsv(rawUrl, -1)) {
                        simulation.applyFilter(filterEngine)
                        sigPlot.restartAnimation()
                        root.showNotification("Loaded CSV: " + simulation.currentCsvFileName + " (" + simulation.rawSampleCount.toLocaleString() + " samples)", false)
                    }
                } else if (clean.endsWith(".wav")) {
                    simulation.loadWav(rawUrl)
                    simulation.applyFilter(filterEngine)
                    sigPlot.restartAnimation()
                    root.showNotification("Loaded audio: " + simulation.signalLabel, false)
                }
            }
        }
    }

    // CSV Error Notification Listener
    Connections {
        target: simulation
        function onErrorOccurred(message) {
            root.showNotification("CSV Import: " + message, true)
        }
    }

    // Live auto-filter synchronization when filter parameters change
    Connections {
        target: filterEngine
        function onResultsChanged() {
            if (simulation.hasData) {
                simulation.applyFilter(filterEngine)
            }
        }
    }

    Component.onCompleted: {
        if (!simulation.hasData && !simulation.isCsvLoaded) {
            root.generateSyntheticSignal(0)
        } else if (simulation.hasData) {
            simulation.applyFilter(filterEngine)
        }
    }

    FileDialog {
        id: wavDialog
        title: "Open WAV File"
        nameFilters: ["WAV files (*.wav)", "All files (*)"]
        onAccepted: {
            simulation.loadWav(selectedFile.toString())
            simulation.applyFilter(filterEngine)
            sigPlot.restartAnimation()
        }
    }

    FileDialog {
        id: csvDialog
        title: "Open CSV File"
        nameFilters: ["CSV files (*.csv *.CSV)", "Data files (*.txt *.tsv *.dat)", "All files (*)"]
        onAccepted: {
            if (simulation.loadCsv(selectedFile.toString(), -1)) {
                simulation.applyFilter(filterEngine)
                sigPlot.restartAnimation()
                root.showNotification("Loaded CSV: " + simulation.currentCsvFileName + " (" + simulation.rawSampleCount.toLocaleString() + " samples)", false)
            }
        }
    }
}
