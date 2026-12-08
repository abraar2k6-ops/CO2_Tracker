#ifndef USERPROFILE_H
#define USERPROFILE_H

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "Diet.h"

using namespace std;

// File format (user_profile.csv), one line:
//   householdSize,dietIndex,annualTarget,startMonth
// dietIndex is the Diet::Type number (0-5), or -1 if no diet has been chosen.
// Old files that say "vegan" or "vegetarian" are still read. The old "meat"
// label does not say how much meat, so it loads as "not chosen" and the
// user is asked the next time a diet is needed.

class UserProfile
{
private:
    int householdSize;
    int dietIndex;          // -1 = not chosen yet
    double annualTarget;
    int startMonth;
    string filePath;

    static int askInt(const string& prompt, int lo, int hi)
    {
        int value;
        while(true)
        {
            cout << prompt;
            if(cin >> value && value >= lo && value <= hi)
                return value;
            if(cin.eof())
                throw runtime_error("Input closed");
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Please enter a whole number from "
                 << lo << " to " << hi << ".\n";
        }
    }

    static double askTarget(const string& prompt)
    {
        double value;
        while(true)
        {
            cout << prompt;
            if(cin >> value && value >= 0)
                return value;
            if(cin.eof())
                throw runtime_error("Input closed");
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Please enter a number of 0 or more.\n";
        }
    }

    static int parseDiet(string text)
    {
        if(text.empty())
            return -1;

        bool digits = true;
        for(size_t i = 0; i < text.size(); i++)
            if(!isdigit(static_cast<unsigned char>(text[i])))
                digits = false;

        if(digits)
        {
            int value = stoi(text);
            return (value < Diet::COUNT) ? value : -1;
        }

        transform(text.begin(), text.end(), text.begin(),
                  [](unsigned char c){ return static_cast<char>(tolower(c)); });

        if(text == "vegan")
            return Diet::VEGAN;
        if(text == "vegetarian")
            return Diet::VEGETARIAN;
        return -1;      // old "meat" label, or anything else unknown
    }

public:
    explicit UserProfile(const string& path = "user_profile.csv")
        : filePath(path)
    {
        householdSize = 1;
        dietIndex = -1;
        annualTarget = 0;
        startMonth = 1;
    }

    static string filePathForUser(const string& username)
    {
        return username.empty()
            ? "user_profile.csv"
            : "user_profile_" + username + ".csv";
    }

    // Shows the diet menu and returns the chosen diet.
    static Diet askDiet()
    {
        vector<string> options = Diet::getOptions();
        cout << "Diet type:\n";
        for(size_t i = 0; i < options.size(); i++)
            cout << "  " << (i + 1) << ". " << options[i] << "\n";

        int choice = askInt("Choose (1-" + to_string(options.size()) + "): ",
                            1, static_cast<int>(options.size()));
        return Diet::fromChoice(choice);
    }

    bool profileExists()
    {
        ifstream file(filePath);
        return file.good();
    }

    void createProfile()
    {
        cout << "FIRST TIME SETUP\n";

        startMonth = askInt("Current month (1-12): ", 1, 12);
        householdSize = askInt("People in household: ", 1, 1000);
        dietIndex = askDiet().getType();
        annualTarget = askTarget("Annual CO2 target (kg): ");

        saveProfile();
    }

    // Lets the user change any profile value, saving after each change.
    void editProfile()
    {
        while(true)
        {
            cout << "\nPROFILE\n"
                 << "1. People in household: " << householdSize << "\n"
                 << "2. Diet: " << getDietType() << "\n"
                 << "3. Annual CO2 target: " << annualTarget << " kg\n"
                 << "4. Start month: " << startMonth << "\n"
                 << "0. Done\n";

            int choice = askInt("Change which (0-4): ", 0, 4);

            if(choice == 0)
                return;
            else if(choice == 1)
                householdSize = askInt("People in household: ", 1, 1000);
            else if(choice == 2)
                dietIndex = askDiet().getType();
            else if(choice == 3)
                annualTarget = askTarget("Annual CO2 target (kg): ");
            else
                startMonth = askInt("Start month (1-12): ", 1, 12);

            saveProfile();
            cout << "Profile saved.\n";
        }
    }

    void saveProfile()
    {
        ofstream file(filePath);

        file << setprecision(10)
             << householdSize << ","
             << dietIndex << ","
             << annualTarget << ","
             << startMonth << "\n";

        file.close();
    }

    void loadProfile()
    {
        ifstream file(filePath);

        string line;
        getline(file, line);
        if(!line.empty() && line.back() == '\r')
            line.pop_back();

        stringstream ss(line);
        string value;

        try
        {
            getline(ss, value, ',');
            householdSize = stoi(value);

            getline(ss, value, ',');
            dietIndex = parseDiet(value);

            getline(ss, value, ',');
            annualTarget = stod(value);

            getline(ss, value, ',');
            startMonth = stoi(value);
        }
        catch(const logic_error&)
        {
            throw runtime_error(filePath + " is not in the expected format");
        }

        file.close();
    }

    int getHouseholdSize() const
    {
        return householdSize;
    }

    bool hasDiet() const
    {
        return dietIndex >= 0;
    }

    int getDietIndex() const
    {
        return dietIndex;
    }

    // The diet's menu name, or "Not set" if none has been chosen.
    string getDietType() const
    {
        if(dietIndex < 0)
            return "Not set";
        return Diet::fromChoice(dietIndex + 1).getName();
    }

    // Throws if no diet has been chosen, so nothing is silently assumed.
    Diet getDiet() const
    {
        if(dietIndex < 0)
            throw logic_error("No diet has been chosen in the profile");
        return Diet(static_cast<Diet::Type>(dietIndex));
    }

    double getAnnualTarget() const
    {
        return annualTarget;
    }

    int getStartMonth() const
    {
        return startMonth;
    }

    void setDiet(const Diet& diet)
    {
        dietIndex = diet.getType();
    }

    void setHouseholdSize(int size)
    {
        if(size < 1)
            throw invalid_argument("Household size must be at least 1");
        householdSize = size;
    }

    void setAnnualTarget(double target)
    {
        if(target < 0)
            throw invalid_argument("Target cannot be negative");
        annualTarget = target;
    }

    void setStartMonth(int month)
    {
        if(month < 1 || month > 12)
            throw out_of_range("Month must be between 1 and 12");
        startMonth = month;
    }
};

#endif
