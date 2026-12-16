#include "common.hpp"

#include <algorithm>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#if defined(_WIN32)
#define PSAPI_VERSION 1
#include <windows.h>
#include <psapi.h>
#elif defined(__APPLE__) || defined(__linux__)
#include <sys/resource.h>
#else
#error "Peak memory measurement is supported on Windows, Linux, and macOS"
#endif

namespace {

std::vector<std::string> parseCsvRow(const std::string& line) {
    std::vector<std::string> fields;
    std::string field;
    bool quoted = false;

    for (std::size_t i = 0; i < line.size(); ++i) {
        const char ch = line[i];
        if (quoted) {
            if (ch == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    field.push_back('"');
                    ++i;
                } else {
                    quoted = false;
                }
            } else {
                field.push_back(ch);
            }
        } else if (ch == ',') {
            fields.push_back(std::move(field));
            field.clear();
        } else if (ch == '"') {
            if (!field.empty()) {
                throw std::runtime_error("Malformed CSV: quote in an unquoted field");
            }
            quoted = true;
        } else {
            field.push_back(ch);
        }
    }

    if (quoted) {
        throw std::runtime_error("Malformed CSV: unterminated quoted field");
    }
    if (!field.empty() && field.back() == '\r') {
        field.pop_back();
    }
    fields.push_back(std::move(field));
    return fields;
}

using Columns = std::unordered_map<std::string, std::size_t>;

Columns readHeader(std::ifstream& input, const std::string& path) {
    std::string line;
    if (!std::getline(input, line)) {
        throw std::runtime_error("CSV file is empty: " + path);
    }

    const std::vector<std::string> fields = parseCsvRow(line);
    Columns columns;
    for (std::size_t i = 0; i < fields.size(); ++i) {
        if (!columns.emplace(fields[i], i).second) {
            throw std::runtime_error("Duplicate CSV column in: " + path);
        }
    }
    return columns;
}

std::size_t requiredColumn(const Columns& columns, const std::string& name,
                           const std::string& path) {
    const auto column = columns.find(name);
    if (column == columns.end()) {
        throw std::runtime_error("Missing CSV column '" + name + "' in: " + path);
    }
    return column->second;
}

long long parseInteger(const std::string& field, const std::string& column) {
    std::size_t parsed = 0;
    long long value = 0;
    try {
        value = std::stoll(field, &parsed);
    } catch (const std::invalid_argument&) {
        throw std::runtime_error("Invalid integer in CSV column '" + column + "'");
    } catch (const std::out_of_range&) {
        throw std::runtime_error("Invalid integer in CSV column '" + column + "'");
    }
    if (parsed != field.size()) {
        throw std::runtime_error("Invalid integer in CSV column '" + column + "'");
    }
    return value;
}

std::string matchingItemsPath(const std::string& instancesPath) {
    const std::string prefix = "instances_";
    const std::size_t separator = instancesPath.find_last_of("/\\");
    const std::size_t filenameStart =
        separator == std::string::npos ? 0 : separator + 1;
    const std::string filename = instancesPath.substr(filenameStart);
    if (filename.compare(0, prefix.size(), prefix) != 0) {
        throw std::runtime_error(
            "Instances filename must start with 'instances_': " + instancesPath);
    }
    return instancesPath.substr(0, filenameStart) + "items_" +
           filename.substr(prefix.size());
}

std::string csvField(const std::string& field) {
    if (field.find_first_of(",\"\r\n") == std::string::npos) {
        return field;
    }

    std::string escaped = "\"";
    for (char ch : field) {
        if (ch == '"') {
            escaped += "\"\"";
        } else {
            escaped += ch;
        }
    }
    escaped += '"';
    return escaped;
}

void printFailureRow(const std::string& algo) {
    std::cout << csvField(algo);
    for (int field = 1; field < 9; ++field) {
        std::cout << ',';
    }
    std::cout << ",error\n";
}

