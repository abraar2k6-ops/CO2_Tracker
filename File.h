#ifndef CARBONTRACKER_H
#define CARBONTRACKER_H

#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <iomanip>
#include <string>
#include <memory>
#include <limits>

#include "MonthlyRecord.h"
#include "UserProfile.h"
#include "Transport_type.h"
#include "Diet.h"
#include "Energy.h"
#include "Flight.h"

using namespace std;

// carbon_data.csv format, one row per month:
//   Month,Transport,Food,Energy,Flight,Diet
// Diet is the Diet::Type number used that month (-1 = not recorded).
// Older files without the Diet column still load.

class CarbonTracker
{
private:
    vector<MonthlyRecord> records;
    UserProfile profile;
    string recordsFile;

    static string recordsFileForUser(const string& username)
    {
        return username.empty()
            ? "carbon_data.csv"
            : "carbon_data_" + username + ".csv";
    }

    string monthNames[12] =
    {
        "January","February","March",
        "April","May","June",
        "July","August","September",
        "October","November","December"
    };

    // Asks which diet applies this month. Nothing is assumed: if the
    // profile has no diet yet the user must pick one, and a changed diet
    // is saved back to the profile.
    Diet chooseDiet()
    {
        if(profile.hasDiet())
        {
            cout << "\nDiet on record: " << profile.getDietType() << "\n";
            cout << "Same diet this month? (y/n): ";

            string answer;
            cin >> answer;

            if(answer == "y" || answer == "Y" ||
               answer == "yes" || answer == "Yes")
                return profile.getDiet();
        }
        else
        {
            cout << "\nNo diet is saved in your profile yet.\n";
        }

        Diet chosen = UserProfile::askDiet();
        profile.setDiet(chosen);
        profile.saveProfile();
        return chosen;
    }

public:
    explicit CarbonTracker(const string& username = "")
        : profile(UserProfile::filePathForUser(username)),
          recordsFile(recordsFileForUser(username))
    {
    }

    void loadRecords()
    {
        records.clear();    // loading twice must not duplicate months

        ifstream file(recordsFile);

        if(!file)
            return;

        string line;
        getline(file,line);     // header

        while(getline(file,line))
        {
            if(!line.empty() && line.back() == '\r')
                line.pop_back();

            if(line.empty())
                continue;

            try
            {
                stringstream ss(line);

                string month;
                string temp;

                getline(ss,month,',');

                getline(ss,temp,',');
                double transport = stod(temp);

                getline(ss,temp,',');
                double food = stod(temp);

                getline(ss,temp,',');
                double elec = stod(temp);

                getline(ss,temp,',');
                double flight = stod(temp);

                int dietIndex = -1;     // older rows have no diet column
                if(getline(ss,temp,',') && !temp.empty())
                    dietIndex = stoi(temp);

                records.push_back(
                    MonthlyRecord(
                        month,
                        transport,
                        food,
                        elec,
                        flight,
                        dietIndex
                    )
                );
            }
            catch(const logic_error&)
            {
                cout << "Skipping unreadable row in " << recordsFile << ": "
                     << line << "\n";
            }
        }

        file.close();
    }

    void saveRecords()
    {
        ofstream file(recordsFile);

        file << setprecision(10);
        file << "Month,Transport,Food,Energy,Flight,Diet\n";

        for(size_t i=0;i<records.size();i++)
        {
            file << records[i].getMonth() << ","
                 << records[i].getTransport() << ","
                 << records[i].getFood() << ","
                 << records[i].getEnergy() << ","
                 << records[i].getFlight() << ","
                 << records[i].getDietIndex()
                 << "\n";
        }

        file.close();
    }

    // The month after the last saved one (or the profile's start month
    // if nothing is saved yet), so editing the profile can't shift it.
    string nextMonth()
    {
        int monthIndex = profile.getStartMonth() - 1;

        if(!records.empty())
        {
            for(int i = 0; i < 12; i++)
            {
                if(monthNames[i] == records.back().getMonth())
                    monthIndex = i + 1;
            }
        }

        monthIndex = ((monthIndex % 12) + 12) % 12;

        return monthNames[monthIndex];
    }

    void setup()
    {
        if(profile.profileExists())
            profile.loadProfile();
        else
            profile.createProfile();

        loadRecords();
    }

    // Change household size, diet, target or start month at any time.
    // Call after setup().
    void editProfile()
    {
        profile.editProfile();
    }

