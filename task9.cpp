#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <algorithm>
#include <iomanip>

class Aircraft {
private:
    double mass;
    double wing_area;
    double Cx;
    double Cy;
    double P;
    double Cp;
    double x, y;
    double V;

public:
    Aircraft(double m = 0.0, double area = 0.0, double cx = 0.0, double cy = 0.0,
             double thrust = 0.0, double cp = 0.0)
        : mass(m), wing_area(area), Cx(cx), Cy(cy), P(thrust), Cp(cp), x(0.0), y(0.0), V(0.0) {}

    bool loadFromFile(const std::string& filename) {
        std::ifstream fin(filename);
        if (!fin.is_open()) {
            std::cerr << "Ошибка открытия файла параметров ЛА\n";
            return false;
        }

        std::string line;
        while (std::getline(fin, line)) {
            if (line.empty()) continue;

            size_t pos = line.find('=');
            if (pos == std::string::npos) continue;

            std::string key = line.substr(0, pos);
            double value = std::stod(line.substr(pos + 1));

            if (key == "mass") mass = value;
            else if (key == "wing_area") wing_area = value;
            else if (key == "Cx") Cx = value;
            else if (key == "Cy") Cy = value;
            else if (key == "max_thrust" || key == "P") P = value;
            else if (key == "specific_consumption" || key == "Cp") Cp = value;
        }

        fin.close();
        return true;
    }

    double accelerationX(double speed, double rho) const {
        double drag = 0.5 * rho * speed * speed * wing_area * Cx;
        return (P - drag) / mass;
    }

    double accelerationY(double speed, double rho) const {
        double lift = 0.5 * rho * speed * speed * wing_area * Cy;
        return (lift - mass * 9.81) / mass;
    }

    double fuelConsumed(double dt) const {
        return Cp * P * dt;
    }

    void printParams() const {
        std::cout << "Параметры ЛА:\n"
                  << "Масса: " << mass << " кг\n"
                  << "Площадь крыла: " << wing_area << " м^2\n"
                  << "Cx: " << Cx << ", Cy: " << Cy << "\n"
                  << "Макс. тяга (P): " << P << " Н\n"
                  << "Удельный расход (Cp): " << Cp << "\n";
    }
};

class Environment {
private:
    struct AtmosphereRow {
        double altitude;
        double density;
        double pressure;
    };

    std::vector<AtmosphereRow> table;

    double interpolate(double altitude, bool isDensity) const {
        if (table.empty()) return 0.0;
        if (altitude <= table.front().altitude) {
            return isDensity ? table.front().density : table.front().pressure;
        }
        if (altitude >= table.back().altitude) {
            return isDensity ? table.back().density : table.back().pressure;
        }

        for (size_t i = 1; i < table.size(); ++i) {
            if (altitude <= table[i].altitude) {
                double h0 = table[i - 1].altitude;
                double h1 = table[i].altitude;
                double v0 = isDensity ? table[i - 1].density : table[i - 1].pressure;
                double v1 = isDensity ? table[i].density : table[i].pressure;
                return v0 + (v1 - v0) * (altitude - h0) / (h1 - h0);
            }
        }
        return 0.0;
    }

public:
    bool loadAtmosphereTable(const std::string& filename) {
        std::ifstream fin(filename);
        if (!fin.is_open()) {
            std::cerr << "Ошибка открытия файла таблицы атмосферы\n";
            return false;
        }

        table.clear();
        std::string line;

        if (!std::getline(fin, line)) {
            fin.close();
            return false;
        }

        while (std::getline(fin, line)) {
            if (line.empty()) continue;

            std::stringstream ss(line);
            std::string item;
            AtmosphereRow row;

            if (std::getline(ss, item, ',')) row.altitude = std::stod(item);
            if (std::getline(ss, item, ',')) row.density = std::stod(item);
            if (std::getline(ss, item, ',')) row.pressure = std::stod(item);

            table.push_back(row);
        }

        std::sort(table.begin(), table.end(),
                  [](const AtmosphereRow& a, const AtmosphereRow& b) {
                      return a.altitude < b.altitude;
                  });

        fin.close();
        return true;
    }

    double getDensity(double altitude) const {
        return interpolate(altitude, true);
    }

    double getAtmosphericPressure(double altitude) const {
        return interpolate(altitude, false);
    }
};

int main() {
    std::ofstream acFile("aircraft_params.txt");
    acFile << "mass=18400\n"
           << "wing_area=62\n"
           << "Cx=0.02\n"
           << "Cy=3.45\n"
           << "max_thrust=14500\n"
           << "specific_consumption=0.75\n";
    acFile.close();

    std::ofstream envFile("atmosphere.csv");
    envFile << "altitude,density,pressure\n"
            << "0,1.225,101325\n"
            << "1000,1.112,89880\n"
            << "2000,1.007,79500\n";
    envFile.close();

    Aircraft ac;
    if (ac.loadFromFile("aircraft_params.txt")) {
        ac.printParams();
    }

    Environment env;
    if (env.loadAtmosphereTable("atmosphere.csv")) {
        double h = 1500.0;
        std::cout << std::fixed << std::setprecision(4);
        std::cout << "\nПараметры атмосферы на высоте " << h << " м:\n";
        std::cout << "Плотность воздуха: " << env.getDensity(h) << " кг/м^3\n";
        std::cout << "Давление: " << env.getAtmosphericPressure(h) << " Па\n";
    }

    return 0;
}
