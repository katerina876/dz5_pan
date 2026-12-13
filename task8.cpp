#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <numeric>
#include <iomanip>

class FuelAnalyzer {
private:
    std::vector<double> time_data;
    std::vector<double> fuel_data;
    std::vector<double> rpm_data;
    std::vector<size_t> anomaly_indices;

public:
    bool loadData(const std::string& filename) {
        std::ifstream fin(filename);
        if (!fin.is_open()) {
            std::cerr << "Ошибка открытия файла для чтения\n";
            return false;
        }

        time_data.clear();
        fuel_data.clear();
        rpm_data.clear();
        anomaly_indices.clear();

        std::string line;
        if (!std::getline(fin, line)) {
            fin.close();
            return false;
        }

        while (std::getline(fin, line)) {
            if (line.empty()) continue;

            std::stringstream ss(line);
            std::string item;
            double t = 0.0, fuel = 0.0, rpm = 0.0;

            if (std::getline(ss, item, ',')) t = std::stod(item);
            if (std::getline(ss, item, ',')) fuel = std::stod(item);
            if (std::getline(ss, item, ',')) rpm = std::stod(item);

            time_data.push_back(t);
            fuel_data.push_back(fuel);
            rpm_data.push_back(rpm);
        }

        fin.close();
        return true;
    }

    double calculateAverageConsumption() {
        if (fuel_data.empty()) return 0.0;
        double sum = std::accumulate(fuel_data.begin(), fuel_data.end(), 0.0);
        return sum / static_cast<double>(fuel_data.size());
    }

    void detectAnomalies() {
        anomaly_indices.clear();
        double average = calculateAverageConsumption();

        auto isAnomaly = [avg = average, threshold = 1.4](double consumption) {
            return consumption > avg * threshold;
        };

        for (size_t i = 0; i < fuel_data.size(); ++i) {
            if (isAnomaly(fuel_data[i])) {
                anomaly_indices.push_back(i);
            }
        }
    }

    void generateReport(const std::string& filename) {
        std::ofstream fout(filename);
        if (!fout.is_open()) {
            std::cerr << "Ошибка открытия файла для записи отчета\n";
            return;
        }

        fout << std::fixed << std::setprecision(2);
        fout << "Отчет анализа расхода топлива\n";
        fout << "Всего записей: " << fuel_data.size() << "\n";
        fout << "Средний расход топлива: " << calculateAverageConsumption() << "\n";
        fout << "Обнаружено аномалий: " << anomaly_indices.size() << "\n";

        for (size_t idx : anomaly_indices) {
            fout << "Время: " << time_data[idx]
                 << ", Расход: " << fuel_data[idx]
                 << ", Обороты двигателя: " << rpm_data[idx] << "\n";
        }

        fout.close();
    }
};

int main() {
    std::ofstream initFile("fuel_data.csv");
    initFile << "time,fuel_consumption,engine_rpm\n"
             << "0,120,8000\n"
             << "1,125,8100\n"
             << "2,130,8200\n"
             << "3,200,8300\n"
             << "4,128,8250\n"
             << "5,126,8150\n";
    initFile.close();

    FuelAnalyzer analyzer;
    if (analyzer.loadData("fuel_data.csv")) {
        analyzer.detectAnomalies();
        analyzer.generateReport("fuel_report.txt");
        std::cout << "Отчет успешно сохранен в fuel_report.txt\n";
    }

    return 0;
}