    void enterMonth()
    {
        if(records.size() >= 12)
        {
            cout << "\nAll 12 months already entered.\n";
            annualReport();
            return;
        }

        string month = nextMonth();

        cout << "\nEntering data for "
             << month << "\n";

        Transport transportCalculator;
        transportCalculator.getTransport();
        double transport =
            transportCalculator.calculateFootprint();

        Diet diet = chooseDiet();
        double food = diet.getCO2PerDay() * 30.437;

        double energy = 0;
        while(true)
        {
            cout << "\nAdd an energy source (0 = done, 1 = electricity, "
                 << "2 = gas, 3 = solar): ";

            int choice;
            if(!(cin >> choice))
            {
                if(cin.eof())
                    return;

                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cout << "Please enter a number from 0 to 3.\n";
                continue;
            }

            if(choice == 0)
                break;

            unique_ptr<Energy> source;
            switch(choice)
            {
                case 1:
                    source = make_unique<Electricity>();
                    break;
                case 2:
                    source = make_unique<Gas>(0.18);
                    break;
                case 3:
                    source = make_unique<Solar>();
                    break;
                default:
                    cout << "Invalid choice. Choose 0-3.\n";
                    continue;
            }

            source->calculate();
            source->display();
            energy += source->getTotal();
        }

        Flights flightCalculator;
        flightCalculator.input();
        double flights = flightCalculator.calculateCO2();
        cout << "Flight emissions: " << flights << " kg CO2e\n";

        MonthlyRecord record(
            month,
            transport,
            food,
            energy,
            flights,
            diet.getType()
        );

        records.push_back(record);

        saveRecords();

        displayMonthlyReport(record);

        if(records.size()==12)
            annualReport();
    }

    // One row per saved month, including the diet used.
    void showHistory()
    {
        if(records.empty())
        {
            cout << "\nNo months saved yet.\n";
            return;
        }

        cout << "\nMONTH BY MONTH\n";
        cout << fixed << setprecision(2);

        cout << left  << setw(11) << "Month"
             << setw(20) << "Diet"
             << right << setw(11) << "Transport"
             << setw(10) << "Food"
             << setw(13) << "Energy"
             << setw(10) << "Flights"
             << setw(10) << "Total"
             << "\n";

        for(size_t i = 0; i < records.size(); i++)
        {
            cout << left  << setw(11) << records[i].getMonth()
                 << setw(20) << records[i].getDietName()
                 << right << setw(11) << records[i].getTransport()
                 << setw(10) << records[i].getFood()
                 << setw(13) << records[i].getEnergy()
                 << setw(10) << records[i].getFlight()
                 << setw(10) << records[i].getTotal()
                 << "\n";
        }

        cout << left;
    }

    void displayMonthlyReport(const MonthlyRecord& record)
    {
        if(records.empty())
        {
            cout << "\nNo months saved yet.\n";
            return;
        }

        double cumulative = 0;

        for(size_t i = 0; i < records.size(); i++)
            cumulative += records[i].getTotal();

        double prediction =
            (cumulative / records.size()) * 12;

        cout << fixed << setprecision(2);

        cout << "\nMONTHLY REPORT\n";
        cout << "Month: " << record.getMonth() << "\n";
        cout << "Diet: " << record.getDietName() << "\n";
        cout << "Total CO2e: "
             << record.getTotal()
             << " kg\n";

        cout << "Predicted annual CO2e: "
             << prediction
             << " kg\n";

        double diff =
            prediction -
            profile.getAnnualTarget();

        if(diff > 0)
        {
            cout << "Above target by "
                 << diff
                 << " kg\n";
        }
        else
        {
            cout << "Below target by "
                 << -diff
                 << " kg\n";
        }
    }

    void annualReport()
    {
        if(records.empty())
        {
            cout << "\nNo months saved yet.\n";
            return;
        }

        double transport=0;
        double food=0;
        double energy=0;
        double flight=0;
        double total=0;

        double highest=-1;
        double lowest=1000000000;

        string highestMonth;
        string lowestMonth;

        for(size_t i=0;i<records.size();i++)
        {
            transport += records[i].getTransport();
            food += records[i].getFood();
            energy += records[i].getEnergy();
            flight += records[i].getFlight();
            total += records[i].getTotal();

            if(records[i].getTotal() > highest)
            {
                highest = records[i].getTotal();
                highestMonth = records[i].getMonth();
            }

            if(records[i].getTotal() < lowest)
            {
                lowest = records[i].getTotal();
                lowestMonth = records[i].getMonth();
            }
        }

        showHistory();

        // Avoid dividing by zero if every month came to 0 kg
        double share = (total > 0) ? 100.0 / total : 0;

        cout << "\n\nANNUAL REPORT\n";


        cout << fixed << setprecision(2);

        cout << "Annual total: "
             << total
             << " kg CO2e\n";

        cout << "Annual average: "
             << total/records.size()
             << " kg CO2e\n";

        cout << "\nBreakdown\n";

        cout << "Transport: "
             << transport
             << " kg ("
             << transport*share
             << "%)\n";

        cout << "Food: "
             << food
             << " kg ("
             << food*share
             << "%)\n";

            cout << "Energy: "
                 << energy
             << " kg ("
                 << energy*share
             << "%)\n";

        cout << "Flights: "
             << flight
             << " kg ("
             << flight*share
             << "%)\n";

        cout << "\nHighest month: "
             << highestMonth
             << " ("
             << highest
             << " kg)\n";

        cout << "Lowest month: "
             << lowestMonth
             << " ("
             << lowest
             << " kg)\n";

        if(total > profile.getAnnualTarget())
        {
            cout << "\nTarget exceeded by "
                 << total - profile.getAnnualTarget()
                 << " kg CO2e\n";
        }
        else
        {
            cout << "\nTarget met with "
                 << profile.getAnnualTarget() - total
                 << " kg CO2e spare\n";
        }
    }
};

#endif
