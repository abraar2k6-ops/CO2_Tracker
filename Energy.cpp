
#include "Energy.h"

Electricity::Electricity() {
    electotal = 0;
    kWh = 0;
    gridEF = 0.22;
}
void Electricity::calculate() {

    cout << "\nEnter your monthly electricity usage "
         << "from the grid (kWh): ";

    cin >> kWh;

    electotal = kWh * gridEF;
}
void Electricity::display() {
    cout << "Electricity emissions: "
         << electotal << " kg CO2.\n";
}
double Electricity::getTotal() {
    return electotal;
}
Gas::Gas(double emissionFactor) {
    gastotal = 0;
    kWh = 0;
    gasEF = emissionFactor;
}
void Gas::calculate() {
    cout << "\nEnter your monthly household gas usage (kWh): ";
    cin >> kWh;

    gastotal = kWh * gasEF;
}
void Gas::display() {
    cout << "Gas emissions: "
         << gastotal << " kg CO2.\n";
}
double Gas::getTotal() {
    return gastotal;
}

Solar::Solar() {
    solartotal = 0;
}
void Solar::calculate() {
    cout << "\nYour household uses solar energy.\n";

    // Operational emissions set to zero
    solartotal = 0;
}
void Solar::display() {
    cout << "Solar operational emissions: "
         << solartotal << " kg CO2.\n";
}
double Solar::getTotal() {
    return solartotal;
}
