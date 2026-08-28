#include <iostream>
#include <fstream>
#include <thread>
#include <vector>
#include <mutex>
#include <condition_variable>
#include <chrono>
#include <random>
#include <iomanip>

class SavingsAccount {
private:
    double balance;
    std::mutex mtx;
    std::condition_variable cv;
    int preferred_waiting; // Count of waiting preferred withdrawals
    std::ofstream transactionFile; // CSV file for transactions

public:
    SavingsAccount() : balance(0), preferred_waiting(0) {
        // Open the transaction file
        transactionFile.open("transactionsE31.csv", std::ios_base::app);
        if (transactionFile.is_open()) {
            // Write header if the file is new
            transactionFile << "Transaction Type,Amount,New Balance\n";
        }
    }

    ~SavingsAccount() {
        // Close the transaction file when done
        if (transactionFile.is_open()) {
            transactionFile.close();
        }
    }

    void deposit(double amount) {
        std::unique_lock<std::mutex> lock(mtx);
        balance += amount;

        // Log to console and CSV
        std::cout << "Deposited " << amount << ", new balance: " << balance << "\n";
        transactionFile << "Deposit," << amount << "," << balance << "\n";

        cv.notify_all(); // Notify all waiting threads
    }

    double getBalance() {
        std::lock_guard<std::mutex> lock(mtx);
        return balance;
    }

    void withdraw(double amount, bool isPreferred) {
        std::unique_lock<std::mutex> lock(mtx);

        // If it's a preferred withdrawal, handle priority
        if (isPreferred) {
            preferred_waiting++;
            cv.wait(lock, [&] { return balance >= amount; }); // Wait until balance is sufficient
            preferred_waiting--;
        } else {
            // Ordinary withdrawal waits for preferred withdrawals to finish
            cv.wait(lock, [&] { return preferred_waiting == 0 && balance >= amount; });
        }

        // Now proceed with withdrawal
        balance -= amount;

        // Log to console and CSV
        std::cout << (isPreferred ? "Preferred " : "Ordinary ")
                  << "Withdrawn " << amount << ", new balance: " << balance << "\n";
        transactionFile << (isPreferred ? "Preferred Withdrawal," : "Ordinary Withdrawal,")
                        << amount << "," << balance << "\n";
    }
};

void threadFunction(SavingsAccount& account, int id, int t, double alpha, int& operationCount) {
    std::default_random_engine generator;
    std::uniform_real_distribution<double> distribution(50.0, 150.0); // Random amounts for deposit/withdraw
    std::exponential_distribution<double> wait_distribution(1.0 / alpha);

    for (int i = 0; i < t; ++i) {
        double wait_time = wait_distribution(generator);
        std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<int>(wait_time * 1000)));

        bool isDeposit = distribution(generator) < 100; // 50% chance to deposit or withdraw
        double amount = distribution(generator);

        // Log thread action before performing it
        std::cout << "Thread " << id << " trying to " << (isDeposit ? "deposit" : "withdraw")
                  << " amount: " << amount << "\n";

        if (isDeposit) {
            account.deposit(amount);
        } else {
            bool isPreferred = distribution(generator) < 75; // 25% chance to be a preferred withdrawal

            // Attempt withdrawal only if sufficient balance exists
            if (amount <= account.getBalance()) {
                account.withdraw(amount, isPreferred);
            } else {
                std::cout << "Thread " << id << " cannot withdraw " << amount
                          << " due to insufficient balance.\n";
            }
        }

        operationCount++;
    }
}

void runExperiment(int numThreads, int numAccounts, int t, double alpha) {
    std::vector<SavingsAccount> accounts(numAccounts);
    std::vector<std::thread> threads;
    int operationCount = 0;

    auto startTime = std::chrono::high_resolution_clock::now();

    for (int i = 0; i < numThreads; ++i) {
        threads.emplace_back(threadFunction, std::ref(accounts[i % numAccounts]), i + 1, t, alpha, std::ref(operationCount));
    }

    for (auto& th : threads) {
        th.join();
    }

    auto endTime = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> duration = endTime - startTime;

    // Output results
    std::ofstream outfile("throughput_resultsE31.txt", std::ios_base::app);
    outfile << numThreads << "," << numAccounts << "," << duration.count() << "\n";  // Time taken instead of throughput
}

int main() {
    std::ofstream outfile("throughput_resultsE31.txt", std::ios_base::app);
    outfile << "Threads,Accounts,Time Taken\n";  // Change header to reflect the new y-axis

    int t = 20;
    double alpha = 1.5;
    int numThreads = 15;  // Keep number of threads constant as 15

    for (int p : {10, 20, 30, 40, 50}) { // Varying number of accounts from 10 to 50
        runExperiment(numThreads, p, t, alpha);
    }

    return 0;
}