std::string selectedItemsField(const Result& result) {
    std::ostringstream field;
    field << std::setprecision(15);
    for (std::size_t i = 0; i < result.chosen.size(); ++i) {
        if (i != 0) {
            field << ';';
        }
        field << result.chosen[i].id << ':' << result.chosen[i].fraction;
    }
    return field.str();
}

long long peakMemoryKb() {
#if defined(_WIN32)
    PROCESS_MEMORY_COUNTERS counters{};
    counters.cb = sizeof(counters);
    if (!GetProcessMemoryInfo(
            GetCurrentProcess(), &counters, sizeof(counters))) {
        throw std::runtime_error("GetProcessMemoryInfo failed");
    }
    return static_cast<long long>(counters.PeakWorkingSetSize / 1024);
#else
    rusage usage{};
    if (getrusage(RUSAGE_SELF, &usage) != 0) {
        throw std::runtime_error("getrusage failed");
    }
#if defined(__APPLE__)
    return static_cast<long long>(usage.ru_maxrss / 1024);
#else
    return static_cast<long long>(usage.ru_maxrss);
#endif
#endif
}

} // namespace

Instance readInstance(const std::string& path) {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("Cannot open instances CSV: " + path);
    }

    const Columns columns = readHeader(input, path);
    const std::size_t idColumn = requiredColumn(columns, "instance_id", path);
    std::string line;
    std::string onlyId;
    std::size_t instanceCount = 0;
    while (std::getline(input, line)) {
        if (line.empty() || line == "\r") {
            continue;
        }
        const std::vector<std::string> fields = parseCsvRow(line);
        if (idColumn >= fields.size()) {
            throw std::runtime_error("Malformed instances CSV row in: " + path);
        }
        onlyId = fields[idColumn];
        ++instanceCount;
    }

    if (instanceCount != 1) {
        throw std::runtime_error(
            "readInstance(path) requires exactly one instance row; provide an instance ID");
    }
    return readInstance(path, onlyId);
}

Instance readInstance(const std::string& path, const std::string& instanceId) {
    std::ifstream instancesFile(path);
    if (!instancesFile) {
        throw std::runtime_error("Cannot open instances CSV: " + path);
    }

    const Columns instanceColumns = readHeader(instancesFile, path);
    const std::size_t idColumn = requiredColumn(instanceColumns, "instance_id", path);
    const std::size_t countColumn = requiredColumn(instanceColumns, "n", path);
    const std::size_t capacityColumn = requiredColumn(instanceColumns, "capacity", path);

    Instance instance{};
    instance.name = instanceId;
    std::size_t expectedItemCount = 0;
    bool foundInstance = false;
    std::string line;
    while (std::getline(instancesFile, line)) {
        if (line.empty() || line == "\r") {
            continue;
        }
        const std::vector<std::string> fields = parseCsvRow(line);
        const std::size_t requiredSize =
            std::max(idColumn, std::max(countColumn, capacityColumn)) + 1;
        if (fields.size() < requiredSize) {
            throw std::runtime_error("Malformed instances CSV row in: " + path);
        }
        if (fields[idColumn] != instanceId) {
            continue;
        }
        if (foundInstance) {
            throw std::runtime_error("Duplicate instance ID in instances CSV: " + instanceId);
        }

        const long long itemCount = parseInteger(fields[countColumn], "n");
        if (itemCount < 0 ||
            static_cast<unsigned long long>(itemCount) >
                static_cast<unsigned long long>(std::numeric_limits<std::size_t>::max())) {
            throw std::runtime_error("Invalid item count for instance: " + instanceId);
        }
        expectedItemCount = static_cast<std::size_t>(itemCount);
        instance.capacity = parseInteger(fields[capacityColumn], "capacity");
        foundInstance = true;
    }
    if (!foundInstance) {
        throw std::runtime_error("Instance ID not found: " + instanceId);
    }

    const std::string itemsPath = matchingItemsPath(path);
    std::ifstream itemsFile(itemsPath);
    if (!itemsFile) {
        throw std::runtime_error("Cannot open matching items CSV: " + itemsPath);
    }
    const Columns itemColumns = readHeader(itemsFile, itemsPath);
    const std::size_t itemInstanceColumn =
        requiredColumn(itemColumns, "instance_id", itemsPath);
    const std::size_t itemIdColumn =
        requiredColumn(itemColumns, "item_index", itemsPath);
    const std::size_t weightColumn = requiredColumn(itemColumns, "weight", itemsPath);
    const std::size_t valueColumn = requiredColumn(itemColumns, "profit", itemsPath);
    const std::size_t requiredSize =
        std::max(itemInstanceColumn,
                 std::max(itemIdColumn, std::max(weightColumn, valueColumn))) + 1;

    while (std::getline(itemsFile, line)) {
        if (line.empty() || line == "\r") {
            continue;
        }
        const std::vector<std::string> fields = parseCsvRow(line);
        if (fields.size() < requiredSize) {
            throw std::runtime_error("Malformed items CSV row in: " + itemsPath);
        }
        if (fields[itemInstanceColumn] != instanceId) {
            continue;
        }

        const long long itemId = parseInteger(fields[itemIdColumn], "item_index");
        if (itemId < std::numeric_limits<int>::min() ||
            itemId > std::numeric_limits<int>::max()) {
            throw std::runtime_error("Item ID is outside the supported integer range");
        }
        instance.items.push_back({
            static_cast<int>(itemId),
            parseInteger(fields[valueColumn], "profit"),
            parseInteger(fields[weightColumn], "weight")
        });
    }

    if (instance.items.size() != expectedItemCount) {
        throw std::runtime_error("Item count does not match instance metadata: " + instanceId);
    }
    return instance;
}

