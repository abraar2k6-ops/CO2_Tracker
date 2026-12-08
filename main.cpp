// main.cpp
// Demo driver that exercises every public feature of the carbon tracker code.
//
// Build:
//   g++ -std=c++17 -Wall -o carbon main.cpp Diet.cpp Energy.cpp Flight.cpp Transport.cpp UserManager.cpp User/User.cpp -lbcrypt
//
// Account data is stored in users.csv. Each account gets separate profile and
// carbon-data CSV files in the current working directory.

#include <functional>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "CarbonCalculator.h"   // has no public interface yet (see notes), included so it is compiled
#include "Diet.h"
#include "Energy.h"
#include "File.h"               // CarbonTracker
#include "Flight.h"
#include "MonthlyRecord.h"
#include "Transport_type.h"
#include "UserManager.h"
#include "UserProfile.h"

// ---------- helpers ----------

// Reads an int, re-prompting on bad input.
static int readInt(const std::string& prompt)
{
    int value;
    while (true)
    {
        std::cout << prompt;
        if (std::cin >> value)
            return value;
        if (std::cin.eof())
            throw std::runtime_error("Input closed");
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Please enter a whole number.\n";
    }
}

// The classes read with a bare cin >>, so a typo puts cin into a fail state.
// Call this after each interactive demo so the menu keeps working.
static void resetInput()
{
    if (std::cin.eof())
        return;
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

// Runs fn and prints the exception message if one is thrown.
static void expectError(const std::string& label, const std::function<void()>& fn)
{
    try
    {
        fn();
        std::cout << "  " << label << ": no error (unexpected)\n";
    }
    catch (const std::exception& e)
    {
        std::cout << "  " << label << " -> " << e.what() << "\n";
    }
}

static void heading(const std::string& title)
{
    std::cout << "\n==================== " << title << " ====================\n";
}

// ---------- Diet (no input needed) ----------

static void demoDiet()
{
    heading("Diet");

    // getOptions (static)
    std::cout << "Menu options:\n";
    std::vector<std::string> options = Diet::getOptions();
    for (size_t i = 0; i < options.size(); ++i)
        std::cout << "  " << (i + 1) << ". " << options[i] << "\n";

    // No default constructor: a diet has to be chosen explicitly
    Diet d = Diet::fromChoice(2);
    std::cout << "\nStarting diet: " << d.getName()
              << " (type " << d.getType() << "), "
              << d.getCO2PerDay() << " kg CO2/day\n";

    // fromChoice (static) for every menu entry, plus explicit constructor
    std::cout << "\nAll diets via fromChoice():\n";
    for (int choice = 1; choice <= Diet::COUNT; ++choice)
    {
        Diet c = Diet::fromChoice(choice);
        std::cout << "  " << choice << ": " << c.getName() << " = "
                  << c.getCO2PerDay() << " kg/day, file string \""
                  << c.toFileString() << "\"\n";
    }
    Diet explicitDiet(Diet::PESCATARIAN);
    std::cout << "Explicit constructor: " << explicitDiet.getName() << "\n";

    // setter
    d.setType(Diet::VEGAN);
    std::cout << "\nAfter setType(VEGAN): " << d.getName() << "\n";

    // Calculations
    std::cout << "Annual (default 365 days): " << d.getAnnualCO2() << " kg\n";
    std::cout << "Over 180 days:             " << d.getAnnualCO2(180) << " kg\n";
    std::cout << "February 2024 (leap):      " << d.getMonthlyCO2(2, 2024) << " kg\n";
    std::cout << "February 2025:             " << d.getMonthlyCO2(2, 2025) << " kg\n";
    std::cout << "February 1900 (not leap):  " << d.getMonthlyCO2(2, 1900) << " kg\n";
    std::cout << "February 2000 (leap):      " << d.getMonthlyCO2(2, 2000) << " kg\n";

    // File round trip
    std::string saved = d.toFileString();
    Diet loaded = Diet::fromFileString(saved);
    std::cout << "\nFile round trip: \"" << saved << "\" -> " << loaded.getName() << "\n";

    // Error handling
    std::cout << "\nError handling:\n";
    expectError("fromChoice(0)",          [] { Diet::fromChoice(0); });
    expectError("fromChoice(COUNT + 1)",  [] { Diet::fromChoice(Diet::COUNT + 1); });
    expectError("Diet(COUNT)",            [] { Diet bad(Diet::COUNT); });
    expectError("setType(COUNT)",         [] { Diet x(Diet::VEGAN); x.setType(Diet::COUNT); });
    expectError("getAnnualCO2(0)",        [] { Diet x(Diet::VEGAN); x.getAnnualCO2(0); });
    expectError("getMonthlyCO2(13, 2025)",[] { Diet x(Diet::VEGAN); x.getMonthlyCO2(13, 2025); });
    expectError("fromFileString(\"99\")", [] { Diet::fromFileString("99"); });
    expectError("fromFileString(\"abc\")",[] { Diet::fromFileString("abc"); });
    expectError("fromFileString(huge)",  [] { Diet::fromFileString("99999999999999"); });
}

// ---------- MonthlyRecord (no input needed) ----------

static void demoMonthlyRecord()
{
    heading("MonthlyRecord");

    MonthlyRecord empty;   // default constructor: all zeros, empty month name
    std::cout << "Default record total: " << empty.getTotal() << " kg\n";

    MonthlyRecord rec("January", 120.5, 210.0, 85.25, 400.0, Diet::VEGETARIAN);
    std::cout << "Month:       " << rec.getMonth() << "\n"
              << "Diet:        " << rec.getDietName() << "\n"
              << "Transport:   " << rec.getTransport() << " kg\n"
              << "Food:        " << rec.getFood() << " kg\n"
              << "Energy:      " << rec.getEnergy() << " kg\n"
              << "Flight:      " << rec.getFlight() << " kg\n"
              << "Total:       " << rec.getTotal() << " kg\n";

    // Rows saved before diets were stored have no diet
    MonthlyRecord legacy("January", 10, 20, 30, 0);
    std::cout << "Old-style record diet: " << legacy.getDietName()
              << " (hasDiet: " << std::boolalpha << legacy.hasDiet() << ")\n";
}

// ---------- Transport (interactive) ----------

static void demoTransport()
{
    heading("Transport");

    Transport t;
    t.getTransport();                       // prompts for weekly km per mode
    double grams = t.calculateFootprint();
    std::cout << "\ncalculateFootprint(): " << grams << " g CO2 per week\n";
    t.displayFootprint();                   // formatted summary
    resetInput();
}

// ---------- Energy (interactive, polymorphism) ----------

static void demoEnergy()
{
    heading("Energy");

    // Energy is abstract, so use it through base-class pointers.
    std::vector<std::unique_ptr<Energy>> sources;
    sources.push_back(std::make_unique<Electricity>());
    sources.push_back(std::make_unique<Gas>(0.18));   // 0.18 kg CO2e/kWh: my assumed gas factor
    sources.push_back(std::make_unique<Solar>());

    double total = 0;
    for (auto& source : sources)
    {
        source->calculate();    // prompts (except Solar)
        source->display();
        total += source->getTotal();
    }
    std::cout << "\nCombined energy emissions: " << total << " kg CO2\n";
    resetInput();
}

// ---------- Flights (interactive) ----------

static void demoFlights()
{
    heading("Flights");

    Flights f;
    f.input();                              // number of flights, then hours for each
    std::cout << "\nFlight emissions: " << f.calculateCO2() << " kg CO2\n";
    resetInput();
}

// ---------- UserProfile (interactive on first run) ----------

static void demoProfile(const std::string& username)
{
    heading("UserProfile");

    UserProfile p(UserProfile::filePathForUser(username));
    if (p.profileExists())
    {
        std::cout << "Found profile for " << username << ", loading it.\n";
        p.loadProfile();
    }
    else
    {
        std::cout << "No profile yet, creating one.\n";
        p.createProfile();                  // also calls saveProfile()
    }

    std::cout << "\nHousehold size: " << p.getHouseholdSize() << "\n"
              << "Diet type:      " << p.getDietType()
              << " (chosen: " << std::boolalpha << p.hasDiet() << ")\n"
              << "Annual target:  " << p.getAnnualTarget() << " kg\n"
              << "Start month:    " << p.getStartMonth() << "\n";

    if (readInt("\nEdit the profile now? (1 = yes, 0 = no): ") == 1)
        p.editProfile();        // change anything; saves after each change
    resetInput();
}

// ---------- CarbonTracker (interactive, reads/writes both CSVs) ----------

static void demoTracker(const std::string& username)
{
    heading("CarbonTracker");

    CarbonTracker tracker(username);
    tracker.setup();        // loads/creates the profile, then calls loadRecords()
    std::cout << "\nNext month to enter: " << tracker.nextMonth() << "\n";

    // enterMonth() runs the Transport, Diet, Electricity and Flights calculators,
    // calls saveRecords(), then displayMonthlyReport().
    // It also calls annualReport() automatically once 12 months exist.
    tracker.enterMonth();

    // Safe here because at least one record now exists
    // (annualReport divides by the record count / total).
    tracker.annualReport();     // also prints the month-by-month table
    tracker.showHistory();
    resetInput();
}

static void demoHistory(const std::string& username)
{
    heading("Monthly table");

    CarbonTracker tracker(username);
    tracker.loadRecords();
    tracker.showHistory();
    resetInput();
}

static void demoEditProfile(const std::string& username)
{
    heading("Edit profile");

    CarbonTracker tracker(username);
    tracker.setup();
    tracker.editProfile();
    resetInput();
}

// ---------- main ----------

int main()
{
    try
    {
        UserManager userManager;
        while (true)
        {
            std::unique_ptr<User> user = userManager.authenticate();
            if (!user)
                return 0;

            while (user)
            {
                std::cout << "\n===== Carbon Tracker: "
                          << user->getUsername() << " =====\n"
                          << "1. Enter a month\n"
                          << "2. View monthly table\n"
                          << "3. View or edit profile\n"
                          << "4. Edit tracker profile\n"
                          << "5. Run demos\n"
                          << "6. Log out\n";

                int choice = readInt("Choose: ");
                resetInput();

                switch (choice)
                {
                    case 1: demoTracker(user->getUsername()); break;
                    case 2: demoHistory(user->getUsername()); break;
                    case 3: demoProfile(user->getUsername()); break;
                    case 4: demoEditProfile(user->getUsername()); break;
                    case 5:
                        demoTransport();
                        demoEnergy();
                        demoFlights();
                        demoProfile(user->getUsername());
                        break;
                    case 6:
                        std::cout << "Logged out " << user->getUsername() << ".\n";
                        user.reset();
                        break;
                    default:
                        std::cout << "Unknown option. Choose 1-6.\n";
                }
            }
        }
    }
    catch (const std::exception& e)
    {
        std::cerr << "\nError: " << e.what() << "\n";
        return 1;
    }
}
