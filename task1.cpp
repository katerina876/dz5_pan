#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <cmath>
#include <iomanip>

struct TrajectoryPoint {
    double time;
    double x;
    double y;
    double z;
    double speed;
};

class TrajectoryLogger {
private:
    std::string filename;
    std::vector<TrajectoryPoint> points;

public:
    TrajectoryLogger(const std::string& filename) : filename(filename) {}

    void addPoint(double x, double y, double z, double speed, double time) {
        points.push_back({time, x, y, z, speed});
    }

    bool saveToCSV() {
        std::ofstream fout(filename);
        if (!fout.is_open()) {
            std::cerr << "Ошибка открытия файла для записи\n";
            return false;
        }

        fout << "time,x,y,z,speed\n";
        fout << std::fixed << std::setprecision(1);

        for (const auto& p : points) {
            fout << p.time << ","
                 << p.x << ","
                 << p.y << ","
                 << p.z << ","
                 << p.speed << "\n";
        }

        fout.close();
        return true;
    }

    bool loadFromCSV() {
        std::ifstream fin(filename);
        if (!fin.is_open()) {
            std::cerr << "Ошибка открытия файла для чтения\n";
            return false;
        }

        points.clear();
        std::string line;

        if (!std::getline(fin, line)) {
            fin.close();
            return false;
        }

        while (std::getline(fin, line)) {
            if (line.empty()) continue;

            std::stringstream ss(line);
            std::string item;
            TrajectoryPoint p;

            if (std::getline(ss, item, ',')) p.time = std::stod(item);
            if (std::getline(ss, item, ',')) p.x = std::stod(item);
            if (std::getline(ss, item, ',')) p.y = std::stod(item);
            if (std::getline(ss, item, ',')) p.z = std::stod(item);
            if (std::getline(ss, item, ',')) p.speed = std::stod(item);

            points.push_back(p);
        }

        fin.close();
        return true;
    }

    double calculateTotalDistance() {
        double totalDistance = 0.0;
        for (size_t i = 1; i < points.size(); ++i) {
            double dx = points[i].x - points[i - 1].x;
            double dy = points[i].y - points[i - 1].y;
            double dz = points[i].z - points[i - 1].z;
            totalDistance += std::sqrt(dx * dx + dy * dy + dz * dz);
        }
        return totalDistance;
    }

    double findMaxSpeed() {
        if (points.empty()) return 0.0;

        double maxSpeed = points[0].speed;
        for (size_t i = 1; i < points.size(); ++i) {
            if (points[i].speed > maxSpeed) {
                maxSpeed = points[i].speed;
            }
        }
        return maxSpeed;
    }

    void printStatistics() {
        std::cout << std::fixed << std::setprecision(2);
        std::cout << "Количество точек: " << points.size() << "\n";
        std::cout << "Общее расстояние: " << calculateTotalDistance() << " м\n";
        std::cout << "Максимальная скорость: " << findMaxSpeed() << " м/с\n";
    }
};

int main() {
    TrajectoryLogger logger("trajectory.csv");

    logger.addPoint(10.5, 20.3, 100.0, 25.0, 0.0);
    logger.addPoint(15.2, 25.1, 105.0, 27.5, 1.5);
    logger.addPoint(20.8, 30.7, 110.0, 30.0, 3.0);

    if (logger.saveToCSV()) {
        std::cout << "Траектория успешно сохранена в trajectory.csv\n";
    }

    TrajectoryLogger reader("trajectory.csv");
    if (reader.loadFromCSV()) {
        std::cout << "Траектория успешно загружена:\n";
        reader.printStatistics();
    }

    return 0;
}
