#include "SimulationModel.h"
#include "FilterEngine.h"
#include "dsp/WavReader.h"
#include "dsp/CsvReader.h"
#include "dsp/SignalProcessor.h"
#include <cmath>
#include <numbers>
#include <QVariantMap>
#include <QUrl>

SimulationModel::SimulationModel(QObject* parent) : QObject(parent) {
    // Initialize with a clean dual-tone test signal (1 kHz passband + 6 kHz stopband)
    generateMultiTone(1000.0, 6000.0, 48000.0, 0.04);
}

#include <QFileInfo>

static QString localPath(const QString& urlOrPath) {
    return urlOrPath.startsWith("file:", Qt::CaseInsensitive) ? QUrl(urlOrPath).toLocalFile() : urlOrPath;
}

QString SimulationModel::currentCsvFileName() const {
    if (m_currentCsvPath.isEmpty()) return QString();
    return QFileInfo(m_currentCsvPath).fileName();
}

int SimulationModel::csvRowCount() const {
    return m_cachedRowCount;
}

int SimulationModel::csvColumnCount() const {
    return static_cast<int>(m_csvColumns.size());
}

QString SimulationModel::csvDelimiter() const {
    switch (m_cachedDelimiter) {
        case ',':  return QStringLiteral("Comma (,)");
        case ';':  return QStringLiteral("Semicolon (;)");
        case '\t': return QStringLiteral("Tab (\\t)");
        case ' ':  return QStringLiteral("Whitespace (space)");
        case '|':  return QStringLiteral("Pipe (|)");
        default:   return QString(m_cachedDelimiter);
    }
}

bool SimulationModel::hasTimeColumn() const {
    return m_cachedTimeCol >= 0;
}

int SimulationModel::timeColumnIndex() const {
    return m_cachedTimeCol;
}

QString SimulationModel::timeColumnName() const {
    if (m_cachedTimeCol >= 0 && m_cachedTimeCol < static_cast<int>(m_csvColumns.size())) {
        return m_csvColumns[m_cachedTimeCol];
    }
    return QString();
}

double SimulationModel::detectedSampleRate() const {
    return m_cachedSampleRate;
}

bool SimulationModel::hasDetectedSampleRate() const {
    return m_cachedSampleRate > 0.0;
}

double SimulationModel::timeDurationSec() const {
    return m_cachedDuration;
}

QVariantList SimulationModel::csvPreviewRows() const {
    QVariantList rows;
    for (const auto& r : m_cachedPreviewRows) {
        QStringList rowTokens;
        for (const auto& t : r) {
            rowTokens.append(QString::fromStdString(t));
        }
        rows.append(QVariant::fromValue(rowTokens));
    }
    return rows;
}

QVariantMap SimulationModel::getColumnStats(int column) const {
    QVariantMap stats;
    if (column < 0 || column >= static_cast<int>(m_cachedCsvColumns.size()) || m_cachedCsvColumns[column].empty()) {
        stats["count"] = 0;
        stats["min"] = 0.0;
        stats["max"] = 0.0;
        stats["vpp"] = 0.0;
        stats["mean"] = 0.0;
        stats["rms"] = 0.0;
        stats["minFormatted"] = QStringLiteral("0");
        stats["maxFormatted"] = QStringLiteral("0");
        stats["vppFormatted"] = QStringLiteral("0");
        stats["meanFormatted"] = QStringLiteral("0");
        stats["rmsFormatted"] = QStringLiteral("0");
        return stats;
    }

    const auto& col = m_cachedCsvColumns[column];
    double minVal = col.front();
    double maxVal = col.front();
    double sum = 0.0;
    double sumSq = 0.0;
    for (double v : col) {
        if (v < minVal) minVal = v;
        if (v > maxVal) maxVal = v;
        sum += v;
        sumSq += v * v;
    }
    double n = static_cast<double>(col.size());
    double meanVal = sum / n;
    double rmsVal = std::sqrt(sumSq / n);
    double vppVal = maxVal - minVal;

    stats["count"] = static_cast<int>(col.size());
    stats["min"] = minVal;
    stats["max"] = maxVal;
    stats["vpp"] = vppVal;
    stats["mean"] = meanVal;
    stats["rms"] = rmsVal;
    stats["minFormatted"] = QString::asprintf("%.4g", minVal);
    stats["maxFormatted"] = QString::asprintf("%.4g", maxVal);
    stats["vppFormatted"] = QString::asprintf("%.4g", vppVal);
    stats["meanFormatted"] = QString::asprintf("%.4g", meanVal);
    stats["rmsFormatted"] = QString::asprintf("%.4g", rmsVal);
    return stats;
}

