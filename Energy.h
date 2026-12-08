
#ifndef ENERGY_H
#define ENERGY_H

#include <iostream>
#include<string>
using namespace std;

// Parent class
class Energy {
public:
    virtual void calculate() = 0;
    virtual void display() = 0;

    // Returns the total emissions
    virtual double getTotal() = 0;

    virtual ~Energy() {}
};


// Electricity child class
class Electricity : public Energy {
private:
    double electotal, kWh, gridEF;

public:
    Electricity();

    void calculate() override;
    void display() override;
    double getTotal() override;
};


// Gas child class
class Gas : public Energy {
private:
    double gastotal, kWh, gasEF;

public:
    Gas(double emissionFactor);

    void calculate() override;
    void display() override;
    double getTotal() override;
};


// Solar child class
class Solar : public Energy {
private:
    double solartotal;

public:
    Solar();

    void calculate() override;
    void display() override;
    double getTotal() override;
};

#endif
