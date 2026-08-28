# Lock-Based Savings Account: Concurrent Transaction Experiments

A C++11 multithreaded banking simulation that studies **lock-based
synchronization** for concurrent savings-account transactions.

The project implements deposits and withdrawals using `std::mutex` and
`std::condition_variable`, with support for **preferred withdrawals**,
timeout-based waiting, transaction logging, and performance experiments.

## Project Goals

The project investigates how a lock-based savings-account design behaves
under concurrent workloads.

The experiments study:

-   **Throughput** as the number of threads/accounts changes.
-   **Latency** and timeout behavior for withdrawal operations.
-   **Execution time** as the number of accounts changes.
-   The effect of preferred-withdrawal prioritization and
    condition-variable based waiting.

## Repository Structure

``` text
Lock-Based-Savings-Account/
├── Experiments/
│   ├── E1/
│   │   ├── Src-E1.cpp
│   │   ├── experiment_1_plot_new.png
│   │   ├── throughput_resultsE110.txt
│   │   ├── transactionsE110.csv
│   │   ├── Throughput_input1.csv
│   │   └── experiment documentation
│   │
│   ├── E2/
│   │   ├── Src-E2.cpp
│   │   ├── experiment_2_plot.png
│   │   ├── Latency_Input2.csv
│   │   ├── transactionsE25.csv
│   │   └── experiment documentation
│   │
│   └── E3/
│       ├── Src-E3.cpp
│       ├── experiment_3_plot.png
│       ├── Accounts_input3.csv
│       ├── transactionsE31.csv
│       └── experiment documentation
│
├── README.md
├── requirements.txt
├── .gitignore
└── LICENSE
```

The original assignment also contains PDF reports describing each
experiment and its low-level design. These can be retained as supporting
documentation.

## System Design

The central component is a `SavingsAccount` class.

Each account maintains:

``` text
balance
mutex
condition variable
preferred-waiting count
transaction log
```

### Thread Safety

Account state is protected using:

``` cpp
std::mutex
```

Deposits and withdrawals acquire the account mutex before accessing the
balance.

### Condition Variables

A:

``` cpp
std::condition_variable
```

is used to suspend withdrawals until their conditions can be satisfied.

A preferred withdrawal waits for sufficient balance.

An ordinary withdrawal additionally waits while preferred withdrawals
are pending.

This demonstrates condition-variable based coordination rather than busy
waiting.

## Preferred Withdrawals

The implementation distinguishes between:

-   **Ordinary withdrawals**
-   **Preferred withdrawals**

Preferred withdrawals are tracked using:

``` cpp
int preferred_waiting;
```

Ordinary withdrawals are allowed to proceed only when there are no
preferred withdrawals waiting and sufficient balance is available.

This creates a priority policy at the withdrawal level.

## Experiment 1 --- Throughput

Experiment 1 measures **throughput**, expressed as completed operations
per second.

The program varies the number of threads and uses multiple account
configurations.

The main workload parameters include:

``` text
t = 20 transactions per thread
alpha = 1.5
```

The experiment evaluates how throughput changes as concurrency
increases.

The generated result data and graph are retained in the
`Experiments/E1/` directory.

## Experiment 2 --- Latency and Timeout

Experiment 2 extends the design with a timeout mechanism for
withdrawals.

A withdrawal waits for the required condition using:

``` cpp
cv.wait_for(...)
```

If the condition is not satisfied before the timeout expires, the
operation fails rather than waiting indefinitely.

The experiment records:

-   successful operations;
-   throughput;
-   individual operation latency;
-   timeout/failure behavior.

The supplied experiment uses a 10-second withdrawal timeout.

## Experiment 3 --- Time Taken vs Account Count

Experiment 3 keeps the thread count fixed and varies the number of
accounts.

The supplied configuration uses:

``` text
threads = 15
t = 20
alpha = 1.5
accounts = 10, 20, 30, 40, 50
```

The experiment measures total execution time for each account-count
configuration.

This provides an experimental view of how distributing concurrent
activity across more account objects affects contention and completion
time.

## Transaction Model

Each worker thread repeatedly:

1.  waits for a randomized interval;
2.  randomly chooses deposit or withdrawal;
3.  generates a transaction amount;
4.  performs the operation on its assigned account;
5.  records the operation;
6.  repeats until its transaction count is reached.

The implementation uses randomized amounts in approximately the:

``` text
50 to 150
```

range.

## Building

The programs use C++11 threads and synchronization primitives.

From the relevant experiment directory:

``` bash
g++ -std=c++11 -O2 -pthread Src-E1.cpp -o exp1
```

For the other experiments:

``` bash
g++ -std=c++11 -O2 -pthread Src-E2.cpp -o exp2
g++ -std=c++11 -O2 -pthread Src-E3.cpp -o exp3
```

On Linux/macOS, run:

``` bash
./exp1
```

or:

``` bash
./exp2
./exp3
```

The supplied source uses standard C++ threading facilities, although the
exact output filenames are hard-coded in the individual programs.

## Results and Visualization

Each experiment produces data that can be analyzed using CSV/text output
and plotted to visualize trends.

The repository retains:

-   experiment result files;
-   transaction logs;
-   generated graphs;
-   input data used for plotting;
-   experiment reports and low-level-design documents.

These artifacts provide both implementation evidence and experimental
context.

## Concurrency Considerations

This is an academic concurrency implementation and should not be treated
as a production banking system.

### Shared operation counter

The experiment passes `operationCount` by reference to multiple worker
threads and increments it without synchronization in the supplied
implementation.

For a production-quality benchmark this should be replaced with:

``` cpp
std::atomic<int>
```

or protected by a mutex.

### Random number generation

Each worker creates its own random engine, but no explicit seed is
supplied. Reproducible experiments would benefit from deterministic
seeds.

### File output

Transaction logging is performed while holding the account mutex. This
simplifies consistency but also increases the duration for which the
account lock is held because file I/O is relatively expensive.

A production benchmark could separate transaction synchronization from
asynchronous logging.

### Priority policy

The preferred-withdrawal mechanism demonstrates priority handling, but a
more formal fairness policy would be required to analyze starvation
guarantees.

### Initial balance

Accounts begin with a zero balance. Some withdrawal operations therefore
cannot proceed unless deposits provide sufficient funds.

## Limitations

-   Randomized workloads make exact results vary between runs.
-   The benchmark is dependent on CPU, OS scheduler, compiler, and
    system load.
-   The shared `operationCount` is not atomic in the supplied source.
-   Transaction file I/O occurs while account locks are held.
-   The implementation is a simulation, not a real financial system.
-   No formal starvation/fairness proof is provided.
-   No automated concurrency test suite is included.

## Future Work

1.  Use `std::atomic<int>` for global operation counters.
2.  Add deterministic random seeds.
3.  Separate transaction logging from critical sections.
4.  Add explicit fairness/starvation tests.
5.  Compare mutex-based synchronization with `std::shared_mutex` or
    other synchronization strategies where appropriate.
6.  Add benchmark repetitions and statistical summaries.
7.  Automate graph generation.
8.  Add unit and stress tests for concurrent account operations.
9.  Add command-line parameters instead of hard-coded experiment values.
10. Add a reproducible benchmark script.

## Academic Context

This project was developed as an academic study of lock-based
synchronization, concurrent transaction processing, and performance
analysis using C++ threads, mutexes, and condition variables.

Before publishing an academic assignment publicly, verify that your
course/institution permits public distribution of the source code and
reports.

## Author

**Vaibhav Barsaiyan**

GitHub: `Vb-777`

## License

See `LICENSE`.
