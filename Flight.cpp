#include "Flight.h"
#include <iostream>

using namespace std;

void Flights::input()
{
    cout << "\nNumber of flights this month: ";
    cin >> flights;

    totalHours = 0;

    for(int i = 1; i <= flights; i++)
    {
        double hours;

        cout << "Hours for flight "
             << i
             << ": ";

        cin >> hours;

        totalHours += hours;
    }
}

double Flights::calculateCO2()
{
    return totalHours * 200;
}