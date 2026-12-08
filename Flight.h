#ifndef FLIGHTS_H
#define FLIGHTS_H

class Flights
{
private:
    int flights;
    double totalHours;

public:
    void input();
    double calculateCO2();
};

#endif