QVariantMap SimulationModel::selectedColumnStats() const {
    return getColumnStats(m_selectedCsvColumn);
}

void SimulationModel::syncFilterSampleRate(QObject* enginePtr) {
    if (m_cachedSampleRate <= 0.0) return;
    auto* eng = qobject_cast<FilterEngine*>(enginePtr);
    if (!eng) return;
    eng->setSampleRate(m_cachedSampleRate);
}

void SimulationModel::unloadCsv() {
    m_currentCsvPath.clear();
    m_csvColumns.clear();
    m_cachedCsvColumns.clear();
    m_cachedPreviewRows.clear();
    m_cachedDelimiter = ',';
    m_cachedTimeCol = -1;
    m_cachedSampleRate = 0.0;
    m_cachedDuration = 0.0;
    m_cachedRowCount = 0;
    m_selectedCsvColumn = 0;
    m_isWavLoaded = false;
    m_lastError.clear();
    emit csvLoadedChanged();
    emit wavLoadedChanged();
    emit csvColumnsChanged();
    emit selectedCsvColumnChanged();
    generateMultiTone(1000.0, 6000.0, 48000.0, 0.04);
}

void SimulationModel::loadWav(const QString& url) {
    const QString path = localPath(url);
    try {
        auto samples = dsp::WavReader::readMono(path.toStdString());
        m_label = QStringLiteral("WAV: ") + QFileInfo(path).fileName();
        m_csvColumns.clear();
        m_cachedCsvColumns.clear();
        m_cachedPreviewRows.clear();
        m_cachedDelimiter = ',';
        m_cachedTimeCol = -1;
        m_cachedSampleRate = 0.0;
        m_cachedDuration = 0.0;
        m_cachedRowCount = 0;
        m_currentCsvPath.clear();
        m_selectedCsvColumn = 0;
        m_isWavLoaded = true;
        m_lastError.clear();
        publish(samples);
        emit csvLoadedChanged();
        emit wavLoadedChanged();
        emit csvColumnsChanged();
        emit selectedCsvColumnChanged();
    } catch (const std::exception& e) {
        m_lastError = QString::fromStdString(e.what());
        emit errorOccurred(m_lastError);
    }
}

