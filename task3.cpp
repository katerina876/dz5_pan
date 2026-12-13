#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>

struct TelemetryData {
    double time;
    double altitude;
    double speed;
    double heading;
    double fuel;
};

class TelemetryLogger {
private:
    std::string baseFilename;
    std::string currentFilename;
    int fileIndex;
    size_t maxRecordsPerFile;
    size_t currentRecordsCount;

    std::string formatFilename(int index) const {
        std::ostringstream oss;
        oss << baseFilename << "_" << std::setw(3) << std::setfill('0') << index << ".bin";
        return oss.str();
    }

public:
    TelemetryLogger(const std::string& baseName = "telemetry", size_t maxRecords = 100)
        : baseFilename(baseName), fileIndex(1), maxRecordsPerFile(maxRecords), currentRecordsCount(0) {
        currentFilename = formatFilename(fileIndex);
        std::ofstream fout(currentFilename, std::ios::binary | std::ios::trunc);
        fout.close();
    }

    bool logData(double time, double altitude, double speed, double heading, double fuel) {
        rotateFileIfNeeded();

        std::ofstream fout(currentFilename, std::ios::binary | std::ios::app);
        if (!fout.is_open()) {
            std::cerr << "Ошибка открытия файла для записи\n";
            return false;
        }

        TelemetryData record{time, altitude, speed, heading, fuel};
        fout.write(reinterpret_cast<const char*>(&record), sizeof(TelemetryData));

        if (fout.fail()) {
            fout.close();
            return false;
        }

        fout.close();
        ++currentRecordsCount;
        return true;
    }

    void rotateFileIfNeeded() {
        if (currentRecordsCount >= maxRecordsPerFile) {
            ++fileIndex;
            currentFilename = formatFilename(fileIndex);
            currentRecordsCount = 0;

            std::ofstream fout(currentFilename, std::ios::binary | std::ios::trunc);
            fout.close();
        }
    }

    std::vector<TelemetryData> readLogFile(const std::string& filename) {
        std::vector<TelemetryData> records;
        std::ifstream fin(filename, std::ios::binary);

        if (!fin.is_open()) {
            std::cerr << "Ошибка открытия бинарного файла для чтения\n";
            return records;
        }

        TelemetryData record;
        while (fin.read(reinterpret_cast<char*>(&record), sizeof(TelemetryData))) {
            records.push_back(record);
        }

        fin.close();
        return records;
    }

    void printLogSummary() {
        std::vector<TelemetryData> records = readLogFile(currentFilename);
        std::cout << "Файл: " << currentFilename << "\n";
        std::cout << "Всего записей: " << records.size() << "\n";

        if (!records.empty()) {
            std::cout << std::fixed << std::setprecision(1);
            std::cout << "Начальное время: " << records.front().time << " с, "
                      << "Конечное время: " << records.back().time << " с\n";
            std::cout << "Конечная высота: " << records.back().altitude << " м, "
                      << "Конечная скорость: " << records.back().speed << " м/с, "
                      << "Остаток топлива: " << records.back().fuel << "\n";
        }
    }
};

int main() {
    TelemetryLogger logger("telemetry", 100);

    logger.logData(0.0, 100.0, 25.0, 45.0, 80.0);
    logger.logData(1.0, 105.0, 27.0, 46.0, 79.5);
    logger.logData(2.0, 110.0, 29.0, 47.0, 79.0);

    logger.printLogSummary();

    std::vector<TelemetryData> data = logger.readLogFile("telemetry_001.bin");
    std::cout << "\nСчитанные записи из telemetry_001.bin:\n";
    std::cout << std::fixed << std::setprecision(1);
    for (const auto& d : data) {
        std::cout << "Time: " << d.time
                  << ", Altitude: " << d.altitude
                  << ", Speed: " << d.speed
                  << ", Heading: " << d.heading
                  << ", Fuel: " << d.fuel << "\n";
    }

    return 0;
}
