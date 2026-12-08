#include "Diet.h"
#include <stdexcept>

// Approximate kg CO2e per person per day for each diet type
// meat-eaters, fish-eaters, vegetarians and vegans in the UK", Climatic Change.
// TODO (team): confirm the figures and cite the source in the report.
const double Diet::KG_PER_DAY[Diet::COUNT] = {
    7.19,   // HIGH_MEAT   (100+ g meat/day)
    5.63,   // MEDIUM_MEAT (50-99 g meat/day)
    4.67,   // LOW_MEAT    (<50 g meat/day)
    3.91,   // PESCATARIAN
    3.81,   // VEGETARIAN
    2.89    // VEGAN
};

const char* Diet::NAMES[Diet::COUNT] = {
    "High meat eater",
    "Medium meat eater",
    "Low meat eater",
    "Pescatarian",
    "Vegetarian",
    "Vegan"
};

Diet::Diet(Type type) : type_(type) {
    if (type < 0 || type >= COUNT) {
        throw std::invalid_argument("Invalid diet type");
    }
}

std::vector<std::string> Diet::getOptions() {
    std::vector<std::string> options;
    for (int i = 0; i < COUNT; ++i) {
        options.push_back(NAMES[i]);
    }
    return options;
}

Diet Diet::fromChoice(int choice) {
    if (choice < 1 || choice > COUNT) {
        throw std::out_of_range("Diet choice must be between 1 and "
                                + std::to_string(static_cast<int>(COUNT)));
    }
    return Diet(static_cast<Type>(choice - 1));
}

Diet::Type Diet::getType() const { return type_; }

std::string Diet::getName() const { return NAMES[type_]; }

double Diet::getCO2PerDay() const { return KG_PER_DAY[type_]; }

void Diet::setType(Type type) {
    if (type < 0 || type >= COUNT) {
        throw std::invalid_argument("Invalid diet type");
    }
    type_ = type;
}

double Diet::getAnnualCO2(int days) const {
    if (days <= 0) {
        throw std::invalid_argument("Number of days must be positive");
    }
    return KG_PER_DAY[type_] * days;
}

double Diet::getMonthlyCO2(int month, int year) const {
    return KG_PER_DAY[type_] * daysInMonth(month, year);
}

int Diet::daysInMonth(int month, int year) {
    if (month < 1 || month > 12) {
        throw std::out_of_range("Month must be between 1 and 12");
    }
    static const int days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    bool leap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
    if (month == 2 && leap) {
        return 29;
    }
    return days[month - 1];
}

std::string Diet::toFileString() const {
    return std::to_string(static_cast<int>(type_));
}

Diet Diet::fromFileString(const std::string& text) {
    try {
        int value = std::stoi(text);
        if (value < 0 || value >= COUNT) {
            throw std::invalid_argument("Diet value out of range in file");
        }
        return Diet(static_cast<Type>(value));
    } catch (const std::out_of_range&) {
        throw std::invalid_argument("Diet value in file is too large");
    }
}