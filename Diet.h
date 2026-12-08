#ifndef DIET_H
#define DIET_H

#include <string>
#include <vector>

// Diet.h
// Calculates the CO2 emissions linked to a person's diet.
// This class only does logic (no cin/cout) so the display code
// can be written separately in the presentation layer.

class Diet {
public:
    // The order here matches the menu order (choice 1 = HIGH_MEAT, etc.)
    enum Type {
        HIGH_MEAT,
        MEDIUM_MEAT,
        LOW_MEAT,
        PESCATARIAN,
        VEGETARIAN,
        VEGAN,
        COUNT            // always last: number of diet types
    };

    // Constructors
    // No default constructor on purpose: a diet is never assumed,
    // it always has to be chosen explicitly.
    explicit Diet(Type type);

    // Menu helpers
    static std::vector<std::string> getOptions();   // names for the menu
    static Diet fromChoice(int choice);              // choice is 1..COUNT

    // Getters / setter
    Type        getType() const;
    std::string getName() const;
    double      getCO2PerDay() const;                // kg CO2 per day
    void        setType(Type type);

    // Calculations
    double getAnnualCO2(int days = 365) const;       // kg CO2 over 'days' days
    double getMonthlyCO2(int month, int year) const; // uses real days in month

    // File storage (persistence layer)
    std::string toFileString() const;                // e.g. "4"
    static Diet fromFileString(const std::string& text);

private:
    Type type_;

    static const double KG_PER_DAY[COUNT];
    static const char*  NAMES[COUNT];

    static int daysInMonth(int month, int year);
};

#endif