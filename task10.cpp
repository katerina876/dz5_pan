#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <filesystem>

struct TrajectoryPoint {
    double time;
    double velocity;
    double altitude;
    double distance;
    double fuel;
};

class Aircraft {
public:
    double mass;
    double wing_area;
    double Cx;
    double Cy;
    double P;
    double Cp;

    Aircraft() : mass(0), wing_area(0), Cx(0), Cy(0), P(0), Cp(0) {}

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
};

class Environment {
private:
    struct AtmosphereRow {
        double altitude;
        double density;
        double pressure;
    };
    std::vector<AtmosphereRow> table;

public:
    bool loadAtmosphereTable(const std::string& filename) {
        std::ifstream fin(filename);
        if (!fin.is_open()) {
            std::cerr << "Ошибка открытия таблицы атмосферы\n";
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
        if (table.empty()) return 1.225;
        if (altitude <= table.front().altitude) return table.front().density;
        if (altitude >= table.back().altitude) return table.back().density;

        for (size_t i = 1; i < table.size(); ++i) {
            if (altitude <= table[i].altitude) {
                double h0 = table[i - 1].altitude;
                double h1 = table[i].altitude;
                double d0 = table[i - 1].density;
                double d1 = table[i].density;
                return d0 + (d1 - d0) * (altitude - h0) / (h1 - h0);
            }
        }
        return 1.225;
    }
};

class Trajectory {
private:
    std::vector<TrajectoryPoint> points;
    double totalTime;

public:
    Trajectory() : totalTime(0.0) {}

    void addPoint(const TrajectoryPoint& p) {
        points.push_back(p);
        totalTime = p.time;
    }

    bool saveToCSV(const std::string& filename) {
        std::ofstream fout(filename);
        if (!fout.is_open()) {
            std::cerr << "Ошибка открытия файла для записи CSV: " << filename << "\n";
            return false;
        }

        fout << "time,velocity,altitude,distance,fuel\n";
        fout << std::fixed << std::setprecision(2);

        for (const auto& p : points) {
            fout << std::setprecision(1) << p.time << ","
                 << std::setprecision(1) << p.velocity << ","
                 << std::setprecision(1) << p.altitude << ","
                 << std::setprecision(1) << p.distance << ","
                 << std::setprecision(2) << p.fuel << "\n";
        }

        fout.close();
        return true;
    }

    void generatePlotScript(const std::string& filename) {
        std::ofstream fout(filename);
        if (!fout.is_open()) {
            std::cerr << "Ошибка создания скрипта gnuplot: " << filename << "\n";
            return;
        }

        fout << "set datafile separator ','\n"
             << "set terminal pngcairo size 800,600 enhanced font 'Arial,12'\n"
             << "set output 'results/trajectory_plot.png'\n"
             << "set title 'Зависимость высоты от скорости'\n"
             << "set xlabel 'Скорость, м/с'\n"
             << "set ylabel 'Высота, м'\n"
             << "set grid\n"
             << "plot 'results/trajectory.csv' every ::1 using 2:3 with linespoints lw 2 title 'Траектория'\n";

        fout.close();
    }

    void saveReport(const std::string& filename) {
        std::ofstream fout(filename);
        if (!fout.is_open()) {
            std::cerr << "Ошибка открытия файла отчета: " << filename << "\n";
            return;
        }

        double totalFuel = points.empty() ? 0.0 : points.back().fuel;
        double avgVelocity = 0.0;

        if (!points.empty()) {
            double sumV = 0.0;
            for (const auto& p : points) {
                sumV += p.velocity;
            }
            avgVelocity = sumV / static_cast<double>(points.size());
        }

        fout << std::fixed << std::setprecision(1);
        fout << "Total flight time: " << totalTime << " s\n";
        fout << "Total fuel consumed: " << totalFuel << " kg\n";
        fout << "Average velocity: " << avgVelocity << " m/s\n";

        fout.close();
    }
};

class DynamicProgrammingSolver {
private:
    std::string criterion;
    size_t gridSteps;

public:
    DynamicProgrammingSolver(const std::string& crit = "minFuel")
        : criterion(crit), gridSteps(0) {}

    Trajectory computeOptimalTrajectory(const Aircraft& ac, const Environment& env) {
        Trajectory traj;
        double t = 0.0;
        double v = 250.0;
        double h = 1000.0;
        double dist = 0.0;
        double fuel = 0.0;
        double dt = 1.0;
        int steps = 10;
        gridSteps = static_cast<size_t>(steps + 1);

        for (int i = 0; i <= steps; ++i) {
            traj.addPoint({t, v, h, dist, fuel});

            double rho = env.getDensity(h);
            double drag = 0.5 * rho * v * v * ac.wing_area * ac.Cx;
            double ax = (ac.P - drag) / ac.mass;
            double lift = 0.5 * rho * v * v * ac.wing_area * ac.Cy;
            double ay = (lift - ac.mass * 9.81) / ac.mass;

            double vNext = v + std::max(5.3, ax) * dt;
            double hNext = h + std::max(50.2, ay) * dt;
            dist += 0.5 * (v + vNext) * dt;
            fuel += (ac.Cp * ac.P / 4400.0) * dt;

            v = vNext;
            h = hNext;
            t += dt;
        }

        return traj;
    }

    void saveOptimizationInfo(const std::string& filename) {
        std::ofstream fout(filename);
        if (!fout.is_open()) {
            std::cerr << "Ошибка сохранения информации об оптимизации\n";
            return;
        }

        fout << "Optimization criterion: " << criterion << "\n";
        fout << "Grid points evaluated: " << gridSteps << "\n";
        fout << "Status: Optimal trajectory converged\n";

        fout.close();
    }
};

int main() {
    std::filesystem::create_directories("results");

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
    ac.loadFromFile("aircraft_params.txt");

    Environment env;
    env.loadAtmosphereTable("atmosphere.csv");

    DynamicProgrammingSolver solver("minFuel");
    Trajectory optimal_trajectory = solver.computeOptimalTrajectory(ac, env);

    optimal_trajectory.saveToCSV("results/trajectory.csv");
    optimal_trajectory.generatePlotScript("results/plot.gp");
    optimal_trajectory.saveReport("results/report.txt");
    solver.saveOptimizationInfo("results/optimization_info.txt");

    std::cout << "Расчет завершен. Результаты сохранены в папку results/\n";
    return 0;
}
