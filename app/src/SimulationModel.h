#pragma once
#include <QObject>
#include <QVariantList>
#include <QString>

// Handles signal simulation: apply filter to loaded signal data
class SimulationModel : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList inputSignal  READ inputSignal  NOTIFY dataChanged)
    Q_PROPERTY(QVariantList outputSignal READ outputSignal NOTIFY dataChanged)
    Q_PROPERTY(bool         hasData      READ hasData      NOTIFY dataChanged)
    Q_PROPERTY(QString      signalLabel  READ signalLabel  NOTIFY dataChanged)
    Q_PROPERTY(QStringList  csvColumns   READ csvColumns   NOTIFY csvColumnsChanged)
    Q_PROPERTY(int          selectedCsvColumn READ selectedCsvColumn NOTIFY selectedCsvColumnChanged)
    Q_PROPERTY(bool         isCsvLoaded  READ isCsvLoaded  NOTIFY csvLoadedChanged)
    Q_PROPERTY(QString      currentCsvFileName READ currentCsvFileName NOTIFY csvLoadedChanged)
    Q_PROPERTY(QString      currentCsvPath READ currentCsvPath NOTIFY csvLoadedChanged)
    Q_PROPERTY(int          rawSampleCount READ rawSampleCount NOTIFY dataChanged)
    Q_PROPERTY(bool         isWavLoaded  READ isWavLoaded  NOTIFY wavLoadedChanged)
    Q_PROPERTY(int          csvRowCount  READ csvRowCount  NOTIFY csvLoadedChanged)
    Q_PROPERTY(int          csvColumnCount READ csvColumnCount NOTIFY csvLoadedChanged)
    Q_PROPERTY(QString      csvDelimiter READ csvDelimiter NOTIFY csvLoadedChanged)
    Q_PROPERTY(bool         hasTimeColumn READ hasTimeColumn NOTIFY csvLoadedChanged)
    Q_PROPERTY(int          timeColumnIndex READ timeColumnIndex NOTIFY csvLoadedChanged)
    Q_PROPERTY(QString      timeColumnName READ timeColumnName NOTIFY csvLoadedChanged)
    Q_PROPERTY(double       detectedSampleRate READ detectedSampleRate NOTIFY csvLoadedChanged)
    Q_PROPERTY(bool         hasDetectedSampleRate READ hasDetectedSampleRate NOTIFY csvLoadedChanged)
    Q_PROPERTY(double       timeDurationSec READ timeDurationSec NOTIFY csvLoadedChanged)
    Q_PROPERTY(QVariantList csvPreviewRows READ csvPreviewRows NOTIFY csvLoadedChanged)
    Q_PROPERTY(QVariantMap  selectedColumnStats READ selectedColumnStats NOTIFY selectedCsvColumnChanged)
    Q_PROPERTY(QString      lastError READ lastError NOTIFY errorOccurred)

public:
    explicit SimulationModel(QObject* parent = nullptr);

    QVariantList inputSignal()  const { return m_input; }
    QVariantList outputSignal() const { return m_output; }
    bool         hasData()      const { return !m_input.isEmpty(); }
    QString      signalLabel()  const { return m_label; }
    QStringList  csvColumns()   const { return m_csvColumns; }
    int          selectedCsvColumn() const { return m_selectedCsvColumn; }
    bool         isCsvLoaded()  const { return !m_currentCsvPath.isEmpty(); }
    QString      currentCsvFileName() const;
    QString      currentCsvPath() const { return m_currentCsvPath; }
    int          rawSampleCount() const { return static_cast<int>(m_rawInput.size()); }
    bool         isWavLoaded()  const { return m_isWavLoaded; }
    int          csvRowCount()  const;
    int          csvColumnCount() const;
    QString      csvDelimiter() const;
    bool         hasTimeColumn() const;
    int          timeColumnIndex() const;
    QString      timeColumnName() const;
    double       detectedSampleRate() const;
    bool         hasDetectedSampleRate() const;
    double       timeDurationSec() const;
    QVariantList csvPreviewRows() const;
    QVariantMap  selectedColumnStats() const;
    QString      lastError() const { return m_lastError; }

    Q_INVOKABLE void loadWav(const QString& path);
    Q_INVOKABLE bool loadCsv(const QString& path, int column = -1);
    Q_INVOKABLE bool loadCsvWithOptions(const QString& path, int column = -1, const QString& delimiterOverride = QString(), int headerMode = 0);
    Q_INVOKABLE void selectCsvColumn(int column);
    Q_INVOKABLE void unloadCsv();
    Q_INVOKABLE void reloadCurrentCsv();
    Q_INVOKABLE void syncFilterSampleRate(QObject* enginePtr);
    Q_INVOKABLE QVariantMap getColumnStats(int column) const;
    Q_INVOKABLE QString browseOpenFile(const QString &title = QString(), const QString &filterType = QString());
    Q_INVOKABLE void generateSine(double freq, double sampleRate, double durationSec);
    Q_INVOKABLE void generateChirp(double f0, double f1, double sampleRate, double durationSec);
    Q_INVOKABLE void generateMultiTone(double fPass, double fStop, double sampleRate, double durationSec);
    Q_INVOKABLE void generateSquare(double freq, double sampleRate, double durationSec);
    Q_INVOKABLE void generateNoise(double durationSec, double sampleRate);
    Q_INVOKABLE void applyFilter(QObject* enginePtr);
    Q_INVOKABLE void clear();

signals:
    void dataChanged();
    void csvColumnsChanged();
    void selectedCsvColumnChanged();
    void csvLoadedChanged();
    void wavLoadedChanged();
    void errorOccurred(const QString& message);

private:
    void publish(const std::vector<double>& input);

    QVariantList m_input;
    QVariantList m_output;
    QString      m_label;
    QStringList  m_csvColumns;
    QString      m_currentCsvPath;
    int          m_selectedCsvColumn = 0;
    bool         m_isWavLoaded = false;
    std::vector<double> m_rawInput;
    std::vector<std::vector<double>> m_cachedCsvColumns;
    std::vector<std::vector<std::string>> m_cachedPreviewRows;
    char         m_cachedDelimiter = ',';
    int          m_cachedTimeCol = -1;
    double       m_cachedSampleRate = 0.0;
    double       m_cachedDuration = 0.0;
    int          m_cachedRowCount = 0;
    QString      m_lastError;
    QString      m_lastDelimiterOverride;
    int          m_lastHeaderMode = 0;
};