bool SimulationModel::loadCsvWithOptions(const QString& url, int column, const QString& delimiterOverride, int headerMode) {
    const QString path = localPath(url);
    if (path.isEmpty()) return false;
    try {
        char delim = '\0';
        if (!delimiterOverride.isEmpty()) {
            if (delimiterOverride == QStringLiteral(",")) delim = ',';
            else if (delimiterOverride == QStringLiteral(";")) delim = ';';
            else if (delimiterOverride == QStringLiteral("\\t") || delimiterOverride == QStringLiteral("\t")) delim = '\t';
            else if (delimiterOverride == QStringLiteral(" ") || delimiterOverride == QStringLiteral("space")) delim = ' ';
            else if (delimiterOverride == QStringLiteral("|")) delim = '|';
            else delim = delimiterOverride.at(0).toLatin1();
        }

        auto info = dsp::CsvReader::inspect(path.toStdString(), delim, headerMode);
        if (info.columns.empty()) {
            throw std::runtime_error("CSV contains no columns or data: " + path.toStdString());
        }

        int targetCol = (column >= 0) ? column : info.recommendedColumn;
        if (targetCol < 0 || targetCol >= static_cast<int>(info.columns.size()) || info.columns[targetCol].empty()) {
            targetCol = -1;
            for (size_t c = 0; c < info.columns.size(); ++c) {
                if (!info.columns[c].empty()) {
                    targetCol = static_cast<int>(c);
                    break;
                }
            }
            if (targetCol < 0) {
                throw std::runtime_error("CSV contains no numeric samples in any column.");
            }
        }

        // Cache all parsed columns and metadata
        m_currentCsvPath = path;
        m_lastDelimiterOverride = delimiterOverride;
        m_lastHeaderMode = headerMode;
        m_cachedCsvColumns = std::move(info.columns);
        m_cachedPreviewRows = std::move(info.previewRows);
        m_cachedDelimiter = info.delimiter;
        m_cachedTimeCol = info.timeColumn;
        m_cachedSampleRate = info.detectedSampleRate;
        m_cachedDuration = info.timeDurationSec;
        m_cachedRowCount = info.sampleCount;
        m_isWavLoaded = false;
        m_lastError.clear();

        m_csvColumns.clear();
        for (const auto& h : info.headers) {
            m_csvColumns.append(QString::fromStdString(h));
        }

        m_selectedCsvColumn = targetCol;
        const auto& samples = m_cachedCsvColumns[targetCol];

        const QString fileName = QFileInfo(path).fileName();
        if (m_csvColumns.size() > 1 && targetCol >= 0 && targetCol < m_csvColumns.size()) {
            m_label = QStringLiteral("CSV: ") + fileName + QStringLiteral(" [") + m_csvColumns[targetCol] + QStringLiteral("]");
        } else {
            m_label = QStringLiteral("CSV: ") + fileName;
        }

        publish(samples);
        emit csvLoadedChanged();
        emit wavLoadedChanged();
        emit csvColumnsChanged();
        emit selectedCsvColumnChanged();
        return true;
    } catch (const std::exception& e) {
        m_lastError = QString::fromStdString(e.what());
        emit errorOccurred(m_lastError);
        return false;
    }
}

bool SimulationModel::loadCsv(const QString& url, int column) {
    return loadCsvWithOptions(url, column, QString(), 0);
}

void SimulationModel::reloadCurrentCsv() {
    if (m_currentCsvPath.isEmpty()) return;
    loadCsvWithOptions(m_currentCsvPath, m_selectedCsvColumn, m_lastDelimiterOverride, m_lastHeaderMode);
}

void SimulationModel::selectCsvColumn(int column) {
    if (m_currentCsvPath.isEmpty() || m_cachedCsvColumns.empty()) return;
    if (column < 0 || column >= static_cast<int>(m_cachedCsvColumns.size())) return;
    if (m_cachedCsvColumns[column].empty()) {
        m_lastError = QStringLiteral("Selected column contains no numeric samples.");
        emit errorOccurred(m_lastError);
        return;
    }

    m_selectedCsvColumn = column;
    const auto& samples = m_cachedCsvColumns[column];
    const QString fileName = QFileInfo(m_currentCsvPath).fileName();
    if (m_csvColumns.size() > 1 && column < m_csvColumns.size()) {
        m_label = QStringLiteral("CSV: ") + fileName + QStringLiteral(" [") + m_csvColumns[column] + QStringLiteral("]");
    } else {
        m_label = QStringLiteral("CSV: ") + fileName;
    }

    publish(samples);
    emit selectedCsvColumnChanged();
}

#if defined(Q_OS_WIN)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shobjidl.h>
#include <QDir>
#endif

