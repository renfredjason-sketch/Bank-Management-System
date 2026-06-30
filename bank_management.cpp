/*
    Bank Management Application
    ----------------------------
    A C++ console-based banking system demonstrating:
      - Object-Oriented Programming (class, encapsulation)
      - File handling for persistent storage (accounts.dat)
      - Core banking operations: create account, deposit, withdraw, balance check

    Compile:  g++ -std=c++17 -O2 -o bank_management bank_management.cpp
    Run:      ./bank_management
*/

#include <iostream>
#include <fstream>
#include <iomanip>
#include <string>
#include <vector>
#include <algorithm>
#include <limits>

using namespace std;

const string DATA_FILE = "accounts.dat";

// ------------------------- Account Class -------------------------
class Account {
private:
    int accountNumber;
    string name;
    string pin;        // simple 4-digit PIN stored as string for simplicity
    double balance;

public:
    Account() : accountNumber(0), balance(0.0) {}

    Account(int accNo, const string &n, const string &p, double bal)
        : accountNumber(accNo), name(n), pin(p), balance(bal) {}

    // ---- Getters ----
    int getAccountNumber() const { return accountNumber; }
    string getName() const { return name; }
    double getBalance() const { return balance; }

    bool checkPin(const string &p) const { return pin == p; }

    // ---- Operations ----
    void deposit(double amount) { balance += amount; }

    bool withdraw(double amount) {
        if (amount > balance) return false;
        balance -= amount;
        return true;
    }

    void display() const {
        cout << left << setw(12) << accountNumber
             << setw(20) << name
             << "Rs. " << fixed << setprecision(2) << balance << "\n";
    }

    // ---- File I/O: fixed-width-free, pipe-delimited serialization ----
    string serialize() const {
        return to_string(accountNumber) + "|" + name + "|" + pin + "|" +
               to_string(balance);
    }

    static Account deserialize(const string &line) {
        size_t p1 = line.find('|');
        size_t p2 = line.find('|', p1 + 1);
        size_t p3 = line.find('|', p2 + 1);

        int accNo   = stoi(line.substr(0, p1));
        string nm   = line.substr(p1 + 1, p2 - p1 - 1);
        string pn   = line.substr(p2 + 1, p3 - p2 - 1);
        double bal  = stod(line.substr(p3 + 1));

        return Account(accNo, nm, pn, bal);
    }
};

// ------------------------- Bank Class -------------------------
class Bank {
private:
    vector<Account> accounts;

    void loadFromFile() {
        accounts.clear();
        ifstream fin(DATA_FILE);
        if (!fin.is_open()) return; // no file yet -> fresh start
        string line;
        while (getline(fin, line)) {
            if (!line.empty())
                accounts.push_back(Account::deserialize(line));
        }
        fin.close();
    }

    void saveToFile() const {
        ofstream fout(DATA_FILE, ios::trunc);
        for (const auto &acc : accounts)
            fout << acc.serialize() << "\n";
        fout.close();
    }

    int generateAccountNumber() const {
        int maxNo = 1000; // starting account number
        for (const auto &acc : accounts)
            maxNo = max(maxNo, acc.getAccountNumber());
        return maxNo + 1;
    }

    int findIndexByAccountNumber(int accNo) const {
        for (size_t i = 0; i < accounts.size(); ++i)
            if (accounts[i].getAccountNumber() == accNo)
                return static_cast<int>(i);
        return -1;
    }

public:
    Bank() { loadFromFile(); }

    void createAccount() {
        string name, pin;
        double initialDeposit;

        cout << "\n--- Create New Account ---\n";
        cout << "Enter your name: ";
        cin.ignore();
        getline(cin, name);

        cout << "Set a 4-digit PIN: ";
        cin >> pin;

        cout << "Enter initial deposit amount: ";
        while (!(cin >> initialDeposit) || initialDeposit < 0) {
            cout << "Invalid amount. Enter initial deposit amount: ";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        }

        int newAccNo = generateAccountNumber();
        accounts.emplace_back(newAccNo, name, pin, initialDeposit);
        saveToFile();

        cout << "\nAccount created successfully!\n";
        cout << "Your Account Number is: " << newAccNo << "\n";
        cout << "Please keep this number safe for future transactions.\n";
    }

    int authenticate() {
        int accNo;
        string pin;
        cout << "\nEnter Account Number: ";
        cin >> accNo;
        cout << "Enter PIN: ";
        cin >> pin;

        int idx = findIndexByAccountNumber(accNo);
        if (idx == -1) {
            cout << "Account not found.\n";
            return -1;
        }
        if (!accounts[idx].checkPin(pin)) {
            cout << "Incorrect PIN.\n";
            return -1;
        }
        return idx;
    }

    void deposit() {
        int idx = authenticate();
        if (idx == -1) return;

        double amount;
        cout << "Enter amount to deposit: ";
        while (!(cin >> amount) || amount <= 0) {
            cout << "Invalid amount. Enter amount to deposit: ";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        }

        accounts[idx].deposit(amount);
        saveToFile();

        cout << fixed << setprecision(2);
        cout << "Deposit successful! New balance: Rs. " << accounts[idx].getBalance() << "\n";
    }

    void withdraw() {
        int idx = authenticate();
        if (idx == -1) return;

        double amount;
        cout << "Enter amount to withdraw: ";
        while (!(cin >> amount) || amount <= 0) {
            cout << "Invalid amount. Enter amount to withdraw: ";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        }

        if (accounts[idx].withdraw(amount)) {
            saveToFile();
            cout << fixed << setprecision(2);
            cout << "Withdrawal successful! New balance: Rs. " << accounts[idx].getBalance() << "\n";
        } else {
            cout << "Insufficient balance.\n";
        }
    }

    void checkBalance() {
        int idx = authenticate();
        if (idx == -1) return;

        cout << fixed << setprecision(2);
        cout << "\nAccount Holder: " << accounts[idx].getName() << "\n";
        cout << "Current Balance: Rs. " << accounts[idx].getBalance() << "\n";
    }

    void listAllAccounts() const {
        if (accounts.empty()) {
            cout << "\nNo accounts found.\n";
            return;
        }
        cout << "\n--- All Accounts ---\n";
        cout << left << setw(12) << "AccNo" << setw(20) << "Name" << "Balance\n";
        cout << "--------------------------------------------\n";
        for (const auto &acc : accounts)
            acc.display();
    }
};

// ------------------------- Menu -------------------------
void printMenu() {
    cout << "\n========== Bank Management System ==========\n";
    cout << "1. Create New Account\n";
    cout << "2. Deposit\n";
    cout << "3. Withdraw\n";
    cout << "4. Check Balance\n";
    cout << "5. List All Accounts (Admin)\n";
    cout << "6. Exit\n";
    cout << "==============================================\n";
    cout << "Enter your choice: ";
}

int main() {
    Bank bank;
    int choice;

    cout << "Welcome to the Bank Management Application\n";

    do {
        printMenu();
        while (!(cin >> choice)) {
            cout << "Invalid input. Enter your choice: ";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        }

        switch (choice) {
            case 1: bank.createAccount();   break;
            case 2: bank.deposit();         break;
            case 3: bank.withdraw();        break;
            case 4: bank.checkBalance();    break;
            case 5: bank.listAllAccounts(); break;
            case 6: cout << "\nThank you for using the Bank Management Application. Goodbye!\n"; break;
            default: cout << "\nInvalid choice. Please try again.\n";
        }
    } while (choice != 6);

    return 0;
}
