#pragma once
#include <string>
#include <vector>

namespace dsp {

struct CsvInfo {
    std::vector<std::string> headers;
    int columnCount = 0;
    int sampleCount = 0;
    int recommendedColumn = 0;
    char delimiter = ',';
    int timeColumn = -1;
    double detectedSampleRate = 0.0;
    double timeDurationSec = 0.0;
    std::vector<std::vector<std::string>> previewRows;
    std::vector<std::vector<double>> columns;
};

class CsvReader {
public:
    // Read a column of sample values (one per line or multi-column, optional header row).
    // If column == -1, auto-detects the signal column (e.g. skips time/index column).
    // If column >= 0 and has numeric samples, reads that column; if that column has 0 numeric
    // samples (e.g. non-numeric timestamps/labels), gracefully falls back to the recommended signal column.
    static std::vector<double> readColumn(const std::string& path, int column = -1, bool hasHeader = true);

    // Inspect columns, headers, detected signal column, sampling rate, and data in a CSV.
    // delimiterOverride can force a delimiter (',', ';', '\t', '|', ' ') or '\0' for auto-detect.
    // headerMode: 0 = auto-detect, 1 = force first row as headers, 2 = force no headers.
    static CsvInfo inspect(const std::string& path, char delimiterOverride = '\0', int headerMode = 0);
};

} // namespace dsp
