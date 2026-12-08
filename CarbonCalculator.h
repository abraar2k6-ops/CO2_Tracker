#ifndef CARBONCALCULATOR_H
#define CARBONCALCULATOR_H

#include "Diet.h"
#include "Transport_type.h"
#include "Energy.h"
#include "Flight.h"


#include <iostream>
#include <memory>
using namespace std;


class CarbonCalculator {
    private: 
        Diet diet;
        Transport transport;
        std::unique_ptr<Energy> energy;     //As energy uses a virtual function, this pointer has to be used.
        Flights flight;

        double monthly_total;

    public:
        // Diet has no default, so a CarbonCalculator needs one up front.
        explicit CarbonCalculator(const Diet& d)
            : diet(d), energy(nullptr), monthly_total(0) {}

};

#endif