QString SimulationModel::browseOpenFile(const QString &title, const QString &filterType) {
#if defined(Q_OS_WIN)
    HRESULT hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    IFileOpenDialog *pDlg = nullptr;
    hr = CoCreateInstance(CLSID_FileOpenDialog, NULL, CLSCTX_ALL, IID_IFileOpenDialog, reinterpret_cast<void**>(&pDlg));
    if (SUCCEEDED(hr)) {
        DWORD dwOptions;
        if (SUCCEEDED(pDlg->GetOptions(&dwOptions))) {
            pDlg->SetOptions(dwOptions | FOS_FORCEFILESYSTEM | FOS_FILEMUSTEXIST);
        }
        QString caption = title.isEmpty() ? QStringLiteral("Select File") : title;
        pDlg->SetTitle(reinterpret_cast<LPCWSTR>(caption.utf16()));

        if (filterType.contains(QStringLiteral("wav"), Qt::CaseInsensitive)) {
            COMDLG_FILTERSPEC rgSpec[] = {
                { L"WAV Audio (*.wav)", L"*.wav;*.WAV" },
                { L"All Files (*.*)", L"*.*" }
            };
            pDlg->SetFileTypes(ARRAYSIZE(rgSpec), rgSpec);
            pDlg->SetFileTypeIndex(1);
            pDlg->SetDefaultExtension(L"wav");
        } else {
            COMDLG_FILTERSPEC rgSpec[] = {
                { L"CSV Files (*.csv)", L"*.csv;*.CSV" },
                { L"All Supported Data Files (*.csv;*.txt;*.tsv;*.dat)", L"*.csv;*.CSV;*.txt;*.TXT;*.tsv;*.dat" },
                { L"Text Data Files (*.txt;*.tsv;*.dat)", L"*.txt;*.TXT;*.tsv;*.dat" },
                { L"All Files (*.*)", L"*.*" }
            };
            pDlg->SetFileTypes(ARRAYSIZE(rgSpec), rgSpec);
            pDlg->SetFileTypeIndex(1);
            pDlg->SetDefaultExtension(L"csv");
        }

        if (SUCCEEDED(pDlg->Show(NULL))) {
            IShellItem *pItem = nullptr;
            if (SUCCEEDED(pDlg->GetResult(&pItem))) {
                PWSTR pszPath = nullptr;
                if (SUCCEEDED(pItem->GetDisplayName(SIGDN_FILESYSPATH, &pszPath))) {
                    QString selected = QString::fromWCharArray(pszPath);
                    CoTaskMemFree(pszPath);
                    pItem->Release();
                    pDlg->Release();
                    return QDir::toNativeSeparators(selected);
                }
                pItem->Release();
            }
        }
        pDlg->Release();
    }
#endif
    return QString();
}

void SimulationModel::generateSine(double freq, double sampleRate, double durationSec) {
    m_currentCsvPath.clear();
    m_isWavLoaded = false;
    emit csvLoadedChanged();
    emit wavLoadedChanged();
    const int n = static_cast<int>(sampleRate * durationSec);
    std::vector<double> samples(n);
    const double omega = 2.0 * std::numbers::pi * freq / sampleRate;
    for (int i = 0; i < n; ++i) samples[i] = std::sin(omega * i);
    m_label = QString("Sine %1 Hz").arg(freq);
    publish(samples);
}

void SimulationModel::generateChirp(double f0, double f1, double sampleRate, double durationSec) {
    m_currentCsvPath.clear();
    m_isWavLoaded = false;
    emit csvLoadedChanged();
    emit wavLoadedChanged();
    const int n = static_cast<int>(sampleRate * durationSec);
    std::vector<double> samples(n);
    const double pi = std::numbers::pi;
    const double k  = (f1 - f0) / durationSec;
    for (int i = 0; i < n; ++i) {
        const double t = i / sampleRate;
        samples[i] = std::sin(2.0 * pi * (f0 * t + 0.5 * k * t * t));
    }
    m_label = QString("Chirp %1–%2 Hz").arg(f0).arg(f1);
    publish(samples);
}

