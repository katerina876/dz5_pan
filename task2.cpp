#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <algorithm>
#include <iomanip>

struct Target {
    int id;
    std::string name;
    double x;
    double y;
    double z;
    double priority;
    double distance;
};

class TargetManager {
private:
    std::string filename;
    std::vector<Target> targets;

public:
    TargetManager(const std::string& filename = "targets.txt") : filename(filename) {}

    void addTarget(int id, const std::string& name, double x, double y, double z,
                   double priority, double distance) {
        targets.push_back({id, name, x, y, z, priority, distance});
    }

    bool removeTarget(int target_id) {
        auto it = std::remove_if(targets.begin(), targets.end(),
                                 [target_id](const Target& t) { return t.id == target_id; });
        if (it != targets.end()) {
            targets.erase(it, targets.end());
            return true;
        }
        return false;
    }

    void saveTargetsToFile() {
        std::ofstream fout(filename);
        if (!fout.is_open()) {
            std::cerr << "Ошибка открытия файла для записи\n";
            return;
        }

        fout << std::fixed << std::setprecision(1);
        for (const auto& t : targets) {
            fout << t.id << ","
                 << t.name << ","
                 << t.x << ","
                 << t.y << ","
                 << t.z << ","
                 << t.priority << ","
                 << t.distance << "\n";
        }

        fout.close();
    }

    void loadTargetsFromFile() {
        std::ifstream fin(filename);
        if (!fin.is_open()) {
            std::cerr << "Ошибка открытия файла для чтения\n";
            return;
        }

        targets.clear();
        std::string line;

        while (std::getline(fin, line)) {
            if (line.empty()) continue;

            std::stringstream ss(line);
            std::string item;
            Target t;

            if (std::getline(ss, item, ',')) t.id = std::stoi(item);
            if (std::getline(ss, item, ',')) t.name = item;
            if (std::getline(ss, item, ',')) t.x = std::stod(item);
            if (std::getline(ss, item, ',')) t.y = std::stod(item);
            if (std::getline(ss, item, ',')) t.z = std::stod(item);
            if (std::getline(ss, item, ',')) t.priority = std::stod(item);
            if (std::getline(ss, item, ',')) t.distance = std::stod(item);

            targets.push_back(t);
        }

        fin.close();
    }

    std::vector<Target> getHighPriorityTargets(double min_priority) {
        std::vector<Target> result;
        for (const auto& t : targets) {
            if (t.priority >= min_priority) {
                result.push_back(t);
            }
        }
        return result;
    }

    void sortByDistance() {
        std::sort(targets.begin(), targets.end(),
                  [](const Target& a, const Target& b) {
                      return a.distance < b.distance;
                  });
    }

    void printTargets() const {
        std::cout << "Цели в системе:\n";
        std::cout << std::fixed << std::setprecision(1);
        for (const auto& t : targets) {
            std::cout << "ID: " << t.id
                      << ", " << t.name
                      << ", Position: (" << t.x << ", " << t.y << ", " << t.z << ")"
                      << ", Priority: " << t.priority
                      << ", Distance: " << t.distance << "\n";
        }
    }
};

int main() {
    TargetManager manager("targets.txt");

    manager.addTarget(1, "Name1", 100.5, 200.3, 50.0, 0.8, 1500.0);
    manager.addTarget(2, "Name2", 150.2, 180.7, 300.0, 0.9, 2000.0);
    manager.addTarget(3, "Name3", 50.0, 50.0, 10.0, 0.1, 500.0);
    manager.saveTargetsToFile();

    TargetManager activeManager("targets.txt");
    activeManager.loadTargetsFromFile();
    activeManager.addTarget(4, "Name4", 200.0, 100.0, 20.0, 0.7, 1800.0);
    activeManager.printTargets();

    return 0;
}