int main(int argc, char* argv[]) {
    const std::string algo = argc > 1 ? argv[1] : "";
    if (argc != 4) {
        std::cerr << "Usage: ./knapsack <algo> <instances_file> <instance_id>\n";
        printFailureRow(algo);
        return 1;
    }

    const std::unordered_map<std::string, Result (*)(const Instance&)> dispatch = {
        {"dfs_rec", dfsRecursive},
        {"dfs_it", dfsIterative},
        {"bfs", bfs},
        {"dp_td", dpTopDown},
        {"dp_bu", dpBottomUp},
        {"g_value", greedyValue},
        {"g_weight", greedyWeight},
        {"g_ratio", greedyRatio}
    };
    const auto selectedAlgorithm = dispatch.find(algo);
    if (selectedAlgorithm == dispatch.end()) {
        std::cerr << "Unknown algorithm: " << algo << '\n';
        printFailureRow(algo);
        return 1;
    }

    try {
        const Instance instance = readInstance(argv[2], argv[3]);
        const auto start = std::chrono::steady_clock::now();
        Result result = selectedAlgorithm->second(instance);
        std::size_t repetitions = 1;
        auto finish = std::chrono::steady_clock::now();
        double elapsedMs =
            std::chrono::duration<double, std::milli>(finish - start).count();
        while (elapsedMs < 20.0 && repetitions < 1000) {
            result = selectedAlgorithm->second(instance);
            ++repetitions;
            finish = std::chrono::steady_clock::now();
            elapsedMs =
                std::chrono::duration<double, std::milli>(finish - start).count();
        }
        const double timeMs = elapsedMs / static_cast<double>(repetitions);
        const long long memoryKb = peakMemoryKb();

        std::cout << csvField(algo) << ',' << csvField(instance.name) << ','
                  << instance.items.size() << ',' << instance.capacity << ','
                  << std::setprecision(15) << result.value << ','
                  << result.chosen.size() << ','
                  << csvField(selectedItemsField(result)) << ','
                  << timeMs << ',' << memoryKb << ",ok\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        printFailureRow(algo);
        return 1;
    }

    return 0;
}
