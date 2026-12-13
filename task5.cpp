#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <map>
#include <sstream>
#include <iomanip>

struct ValidationRule {
    double min;
    double max;
};

class DataValidator {
private:
    std::map<std::string, ValidationRule> rules;
    std::vector<std::string> reportLines;
    int totalChecks;
    int validChecks;

    std::string formatDouble(double value) const {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(1) << value;
        return oss.str();
    }

    bool checkValue(const std::string& ruleName, const std::string& label, const std::string& paramName, double value) {
        ++totalChecks;
        auto it = rules.find(ruleName);
        if (it == rules.end()) {
            ++validChecks;
            reportLines.push_back(label + ": ОК");
            return true;
        }

        double minVal = it->second.min;
        double maxVal = it->second.max;

        if (value > maxVal) {
            reportLines.push_back(label + ": ОШИБКА - " + paramName + " " + formatDouble(value) +
                                  " превышает максимум " + formatDouble(maxVal));
            return false;
        }
        if (value < minVal) {
            reportLines.push_back(label + ": ОШИБКА - " + paramName + " " + formatDouble(value) +
                                  " меньше минимума " + formatDouble(minVal));
            return false;
        }

        ++validChecks;
        reportLines.push_back(label + ": ОК");
        return true;
    }

public:
    DataValidator() : totalChecks(0), validChecks(0) {}

    void addValidationRule(const std::string& field, double min, double max) {
        rules[field] = {min, max};
    }

    bool validateCoordinates(double x, double y, double z) {
        ++totalChecks;
        bool isValid = true;
        std::string errorMsg;

        auto checkAxis = [&](const std::string& ruleKey, const std::string& axisName, double val) {
            auto it = rules.find(ruleKey);
            if (it != rules.end()) {
                if (val > it->second.max) {
                    isValid = false;
                    errorMsg = "Координаты: ОШИБКА - " + axisName + " " + formatDouble(val) +
                               " превышает максимум " + formatDouble(it->second.max);
                } else if (val < it->second.min) {
                    isValid = false;
                    errorMsg = "Координаты: ОШИБКА - " + axisName + " " + formatDouble(val) +
                               " меньше минимума " + formatDouble(it->second.min);
                }
            }
        };

        checkAxis("x", "координата X", x);
        if (isValid) checkAxis("y", "координата Y", y);
        if (isValid) checkAxis("z", "высота", z);

        if (isValid) {
            ++validChecks;
            reportLines.push_back("Координаты: ОК");
        } else {
            reportLines.push_back(errorMsg);
        }

        return isValid;
    }

    bool validateSpeed(double speed) {
        return checkValue("speed", "Скорость", "скорость", speed);
    }

    bool validateAcceleration(double acceleration) {
        return checkValue("acceleration", "Ускорение", "ускорение", acceleration);
    }

    double getValidationScore() {
        if (totalChecks == 0) return 100.0;
        return (static_cast<double>(validChecks) / totalChecks) * 100.0;
    }

    void generateValidationReport() {
        std::ofstream fout("validation_report.txt");
        if (!fout.is_open()) {
            std::cerr << "Ошибка открытия файла для записи отчета\n";
            return;
        }

        fout << "Отчет валидации:\n";
        for (const auto& line : reportLines) {
            fout << line << "\n";
        }
        fout << "Общий результат: " << std::fixed << std::setprecision(0)
             << getValidationScore() << "% данных валидны\n";

        fout.close();
    }
};

int main() {
    DataValidator validator;

    validator.addValidationRule("x", -10000.0, 10000.0);
    validator.addValidationRule("y", -10000.0, 10000.0);
    validator.addValidationRule("z", 0.0, 5000.0);
    validator.addValidationRule("speed", 0.0, 300.0);
    validator.addValidationRule("acceleration", -20.0, 20.0);

    validator.validateCoordinates(5000.5, 3000.2, 10000.0);
    validator.validateSpeed(350.0);
    validator.validateAcceleration(25.0);

    validator.generateValidationReport();

    std::cout << "Отчет успешно сформирован в validation_report.txt\n";
    return 0;
}
