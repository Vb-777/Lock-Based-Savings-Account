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
        transactionFile.open("transactionsE25.csv", std::ios_base::app);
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

    bool withdraw(double amount, bool isPreferred, std::chrono::seconds timeout) {
        std::unique_lock<std::mutex> lock(mtx);

        // Start time to track if the operation times out
        auto start_time = std::chrono::steady_clock::now();

        // If it's a preferred withdrawal, handle priority
        if (isPreferred) {
            preferred_waiting++;
            while (balance < amount) {
                if (cv.wait_for(lock, timeout) == std::cv_status::timeout) {
                    std::cout << "Thread timed out waiting for balance to become sufficient for preferred withdrawal.\n";
                    preferred_waiting--;
                    return false;
                }
            }
            preferred_waiting--;
        } else {
            // Ordinary withdrawal waits for preferred withdrawals to finish
            while (preferred_waiting > 0 || balance < amount) {
                if (cv.wait_for(lock, timeout) == std::cv_status::timeout) {
                    std::cout << "Thread timed out waiting for ordinary withdrawal.\n";
                    return false;
                }
            }
        }

        // Now proceed with withdrawal
        balance -= amount;

        // Log to console and CSV
        std::cout << (isPreferred ? "Preferred " : "Ordinary ")
                  << "Withdrawn " << amount << ", new balance: " << balance << "\n";
        transactionFile << (isPreferred ? "Preferred Withdrawal," : "Ordinary Withdrawal,")
                        << amount << "," << balance << "\n";

        // Notify all threads after withdrawal
        cv.notify_all();

        return true;
    }
};

void threadFunction(SavingsAccount& account, int id, int t, double alpha, int& operationCount, std::vector<double>& latencies, std::chrono::seconds timeout) {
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

        auto start_time = std::chrono::high_resolution_clock::now(); // Start time for latency measurement

        bool success = false;
        if (isDeposit) {
            account.deposit(amount);
            success = true;
        } else {
            bool isPreferred = distribution(generator) < 75; // 25% chance to be a preferred withdrawal

            // Attempt withdrawal only if sufficient balance exists
            if (amount <= account.getBalance()) {
                success = account.withdraw(amount, isPreferred, timeout);
            } else {
                std::cout << "Thread " << id << " cannot withdraw " << amount
                          << " due to insufficient balance.\n";
            }
        }

        auto end_time = std::chrono::high_resolution_clock::now(); // End time for latency measurement
        std::chrono::duration<double> latency = end_time - start_time;
        latencies.push_back(latency.count()); // Store the latency

        if (success) {
            operationCount++;
        } else {
            std::cout << "Thread " << id << " operation failed or timed out.\n";
        }
    }
}

void runExperiment(int numThreads, int numAccounts, int t, double alpha, int p, std::chrono::seconds timeout) {
    std::vector<SavingsAccount> accounts(numAccounts);
    std::vector<std::thread> threads;
    int operationCount = 0;
    std::vector<double> latencies;

    auto startTime = std::chrono::high_resolution_clock::now();

    for (int i = 0; i < numThreads; ++i) {
        threads.emplace_back(threadFunction, std::ref(accounts[i % numAccounts]), i + 1, t, alpha, std::ref(operationCount), std::ref(latencies), timeout);
    }

    for (auto& th : threads) {
        th.join();
    }

    auto endTime = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> duration = endTime - startTime;

    double throughput = operationCount / duration.count();

    // Output results to latency file
    std::ofstream outfile("latency_resultsE25.txt", std::ios_base::app);
    outfile << numThreads << "," << numAccounts << "," << p << "," << alpha << "," << throughput << "\n";

    // Record latencies for further analysis
    std::ofstream latencyFile("latenciesE25.txt", std::ios_base::app);
    latencyFile << "Thread ID,Latency\n";
    for (size_t i = 0; i < latencies.size(); ++i) {
        latencyFile << (i % numThreads) + 1 << "," << latencies[i] << "\n";
    }
}

int main() {
    std::ofstream outfile("throughput_resultsE25.txt", std::ios_base::app);
    outfile << "Threads,Accounts,Preferred Withdrawals,Alpha,Throughput\n";

    int t = 20;
    double alpha = 1.5;
    std::chrono::seconds timeout(10);  // Set timeout to 10 seconds

    for (int p : {10, 50}) { // Two curves
        for (int n = 15; n <= 15; n += 0) { // Set number of accounts to 15
            runExperiment(10, p, t, alpha, p, timeout); // Running the experiment for p = 10 and p = 50
        }
    }

    return 0;
}