void SimulationModel::generateMultiTone(double fPass, double fStop, double sampleRate, double durationSec) {
    m_currentCsvPath.clear();
    m_isWavLoaded = false;
    emit csvLoadedChanged();
    emit wavLoadedChanged();
    const int n = static_cast<int>(sampleRate * durationSec);
    std::vector<double> samples(n);
    const double w1 = 2.0 * std::numbers::pi * fPass / sampleRate;
    const double w2 = 2.0 * std::numbers::pi * fStop / sampleRate;
    for (int i = 0; i < n; ++i) {
        samples[i] = 0.5 * std::sin(w1 * i) + 0.5 * std::sin(w2 * i);
    }
    m_label = QString("Dual-Tone (%1 Hz + %2 Hz)").arg(fPass).arg(fStop);
    publish(samples);
}

void SimulationModel::generateSquare(double freq, double sampleRate, double durationSec) {
    m_currentCsvPath.clear();
    m_isWavLoaded = false;
    emit csvLoadedChanged();
    emit wavLoadedChanged();
    const int n = static_cast<int>(sampleRate * durationSec);
    std::vector<double> samples(n);
    const double omega = 2.0 * std::numbers::pi * freq / sampleRate;
    for (int i = 0; i < n; ++i) {
        samples[i] = std::sin(omega * i) >= 0.0 ? 0.8 : -0.8;
    }
    m_label = QString("Square Wave %1 Hz").arg(freq);
    publish(samples);
}

void SimulationModel::generateNoise(double durationSec, double sampleRate) {
    m_currentCsvPath.clear();
    m_isWavLoaded = false;
    emit csvLoadedChanged();
    emit wavLoadedChanged();
    const int n = static_cast<int>(sampleRate * durationSec);
    std::vector<double> samples(n);
    for (int i = 0; i < n; ++i) {
        samples[i] = (static_cast<double>(rand()) / RAND_MAX) * 1.6 - 0.8;
    }
    m_label = QStringLiteral("White Noise");
    publish(samples);
}

void SimulationModel::applyFilter(QObject* enginePtr) {
    if (m_rawInput.empty()) return;
    auto* eng = qobject_cast<FilterEngine*>(enginePtr);
    if (!eng) return;

    static bool inApply = false;
    if (inApply) return;
    inApply = true;

    const auto& coeff = eng->coefficients();
    if (!coeff.isValid()) {
        inApply = false;
        return;
    }

    auto filtered = dsp::SignalProcessor::process(coeff, m_rawInput);

    m_output.clear();
    const int dispMax = 4096;
    const int step = std::max(1, static_cast<int>(filtered.size()) / dispMax);
    for (int i = 0; i < static_cast<int>(filtered.size()); i += step) {
        QVariantMap pt;
        pt["x"] = static_cast<double>(i);
        pt["y"] = filtered[i];
        m_output.append(pt);
    }

    emit dataChanged();
    inApply = false;
}

void SimulationModel::clear() {
    m_input.clear();
    m_output.clear();
    m_rawInput.clear();
    m_label.clear();
    m_csvColumns.clear();
    m_cachedCsvColumns.clear();
    m_cachedPreviewRows.clear();
    m_cachedDelimiter = ',';
    m_cachedTimeCol = -1;
    m_cachedSampleRate = 0.0;
    m_cachedDuration = 0.0;
    m_cachedRowCount = 0;
    m_currentCsvPath.clear();
    m_selectedCsvColumn = 0;
    m_isWavLoaded = false;
    m_lastError.clear();
    emit dataChanged();
    emit csvLoadedChanged();
    emit wavLoadedChanged();
    emit csvColumnsChanged();
    emit selectedCsvColumnChanged();
}

void SimulationModel::publish(const std::vector<double>& input) {
    m_rawInput = input;
    m_input.clear();
    m_output.clear();

    // Downsample to max 4096 points for display
    const int dispMax = 4096;
    const int step = std::max(1, static_cast<int>(input.size()) / dispMax);
    for (int i = 0; i < static_cast<int>(input.size()); i += step) {
        QVariantMap pt;
        pt["x"] = static_cast<double>(i);
        pt["y"] = input[i];
        m_input.append(pt);
    }

    emit dataChanged();
}
