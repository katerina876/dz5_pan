#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <algorithm>

class TelemetryFilter {
private:
    std::vector<std::vector<std::string>> data;
    std::vector<std::string> header;
    size_t initialCount = 0;

public:
    bool loadFromCSV(const std::string& filename) {
        std::ifstream fin(filename);
        if (!fin.is_open()) {
            std::cerr << "Ошибка открытия файла для чтения\n";
            return false;
        }

        data.clear();
        header.clear();
        std::string line;

        if (std::getline(fin, line)) {
            std::stringstream ss(line);
            std::string item;
            while (std::getline(ss, item, ',')) {
                header.push_back(item);
            }
        }

        while (std::getline(fin, line)) {
            if (line.empty()) continue;

            std::stringstream ss(line);
            std::string item;
            std::vector<std::string> row;

            while (std::getline(ss, item, ',')) {
                row.push_back(item);
            }

            if (row.size() >= 5) {
                data.push_back(row);
            }
        }

        initialCount = data.size();
        fin.close();
        return true;
    }

    void filterData() {
        auto isValidAltitude = [](double alt) { return alt >= 0 && alt <= 20000; };
        auto isValidSpeed = [](double speed) { return speed >= 0 && speed <= 500; };

        auto it = std::remove_if(data.begin(), data.end(),
            [&](const std::vector<std::string>& row) {
                try {
                    double alt = std::stod(row[1]);
                    double speed = std::stod(row[2]);
                    return !(isValidAltitude(alt) && isValidSpeed(speed));
                } catch (...) {
                    return true;
                }
            });

        data.erase(it, data.end());
    }

    bool saveToCSV(const std::string& filename) {
        std::ofstream fout(filename);
        if (!fout.is_open()) {
            std::cerr << "Ошибка открытия файла для записи\n";
            return false;
        }

        if (!header.empty()) {
            for (size_t i = 0; i < header.size(); ++i) {
                fout << header[i] << (i + 1 < header.size() ? "," : "\n");
            }
        }

        for (const auto& row : data) {
            for (size_t i = 0; i < row.size(); ++i) {
                fout << row[i] << (i + 1 < row.size() ? "," : "\n");
            }
        }

        fout.close();
        return true;
    }

    void printFilteredStats() {
        std::cout << "Всего записей загружено: " << initialCount << "\n";
        std::cout << "Корректных записей осталось: " << data.size() << "\n";
        std::cout << "Удалено некорректных записей: " << (initialCount - data.size()) << "\n";
    }
};

int main() {
    std::ofstream initFile("telemetry.csv");
    initFile << "time,altitude,speed,heading,fuel\n"
             << "0,1000,250,45,80\n"
             << "1,1050,255,46,79\n"
             << "2,-50,260,47,78\n"
             << "3,1100,1000,48,77\n"
             << "4,1150,265,49,76\n";
    initFile.close();

    TelemetryFilter filter;
    if (filter.loadFromCSV("telemetry.csv")) {
        filter.filterData();
        filter.printFilteredStats();
        if (filter.saveToCSV("filtered_telemetry.csv")) {
            std::cout << "Отфильтрованные данные сохранены в filtered_telemetry.csv\n";
        }
    }

    return 0;
}
