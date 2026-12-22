#include "dsp/CsvReader.h"
#include <cctype>
#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace dsp {

namespace {

void stripBom(std::string& s) {
    if (s.size() >= 3 &&
        static_cast<unsigned char>(s[0]) == 0xEF &&
        static_cast<unsigned char>(s[1]) == 0xBB &&
        static_cast<unsigned char>(s[2]) == 0xBF) {
        s.erase(0, 3);
    }
}

bool isCommentOrEmpty(const std::string& line) {
    if (line.empty()) return true;
    size_t i = line.find_first_not_of(" \t\r\n");
    if (i == std::string::npos) return true;
    char c = line[i];
    if (c == '#' || c == '%') return true;
    if (c == '/' && i + 1 < line.size() && line[i + 1] == '/') return true;
    // Semicolon is only a comment if it doesn't appear elsewhere in the line
    if (c == ';' && line.find(';', i + 1) == std::string::npos) return true;
    return false;
}

char detectDelimiter(const std::vector<std::string>& lines) {
    int commaCount = 0;
    int semicolonCount = 0;
    int tabCount = 0;
    int pipeCount = 0;
    int spaceCount = 0;

    size_t checkLines = std::min<size_t>(lines.size(), 50);
    for (size_t i = 0; i < checkLines; ++i) {
        const auto& line = lines[i];
        bool inQuotes = false;
        int lCommas = 0, lSemis = 0, lTabs = 0, lPipes = 0, lSpaces = 0;
        for (char c : line) {
            if (c == '"' || c == '\'') inQuotes = !inQuotes;
            else if (!inQuotes) {
                if (c == ',') ++lCommas;
                else if (c == ';') ++lSemis;
                else if (c == '\t') ++lTabs;
                else if (c == '|') ++lPipes;
                else if (c == ' ') ++lSpaces;
            }
        }
        commaCount += lCommas;
        semicolonCount += lSemis;
        tabCount += lTabs;
        pipeCount += lPipes;
        if (lSpaces >= 1 && lCommas == 0 && lSemis == 0 && lTabs == 0 && lPipes == 0) {
            spaceCount += lSpaces;
        }
    }

    if (tabCount > 0 && tabCount >= commaCount && tabCount >= semicolonCount) return '\t';
    if (semicolonCount > 0 && semicolonCount >= commaCount) return ';';
    if (commaCount > 0) return ',';
    if (pipeCount > 0) return '|';
    if (spaceCount > 0) return ' ';
    return ',';
}

std::vector<std::string> splitLine(const std::string& line, char delimiter) {
    std::vector<std::string> tokens;
    std::string current;
    bool inQuotes = false;

    if (delimiter == ' ') {
        for (char c : line) {
            if (c == '"' || c == '\'') {
                inQuotes = !inQuotes;
            } else if (!inQuotes && (c == ' ' || c == '\t')) {
                if (!current.empty()) {
                    tokens.push_back(current);
                    current.clear();
                }
                continue;
            }
            current += c;
        }
        if (!current.empty()) tokens.push_back(current);
        return tokens;
    }

    for (char c : line) {
        if (c == '"' || c == '\'') {
            inQuotes = !inQuotes;
        } else if (c == delimiter && !inQuotes) {
            tokens.push_back(current);
            current.clear();
            continue;
        }
        current += c;
    }
    tokens.push_back(current);
    return tokens;
}

bool parseNumber(std::string token, double& out, char delimiter = ',') {
    while (!token.empty() && (token.front() == ' ' || token.front() == '\t' || token.front() == '\r' || token.front() == '\n'))
        token.erase(token.begin());
    while (!token.empty() && (token.back() == ' ' || token.back() == '\t' || token.back() == '\r' || token.back() == '\n'))
        token.pop_back();

    if (token.size() >= 2 && ((token.front() == '"' && token.back() == '"') ||
                              (token.front() == '\'' && token.back() == '\''))) {
        token = token.substr(1, token.size() - 2);
        while (!token.empty() && (token.front() == ' ' || token.front() == '\t' || token.front() == '\r' || token.front() == '\n'))
            token.erase(token.begin());
        while (!token.empty() && (token.back() == ' ' || token.back() == '\t' || token.back() == '\r' || token.back() == '\n'))
            token.pop_back();
    }

    if (token.empty()) return false;

    // Handle European decimal comma if delimiter is not comma
    if (delimiter != ',') {
        size_t commaPos = token.find(',');
        if (commaPos != std::string::npos) {
            size_t dotPos = token.find('.');
            if (dotPos == std::string::npos) {
                token[commaPos] = '.';
            } else if (dotPos < commaPos) {
                // e.g. 1.234,56 -> remove thousands dot, replace comma with dot
                token.erase(dotPos, 1);
                commaPos = token.find(',');
                if (commaPos != std::string::npos) token[commaPos] = '.';
            }
        }
    }

    const char* begin = token.c_str();
    char* end = nullptr;
    errno = 0;
    const double v = std::strtod(begin, &end);
    if (end == begin || errno == ERANGE) return false;
    while (*end == ' ' || *end == '\t' || *end == '\r' || *end == '\n') ++end;
    if (*end != '\0') return false;
    if (std::isnan(v) || std::isinf(v)) return false;

    out = v;
    return true;
}

std::string cleanHeader(std::string h) {
    while (!h.empty() && (h.front() == ' ' || h.front() == '\t' || h.front() == '\r' || h.front() == '\n'))
        h.erase(h.begin());
    while (!h.empty() && (h.back() == ' ' || h.back() == '\t' || h.back() == '\r' || h.back() == '\n'))
        h.pop_back();
    if (h.size() >= 2 && ((h.front() == '"' && h.back() == '"') || (h.front() == '\'' && h.back() == '\'')))
        h = h.substr(1, h.size() - 2);
    while (!h.empty() && (h.front() == ' ' || h.front() == '\t')) h.erase(h.begin());
    while (!h.empty() && (h.back() == ' ' || h.back() == '\t')) h.pop_back();
    return h;
}

std::string toLower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

struct ParsedTable {
    std::vector<std::string> headers;
    std::vector<std::vector<double>> columns;
    char delimiter = ',';
    int recommendedColumn = 0;
    int timeColumn = -1;
    double detectedSampleRate = 0.0;
    double timeDurationSec = 0.0;
    std::vector<std::vector<std::string>> previewRows;
};

ParsedTable parseTable(const std::string& path, char delimiterOverride = '\0', int headerMode = 0) {
#if defined(_WIN32)
    std::filesystem::path filePath(reinterpret_cast<const char8_t*>(path.c_str()));
#else
    std::filesystem::path filePath(path);
#endif
    std::ifstream f(filePath);
    if (!f) throw std::runtime_error("Cannot open CSV: " + path);

    std::vector<std::string> rawLines;
    std::string line;
    bool first = true;

    while (std::getline(f, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (first) {
            stripBom(line);
            first = false;
        }
        if (isCommentOrEmpty(line)) continue;
        rawLines.push_back(line);
    }

    if (rawLines.empty())
        throw std::runtime_error("CSV file is empty: " + path);

    char delimiter = delimiterOverride;
    if (delimiter == '\0') {
        delimiter = detectDelimiter(rawLines);
    }

    size_t numCols = 0;
    for (const auto& l : rawLines) {
        auto tokens = splitLine(l, delimiter);
        numCols = std::max(numCols, tokens.size());
    }
    if (numCols == 0) numCols = 1;

    std::vector<std::vector<double>> colData(numCols);
    std::vector<std::string> headerNames(numCols);
    std::vector<bool> hasNumeric(numCols, false);
    std::vector<std::vector<std::string>> previewRows;

    for (size_t rowIdx = 0; rowIdx < rawLines.size(); ++rowIdx) {
        auto tokens = splitLine(rawLines[rowIdx], delimiter);
        bool hasAnyNumber = false;
        std::vector<std::pair<bool, double>> parsedRow(numCols, {false, 0.0});

        for (size_t c = 0; c < tokens.size() && c < numCols; ++c) {
            double dummy = 0;
            if (parseNumber(tokens[c], dummy, delimiter)) {
                hasAnyNumber = true;
                parsedRow[c] = {true, dummy};
            }
        }

        // Explicit header mode handling
        if (headerMode == 1 && rowIdx == 0) {
            for (size_t c = 0; c < tokens.size() && c < numCols; ++c) {
                headerNames[c] = cleanHeader(tokens[c]);
            }
            continue;
        }

        // Header check / Oscilloscope metadata handling
        if (!hasAnyNumber) {
            if (headerMode != 2) {
                // Discard any stray numbers from earlier metadata headers ONLY if data block hasn't started
                size_t maxCurrentLen = 0;
                for (const auto& c : colData) maxCurrentLen = std::max(maxCurrentLen, c.size());
                if (maxCurrentLen < 5) {
                    for (auto& c : colData) c.clear();
                    std::fill(hasNumeric.begin(), hasNumeric.end(), false);
                    for (size_t c = 0; c < tokens.size() && c < numCols; ++c) {
                        headerNames[c] = cleanHeader(tokens[c]);
                    }
                }
            }
            continue;
        }

        // Collect preview rows (up to first 10 data rows)
        if (previewRows.size() < 10) {
            std::vector<std::string> prevTokens(numCols);
            for (size_t c = 0; c < numCols; ++c) {
                if (c < tokens.size()) {
                    prevTokens[c] = cleanHeader(tokens[c]);
                }
            }
            previewRows.push_back(prevTokens);
        }

        // Add numeric data
        for (size_t c = 0; c < numCols; ++c) {
            if (parsedRow[c].first) {
                hasNumeric[c] = true;
                colData[c].push_back(parsedRow[c].second);
            } else {
                // If this column already has numeric samples, repeat last sample for row alignment
                if (!colData[c].empty()) {
                    colData[c].push_back(colData[c].back());
                }
            }
        }
    }

    // For any columns that were completely non-numeric (e.g. timestamps like "10:00:00"),
    // clear them so callers know they have no numeric data
    for (size_t c = 0; c < numCols; ++c) {
        if (!hasNumeric[c]) {
            colData[c].clear();
        }
    }

    for (size_t c = 0; c < numCols; ++c) {
        if (headerNames[c].empty()) {
            headerNames[c] = "Column " + std::to_string(c + 1);
        }
    }

    // Determine time column and detected sample rate
    int timeCol = -1;
    double detectedFs = 0.0;
    double durationSec = 0.0;

    for (size_t c = 0; c < numCols; ++c) {
        if (colData[c].size() >= 2) {
            bool monotonic = true;
            double sumDt = 0.0;
            for (size_t i = 1; i < colData[c].size(); ++i) {
                double dt = colData[c][i] - colData[c][i - 1];
                if (dt <= 0.0) {
                    monotonic = false;
                    break;
                }
                sumDt += dt;
            }

            std::string h = toLower(headerNames[c]);
            bool hIsTime = (h.find("time") != std::string::npos ||
                            h.find("sec") != std::string::npos ||
                            h == "t" || h == "x" || h.find("index") != std::string::npos);

            if (monotonic && (hIsTime || c == 0)) {
                double avgDt = sumDt / static_cast<double>(colData[c].size() - 1);
                if (avgDt > 1e-12 && avgDt < 1000.0) {
                    timeCol = static_cast<int>(c);
                    detectedFs = 1.0 / avgDt;
                    durationSec = colData[c].back() - colData[c].front();
                    break;
                }
            }
        }
    }

    // Determine recommended signal column
    int recCol = 0;
    if (numCols > 1) {
        if (colData[0].empty() && !colData[1].empty()) {
            recCol = 1;
        } else if (timeCol == 0 && numCols > 1 && !colData[1].empty()) {
            recCol = 1;
        } else if (!colData[0].empty()) {
            recCol = 0;
        }
    }

    ParsedTable table;
    table.headers = headerNames;
    table.columns = std::move(colData);
    table.delimiter = delimiter;
    table.recommendedColumn = recCol;
    table.timeColumn = timeCol;
    table.detectedSampleRate = detectedFs;
    table.timeDurationSec = durationSec;
    table.previewRows = std::move(previewRows);
    return table;
}

} // anonymous namespace

std::vector<double> CsvReader::readColumn(const std::string& path, int column, bool /*hasHeader*/) {
    auto table = parseTable(path);
    if (table.columns.empty())
        throw std::runtime_error("CSV contains no valid columns: " + path);

    int targetCol = column;
    if (targetCol < 0) {
        targetCol = table.recommendedColumn;
    }

    // Graceful fallback if target column has no numeric values
    if (targetCol >= static_cast<int>(table.columns.size()) || table.columns[targetCol].empty()) {
        if (!table.columns[table.recommendedColumn].empty()) {
            targetCol = table.recommendedColumn;
        } else {
            for (size_t c = 0; c < table.columns.size(); ++c) {
                if (!table.columns[c].empty()) {
                    targetCol = static_cast<int>(c);
                    break;
                }
            }
        }
    }

    if (targetCol >= static_cast<int>(table.columns.size()) || table.columns[targetCol].empty()) {
        throw std::runtime_error("CSV contains no numeric samples in column " + std::to_string(column + 1));
    }

    return table.columns[targetCol];
}

CsvInfo CsvReader::inspect(const std::string& path, char delimiterOverride, int headerMode) {
    auto table = parseTable(path, delimiterOverride, headerMode);
    CsvInfo info;
    info.headers = table.headers;
    info.columnCount = static_cast<int>(table.headers.size());
    info.recommendedColumn = table.recommendedColumn;
    info.delimiter = table.delimiter;
    info.timeColumn = table.timeColumn;
    info.detectedSampleRate = table.detectedSampleRate;
    info.timeDurationSec = table.timeDurationSec;
    info.previewRows = std::move(table.previewRows);
    for (const auto& col : table.columns) {
        info.sampleCount = std::max(info.sampleCount, static_cast<int>(col.size()));
    }
    info.columns = std::move(table.columns);
    return info;
}

} // namespace dsp
