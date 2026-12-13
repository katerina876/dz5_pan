#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>
#include <iomanip>

class WaypointSorter {
private:
    struct Waypoint {
        int id;
        double x, y, z;
        std::string name;
        double distance;
    };

    std::vector<Waypoint> waypoints;

public:
    bool loadWaypoints(const std::string& filename) {
        std::ifstream fin(filename);
        if (!fin.is_open()) {
            std::cerr << "Ошибка открытия файла для чтения\n";
            return false;
        }

        waypoints.clear();
        std::string line;

        while (std::getline(fin, line)) {
            if (line.empty()) continue;

            std::stringstream ss(line);
            std::string item;
            Waypoint wp;
            wp.distance = 0.0;

            if (std::getline(ss, item, ',')) wp.id = std::stoi(item);
            if (std::getline(ss, item, ',')) wp.x = std::stod(item);
            if (std::getline(ss, item, ',')) wp.y = std::stod(item);
            if (std::getline(ss, item, ',')) wp.z = std::stod(item);
            if (std::getline(ss, item, ',')) wp.name = item;

            waypoints.push_back(wp);
        }

        fin.close();
        return true;
    }

    void calculateDistances(double current_x, double current_y, double current_z) {
        for (auto& wp : waypoints) {
            double dx = wp.x - current_x;
            double dy = wp.y - current_y;
            double dz = wp.z - current_z;
            wp.distance = std::sqrt(dx * dx + dy * dy + dz * dz);
        }
    }

    void sortByDistance() {
        auto compareByDistance = [](const Waypoint& a, const Waypoint& b) {
            return a.distance < b.distance;
        };
        std::sort(waypoints.begin(), waypoints.end(), compareByDistance);
    }

    void saveSortedWaypoints(const std::string& filename) {
        std::ofstream fout(filename);
        if (!fout.is_open()) {
            std::cerr << "Ошибка открытия файла для записи\n";
            return;
        }

        fout << std::fixed << std::setprecision(2);
        for (const auto& wp : waypoints) {
            fout << wp.id << ","
                 << wp.x << ","
                 << wp.y << ","
                 << wp.z << ","
                 << wp.name << ","
                 << wp.distance << "\n";
        }

        fout.close();
    }

    void printWaypoints() const {
        std::cout << std::fixed << std::setprecision(2);
        for (const auto& wp : waypoints) {
            std::cout << "ID: " << wp.id
                      << ", Name: " << wp.name
                      << ", Coords: (" << wp.x << ", " << wp.y << ", " << wp.z << ")"
                      << ", Distance: " << wp.distance << "\n";
        }
    }
};

int main() {
    std::ofstream initFile("waypoints.txt");
    initFile << "1,1000,500,2000,CheckpointA\n"
             << "2,2000,1500,2500,CheckpointB\n"
             << "3,500,1000,1500,CheckpointC\n"
             << "4,3000,2000,3000,CheckpointD\n";
    initFile.close();

    WaypointSorter sorter;
    if (sorter.loadWaypoints("waypoints.txt")) {
        sorter.calculateDistances(800.0, 600.0, 1800.0);
        sorter.sortByDistance();
        sorter.printWaypoints();
        sorter.saveSortedWaypoints("sorted_waypoints.txt");
    }

    return 0;
}
