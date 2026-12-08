#include "Transport_type.h"
#include <iostream>

void Transport::getTransport()
    {
        cout << "Enter how many kilometres you travelled "
             << "in one week using each type of transport.\n\n";

        cout << "Petrol car (km): ";
        cin >> car_petrol_km;

        cout << "Diesel car (km): ";
        cin >> car_diesel_km;

        cout << "Electric car (km): ";
        cin >> car_EV_km;

        cout << "Bus (km): ";
        cin >> busKm;

        cout << "Train (km): ";
        cin >> trainKm;

        cout << "Bicycle (km): ";
        cin >> bicycleKm;

        cout << "Walking (km): ";
        cin >> walkingKm;
    }

    // Calculate total carbon footprint
    double Transport::calculateFootprint()
    {
        double total;

        total = (car_petrol_km * car_petrol) +
                (car_diesel_km * car_diesel) +
                (car_EV_km * car_EV) +
                (busKm * busEmissions) +
                (trainKm * trainEmissions);

        return total;
    }

    // Display results
    void Transport::displayFootprint()
    {
        cout << "\n--- Weekly Carbon Footprint ---\n";

        cout << "Car: " << carKm << " km\n";
        cout << "Bus: " << busKm << " km\n";
        cout << "Train: " << trainKm << " km\n";
        cout << "Bicycle: " << bicycleKm << " km\n";
        cout << "Walking: " << walkingKm << " km\n";

        cout << "\nTotal CO2 emissions: "
             << calculateFootprint()
             << " grams per week\n";

        if (calculateFootprint() >= 10000)
        {
            cout << "Your weekly carbon footprint is high.\n";
        }
        else if (calculateFootprint() > 0)
        {
            cout << "Your weekly carbon footprint is moderate.\n";
        }
        else
        {
            cout << "You have no direct transport emissions!\n";
        }
    
    }
