#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <cmath>
#include <stdexcept>
#include <iomanip>

struct Waypoint {
    int id;
    double x;
    double y;
    double z;
    double speed;
    std::string desc;
};

class WaypointManager {
private:
    std::string filename;
    std::vector<Waypoint> waypoints;
    size_t currentIndex;

public:
    WaypointManager(const std::string& filename = "waypoints.txt")
        : filename(filename), currentIndex(0) {}

    void addWaypoint(int id, double x, double y, double z,
                     double speed, const std::string& desc) {
        waypoints.push_back({id, x, y, z, speed, desc});
    }

    bool saveRoute() {
        std::ofstream fout(filename);
        if (!fout.is_open()) {
            std::cerr << "Ошибка открытия файла для записи\n";
            return false;
        }

        fout << std::fixed << std::setprecision(1);
        for (const auto& wp : waypoints) {
            fout << wp.id << ","
                 << wp.x << ","
                 << wp.y << ","
                 << wp.z << ","
                 << wp.speed << ","
                 << wp.desc << "\n";
        }

        fout.close();
        return true;
    }

    bool loadRoute() {
        std::ifstream fin(filename);
        if (!fin.is_open()) {
            std::cerr << "Ошибка открытия файла для чтения\n";
            return false;
        }

        waypoints.clear();
        currentIndex = 0;
        std::string line;

        while (std::getline(fin, line)) {
            if (line.empty()) continue;

            std::stringstream ss(line);
            std::string item;
            Waypoint wp;

            if (std::getline(ss, item, ',')) wp.id = std::stoi(item);
            if (std::getline(ss, item, ',')) wp.x = std::stod(item);
            if (std::getline(ss, item, ',')) wp.y = std::stod(item);
            if (std::getline(ss, item, ',')) wp.z = std::stod(item);
            if (std::getline(ss, item, ',')) wp.speed = std::stod(item);
            if (std::getline(ss, item, ',')) wp.desc = item;

            waypoints.push_back(wp);
        }

        fin.close();
        return true;
    }

    double calculateTotalDistance() {
        double total = 0.0;
        for (size_t i = 1; i < waypoints.size(); ++i) {
            double dx = waypoints[i].x - waypoints[i - 1].x;
            double dy = waypoints[i].y - waypoints[i - 1].y;
            double dz = waypoints[i].z - waypoints[i - 1].z;
            total += std::sqrt(dx * dx + dy * dy + dz * dz);
        }
        return total;
    }

    Waypoint getCurrentWaypoint() const {
        if (waypoints.empty() || currentIndex >= waypoints.size()) {
            throw std::out_of_range("Текущая точка маршрута недоступна");
        }
        return waypoints[currentIndex];
    }

    Waypoint getNextWaypoint() {
        if (currentIndex + 1 >= waypoints.size()) {
            throw std::out_of_range("Следующая точка маршрута отсутствует");
        }
        return waypoints[currentIndex + 1];
    }

    bool checkWaypointReached(double x, double y, double z) {
        if (currentIndex >= waypoints.size()) {
            return false;
        }

        const double tolerance = 5.0;
        double dx = waypoints[currentIndex].x - x;
        double dy = waypoints[currentIndex].y - y;
        double dz = waypoints[currentIndex].z - z;
        double dist = std::sqrt(dx * dx + dy * dy + dz * dz);

        if (dist <= tolerance) {
            if (currentIndex + 1 < waypoints.size()) {
                ++currentIndex;
            }
            return true;
        }
        return false;
    }

    size_t getWaypointCount() const {
        return waypoints.size();
    }
};

int main() {
    WaypointManager initialRoute("waypoints.txt");
    initialRoute.addWaypoint(1, 0.0, 0.0, 100.0, 25.0, "Start");
    initialRoute.addWaypoint(2, 100.0, 50.0, 150.0, 30.0, "CheckpointA");
    initialRoute.addWaypoint(3, 200.0, 100.0, 200.0, 35.0, "CheckpointB");
    initialRoute.saveRoute();

    WaypointManager manager("waypoints.txt");
    if (manager.loadRoute()) {
        std::cout << std::fixed << std::setprecision(1);
        std::cout << "Маршрут загружен: " << manager.getWaypointCount() << " точек\n";
        std::cout << "Общее расстояние: " << manager.calculateTotalDistance() << " метров\n";

        Waypoint current = manager.getCurrentWaypoint();
        Waypoint next = manager.getNextWaypoint();

        std::cout << "Текущая точка: " << current.desc
                  << " (" << current.x << ", " << current.y << ", " << current.z << ")\n";
        std::cout << "Следующая точка: " << next.desc
                  << " (" << next.x << ", " << next.y << ", " << next.z << ")\n";
    }

    return 0;
}
