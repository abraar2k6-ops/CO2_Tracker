#include "UserManager.h"

#include <windows.h>
#include <bcrypt.h>

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{
const ULONG passwordIterations = 210000;
const ULONG saltLength = 16;
const ULONG hashLength = 32;

struct StoredAccount
{
    std::string username;
    std::string role;
    std::string passwordHash;
};

std::string readLine(const std::string& prompt)
{
    std::cout << prompt;
    std::string value;
    if (!std::getline(std::cin, value))
        throw std::runtime_error("Input ended while reading account details.");
    return value;
}

std::string normalizeUsername(std::string username)
{
    std::transform(username.begin(), username.end(), username.begin(),
        [](unsigned char character) {
            return static_cast<char>(std::tolower(character));
        });
    return username;
}

bool validUsername(const std::string& username)
{
    if (username.size() < 3 || username.size() > 32)
        return false;

    for (std::size_t i = 0; i < username.size(); ++i)
    {
        const unsigned char character =
            static_cast<unsigned char>(username[i]);
        if (!std::isalnum(character) && character != '_' && character != '-')
            return false;
    }
    return true;
}

std::vector<StoredAccount> loadAccounts()
{
    std::ifstream file("users.csv");
    if (!file)
        return std::vector<StoredAccount>();

    std::string line;
    if (!std::getline(file, line))
        return std::vector<StoredAccount>();

    std::vector<StoredAccount> accounts;
    int lineNumber = 1;
    while (std::getline(file, line))
    {
        ++lineNumber;
        if (line.empty())
            continue;

        std::stringstream row(line);
        StoredAccount account;
        if (!std::getline(row, account.username, ',') ||
            !std::getline(row, account.role, ',') ||
            !std::getline(row, account.passwordHash, ','))
        {
            throw std::runtime_error(
                "Invalid users.csv row at line " +
                std::to_string(lineNumber) + ".");
        }
        if (!validUsername(account.username) ||
            (account.role != "user" && account.role != "admin"))
        {
            throw std::runtime_error(
                "Invalid account data in users.csv at line " +
                std::to_string(lineNumber) + ".");
        }
        account.username = normalizeUsername(account.username);
        accounts.push_back(account);
    }

    if (file.bad())
        throw std::runtime_error("Could not read users.csv.");
    return accounts;
}

std::string toHex(const std::vector<UCHAR>& bytes)
{
    static const char digits[] = "0123456789abcdef";
    std::string result;
    result.reserve(bytes.size() * 2);

    for (std::size_t i = 0; i < bytes.size(); ++i)
    {
        result.push_back(digits[bytes[i] >> 4]);
        result.push_back(digits[bytes[i] & 0x0f]);
    }
    return result;
}

std::vector<UCHAR> fromHex(const std::string& text)
{
    if (text.empty() || text.size() % 2 != 0)
        throw std::invalid_argument("Invalid password hash in users.csv.");

    std::vector<UCHAR> result;
    result.reserve(text.size() / 2);
    for (std::size_t i = 0; i < text.size(); i += 2)
    {
        const int high = std::isdigit(static_cast<unsigned char>(text[i]))
            ? text[i] - '0'
            : std::tolower(static_cast<unsigned char>(text[i])) - 'a' + 10;
        const int low = std::isdigit(static_cast<unsigned char>(text[i + 1]))
            ? text[i + 1] - '0'
            : std::tolower(static_cast<unsigned char>(text[i + 1])) - 'a' + 10;
        if (high < 0 || high > 15 || low < 0 || low > 15)
            throw std::invalid_argument("Invalid password hash in users.csv.");
        result.push_back(static_cast<UCHAR>((high << 4) | low));
    }
    return result;
}

std::vector<UCHAR> deriveKey(
    const std::string& password,
    const std::vector<UCHAR>& salt,
    ULONG iterations
)
{
    BCRYPT_ALG_HANDLE algorithm = NULL;
    NTSTATUS status = BCryptOpenAlgorithmProvider(
        &algorithm,
        BCRYPT_SHA256_ALGORITHM,
        NULL,
        BCRYPT_ALG_HANDLE_HMAC_FLAG
    );
    if (!BCRYPT_SUCCESS(status))
        throw std::runtime_error("Could not initialize password hashing.");

    std::vector<UCHAR> passwordBytes(password.begin(), password.end());
    std::vector<UCHAR> saltBytes(salt);
    std::vector<UCHAR> derived(hashLength);
    status = BCryptDeriveKeyPBKDF2(
        algorithm,
        passwordBytes.empty() ? NULL : &passwordBytes[0],
        static_cast<ULONG>(passwordBytes.size()),
        &saltBytes[0],
        static_cast<ULONG>(saltBytes.size()),
        iterations,
        &derived[0],
        static_cast<ULONG>(derived.size()),
        0
    );
    BCryptCloseAlgorithmProvider(algorithm, 0);

    if (!BCRYPT_SUCCESS(status))
        throw std::runtime_error("Could not derive password hash.");
    return derived;
}

std::string createPasswordHash(const std::string& password)
{
    std::vector<UCHAR> salt(saltLength);
    NTSTATUS status = BCryptGenRandom(
        NULL,
        &salt[0],
        static_cast<ULONG>(salt.size()),
        BCRYPT_USE_SYSTEM_PREFERRED_RNG
    );
    if (!BCRYPT_SUCCESS(status))
        throw std::runtime_error("Could not generate a secure password salt.");

    const std::vector<UCHAR> hash =
        deriveKey(password, salt, passwordIterations);
    return "pbkdf2_sha256$" + std::to_string(passwordIterations) + "$" +
           toHex(salt) + "$" + toHex(hash);
}

bool verifyPassword(
    const std::string& password,
    const std::string& encodedHash
)
{
    const std::size_t first = encodedHash.find('$');
    const std::size_t second = encodedHash.find('$', first + 1);
    const std::size_t third = encodedHash.find('$', second + 1);
    if (first == std::string::npos ||
        second == std::string::npos ||
        third == std::string::npos ||
        encodedHash.substr(0, first) != "pbkdf2_sha256")
    {
        throw std::invalid_argument("Unsupported password hash in users.csv.");
    }

    const unsigned long storedIterations =
        std::stoul(encodedHash.substr(first + 1, second - first - 1));
    if (storedIterations < 10000 || storedIterations > 1000000)
        throw std::invalid_argument("Invalid password hash settings in users.csv.");

    const std::vector<UCHAR> salt =
        fromHex(encodedHash.substr(second + 1, third - second - 1));
    const std::vector<UCHAR> expected =
        fromHex(encodedHash.substr(third + 1));
    if (salt.size() != saltLength || expected.size() != hashLength)
        throw std::invalid_argument("Invalid password hash sizes in users.csv.");

    const std::vector<UCHAR> actual =
        deriveKey(password, salt, static_cast<ULONG>(storedIterations));
    UCHAR difference = 0;
    for (std::size_t i = 0; i < expected.size(); ++i)
        difference |= expected[i] ^ actual[i];
    return difference == 0;
}

std::unique_ptr<User> createUser(const StoredAccount& account)
{
    if (account.role == "admin")
        return std::unique_ptr<User>(
            new Admin(account.username, account.passwordHash)
        );
    if (account.role == "user")
        return std::unique_ptr<User>(
            new User(account.username, account.passwordHash)
        );
    throw std::invalid_argument("Invalid account role in users.csv.");
}

void saveAccount(const StoredAccount& account)
{
    std::ifstream existingFile("users.csv");
    const bool writeHeader =
        !existingFile.good() ||
        existingFile.peek() == std::ifstream::traits_type::eof();
    existingFile.close();

    std::ofstream file("users.csv", std::ios::app);
    if (!file)
        throw std::runtime_error("Could not open users.csv for writing.");

    if (writeHeader)
        file << "username,role,password_hash\n";
    file << account.username << "," << account.role << ","
         << account.passwordHash << "\n";
    if (!file)
        throw std::runtime_error("Could not save the new account.");
}
}

