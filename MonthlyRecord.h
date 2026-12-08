#ifndef MONTHLYRECORD_H
#define MONTHLYRECORD_H

#include <string>
#include "Diet.h"
using namespace std;



class MonthlyRecord
{
private:
    string month;
    double transportCO2;
    double foodCO2;
    double energyCO2;
    double flightCO2;
    double totalCO2;
    int dietIndex;          // Diet::Type value for this month, -1 = not recorded

public:
    MonthlyRecord()
    {
        transportCO2 = 0;
        foodCO2 = 0;
        energyCO2 = 0;
        flightCO2 = 0;
        totalCO2 = 0;
        dietIndex = -1;
    }

    // diet defaults to -1 so rows saved before diets were stored still load.
    MonthlyRecord(string m, double t, double f,
                  double e, double fl, int diet = -1)
    {
        month = m;
        transportCO2 = t;
        foodCO2 = f;
        energyCO2 = e;
        flightCO2 = fl;
        dietIndex = (diet >= 0 && diet < Diet::COUNT) ? diet : -1;

        totalCO2 = transportCO2 +
                   foodCO2 +
                   energyCO2 +
                   flightCO2;
    }

    string getMonth() const { return month; }
    double getTransport() const { return transportCO2; }
    double getFood() const { return foodCO2; }
    double getEnergy() const { return energyCO2; }
    double getFlight() const { return flightCO2; }
    double getTotal() const { return totalCO2; }

    bool hasDiet() const { return dietIndex >= 0; }
    int getDietIndex() const { return dietIndex; }
    string getDietName() const
    {
        if(dietIndex < 0)
            return "Not recorded";
        return Diet::fromChoice(dietIndex + 1).getName();
    }
};

#endif
