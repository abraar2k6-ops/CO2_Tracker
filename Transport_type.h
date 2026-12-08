#ifndef TRANSPORT_TYPE_H
#define TRANSPORT_TYPE_H
    
#include <iostream>
#include <string>
using namespace std;

class Transport {
private:
    double car_petrol_km;
    double car_diesel_km;
    double car_EV_km;
    double carKm;
    double busKm;
    double trainKm;
    double bicycleKm;
    double walkingKm;

    const int car_petrol;
    const int car_diesel;
    const int car_EV;
    const int bus;
    const int train;
    const int walk;

    double carEmissions;
    double busEmissions;
    double trainEmissions;

public:
    // Constructor
    Transport()
        : car_petrol_km(0), car_diesel_km(0), car_EV_km(0), carKm(0),
          busKm(0), trainKm(0), bicycleKm(0), walkingKm(0),
          car_petrol(0.185), car_diesel(0.165), car_EV(0.65), bus(0.90), train(0.30), walk(0),
          carEmissions(0), busEmissions(0.90), trainEmissions(0.30)
    {
    }

    // Get weekly travel distances
    void getTransport();

    // Calculate total carbon footprint
    double calculateFootprint();

    // Display results
    void displayFootprint();

};

#endif