std::unique_ptr<User> UserManager::authenticate()
{
    while (true)
    {
        std::cout << "\nCARBON TRACKER ACCOUNT\n"
                  << "1. Log in\n"
                  << "2. Create account\n"
                  << "3. Exit\n";
        const std::string choice = readLine("Choose an option: ");

        if (choice == "1")
        {
            const std::string username = normalizeUsername(readLine("Username: "));
            const std::string password = readLine("Password: ");
            const std::vector<StoredAccount> accounts = loadAccounts();

            for (std::size_t i = 0; i < accounts.size(); ++i)
            {
                if (accounts[i].username == username &&
                    verifyPassword(password, accounts[i].passwordHash))
                {
                    std::cout << "Login successful. Welcome, "
                              << username << ".\n";
                    return createUser(accounts[i]);
                }
            }

            std::cout << "Invalid username or password.\n";
        }
        else if (choice == "2")
        {
            const std::string username = normalizeUsername(readLine(
                "New username (3-32 letters, numbers, _ or -): "
            ));
            if (!validUsername(username))
            {
                std::cout << "Username does not meet the requirements.\n";
                continue;
            }

            const std::vector<StoredAccount> accounts = loadAccounts();
            bool exists = false;
            for (std::size_t i = 0; i < accounts.size(); ++i)
            {
                if (accounts[i].username == username)
                    exists = true;
            }
            if (exists)
            {
                std::cout << "That username already exists.\n";
                continue;
            }

            const std::string password = readLine(
                "Password (at least 8 characters): "
            );
            if (password.size() < 8)
            {
                std::cout << "Password must be at least 8 characters.\n";
                continue;
            }

            const std::string confirmation = readLine("Confirm password: ");
            if (password != confirmation)
            {
                std::cout << "Passwords do not match.\n";
                continue;
            }

            StoredAccount account;
            account.username = username;
            account.role = "user";
            account.passwordHash = createPasswordHash(password);
            saveAccount(account);

            std::cout << "Account created. Welcome, " << username << ".\n";
            return createUser(account);
        }
        else if (choice == "3")
        {
            return std::unique_ptr<User>();
        }
        else
        {
            std::cout << "Choose 1, 2, or 3.\n";
        }
    }
}
