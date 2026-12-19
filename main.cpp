#include <iostream>
#include <vector>
#include <random>   // random number generator
#include <chrono>   // timing the algorithms
#include <iomanip>  //  lining up the table columns
#include <fstream>  //  reading and writing to .txt files
#include "sciplot/sciplot.hpp" // External library used for rendering 2D graphs

using namespace std;
using namespace sciplot;

struct Stock {
    string name;            // kept in the data, but everything uses the ticker (market_code)
    float  purchase_price;
    string market_code;
    float  lower_limit;
    float  upper_limit;
    float  change_percent;
};

void displayAllAssets(const vector<Stock>& stocks) {
    if (stocks.empty()) {
        cout << "No assets in the system." << endl;
        return;
    }

    // Shows 10 stocks at a time, the user picks which page to open
    const int perPage = 10;
    int pages = (stocks.size() + perPage - 1) / perPage;
    int page  = 1;

    while (page != 0) {

        cout << endl;
        cout << "=== All Assets in System (page " << page << " of " << pages << ") ===" << endl;
        cout << left  << setw(6)  << "#"     << setw(8)  << "Ticker"
             << right << setw(10) << "Price" << setw(11) << "Change %" << endl;

        size_t start = (page - 1) * perPage;
        for (size_t i = start; i < stocks.size() && i < start + perPage; i++) {
            cout << left  << setw(6)  << i + 1 << setw(8) << stocks[i].market_code
                 << right << fixed << setprecision(3)
                 << setw(10) << stocks[i].purchase_price
                 << setw(11) << stocks[i].change_percent << endl;
        }
        cout << defaultfloat << setprecision(6); // back to normal printing

        int choice = 0;
        cout << endl << "Open page (1-" << pages << ", 0 to go back): ";
        if (!(cin >> choice)) { // typed letters instead of a number
            if (cin.eof()) return;
            cin.clear();
            cin.ignore(10000, '\n');
            choice = -1;
        }

        if (choice >= 0 && choice <= pages) page = choice;
        else cout << "No such page" << endl;
    }
}

// ===============================================================
//  UTILITIES
// ===============================================================

// Loops through a string character by character, casting them to lowercase using the standard tolower()
string toLower(const string& s) {
    string result = s;
    for (char& c : result)
        c = tolower(c);
    return result;
}

void loadStocks(const string& filename, vector<Stock>& stocks) {

    ifstream file(filename); // Open input file stream
    if (!file) {
        cerr << "Cannot open: " << filename  << endl;
        return;
    }

    string name, code;
    float  pp, lo, hi, ch;

    // The '>>' operator automatically splits the line by spaces and assigns to variables
    while (file >> name >> pp >> code >> lo >> hi >> ch)
        stocks.push_back({name, pp, code, lo, hi, ch});
}

void saveAllAssets(const vector<Stock>& stocks) {

    ofstream stockFile("stocks.txt");

    if (!stockFile) { cerr << "Cannot open stocks.txt" << endl; return; }

    for (const Stock& stock : stocks) {
        stockFile << stock.name           << " "
                  << stock.purchase_price << " "
                  << stock.market_code    << " "
                  << stock.lower_limit    << " "
                  << stock.upper_limit    << " "
                  << stock.change_percent << " " << endl;
    }
    cout << endl;
    cout << "=== Save Complete ===" << endl;
}

// Looks for a stock by its ticker
const Stock* findAsset(const vector<Stock>& stocks, string ticker) {
    for (size_t i = 0; i < stocks.size(); i++) {
        if (toLower(stocks[i].market_code) == toLower(ticker)) {
            cout << "Asset found: " << ticker << endl;
            return &stocks[i];
        }
    }
    cout << "Asset not found: " << ticker << endl;
    return nullptr;
}

// ===============================================================
//  SIMULATION
// ===============================================================

// Generates a random float between the stock's lower_limit and upper_limit to simulate market volatility
// lower_limit = mean - s, upper_limit = mean + s (daily %), divided by 100 to get a fraction
float random_percentage(const Stock& stock) {
    mt19937 rng(random_device{}()); //random number generator
    uniform_real_distribution<float> dist(stock.lower_limit, stock.upper_limit);
    return dist(rng) / 100;
}

// Simulates returns by applying the random percentage day over day
void simulatedreturn(const Stock& stock, int days, float returns[]) {
    returns[0] = stock.purchase_price;
    for (int i = 1; i < days; i++)
        returns[i] = returns[i - 1] * (1.0f + random_percentage(stock));
}

// Expected value (EV): uses the mean (change_percent) every day, so no randomness
void expectedreturn(const Stock& stock, int days, float returns[]) {
    returns[0] = stock.purchase_price;
    for (int i = 1; i < days; i++)
        returns[i] = returns[i - 1] * (1.0f + stock.change_percent / 100);
}

// ===============================================================
//  PLOT (Uses sciplot library)
// ===============================================================

// Renders a 2D line graph tracking the projected value of a single asset
void plotProjection(const Stock& a, int days) {

    float* returns = new float[days + 1];
    simulatedreturn(a, days + 1, returns); // Get the data points

    // Create the X and Y vectors for the graph
    Vec x = linspace(0, days, days + 1); // Generates evenly spaced values from 0 to 'days'
    Vec y(days + 1);

    for (int i = 0; i <= days; i++)
        y[i] = returns[i]; // fill Y vector with our simulated prices

    delete[] returns; // Clean up the dynamically allocated array

    Plot2D plot;
    plot.xlabel("Day");
    plot.ylabel("Value (EGP)");
    plot.grid().show();
    plot.drawCurve(x, y).label(a.market_code); // Draw the actual line

    // Create a Canvas to hold the figure, set its size, and display it in a popup window
    Figure fig    = {{plot}};
    Canvas canvas = {{fig}};
    canvas.size(1000, 500);
    canvas.show();
}

// Renders one line per stock on the same graph, either random runs or expected values (EV)
void plotPortfolio(const vector<Stock>& stocks, int days, bool ev) {

    Plot2D plot;
    plot.xlabel("Day");
    plot.ylabel("Value (EGP)");
    plot.xrange(0.0, (double)days);
    plot.grid().lineColor("gray").lineWidth(1).show();
    plot.legend().atOutsideRightTop(); // Move the legend out of the way of the data lines

    Vec    x      = linspace(0, days, days);
    string colors[] = { "red", "green", "blue", "orange", "purple", "cyan" }; // Array of colors to cycle through

    // Loop through every asset in the portfolio, run its simulation, and draw a curve for it
    for (size_t i = 0; i < stocks.size(); i++) {

        float* returns = new float[days + 1];
        if (ev)
            expectedreturn(stocks[i], days + 1, returns);  // no randomness
        else
            simulatedreturn(stocks[i], days + 1, returns); // one random run

        Vec y(days + 1);
        for (int j = 0; j <= days; j++)
            y[j] = returns[j];

        // Draw the curve and pick a color based on its index
        plot.drawCurve(x, y)
            .label(stocks[i].market_code)
            .lineColor(colors[i % 6])
            .lineWidth(2);

        delete[] returns;
    }

    Figure fig    = {{plot}};
    Canvas canvas = {{fig}};
    canvas.title("Portfolio Overview");
    canvas.size(1400, 650);
    canvas.show();
}

// Renders the expected value (EV) line of a single asset
void plotExpected(const Stock& a, int days) {

    float* returns = new float[days + 1];
    expectedreturn(a, days + 1, returns);

    Vec x = linspace(0, days, days); // days + 1 points, from 0 to 'days'
    Vec y(days + 1);

    for (int i = 0; i <= days; i++)
        y[i] = returns[i];

    delete[] returns;

    Plot2D plot;
    plot.xlabel("Day");
    plot.ylabel("Value (EGP)");
    plot.grid().show();
    plot.drawCurve(x, y).label(a.market_code + " EV");

    Figure fig    = {{plot}};
    Canvas canvas = {{fig}};
    canvas.size(1000, 500);
    canvas.show();
}

// Monte Carlo: draws many random runs of one asset in gray, with the EV line on top in red
void plotMonteCarlo(const Stock& a, int days, int runs) {

    Plot2D plot;
    plot.xlabel("Day");
    plot.ylabel("Value (EGP)");
    plot.xrange(0.0, (double)days);
    plot.grid().show();
    plot.legend().atOutsideRightTop();

    Vec    x       = linspace(0, days, days);
    Vec    y(days + 1);
    float* returns = new float[days + 1];

    // Each run is one possible future for the stock
    for (int i = 0; i < runs; i++) {
        simulatedreturn(a, days + 1, returns);

        for (int j = 0; j <= days; j++)
            y[j] = returns[j];

        plot.drawCurve(x, y).labelNone().lineColor("gray").lineWidth(1);
    }

    // Drawn last so it sits on top of the runs
    expectedreturn(a, days + 1, returns);
    for (int j = 0; j <= days; j++)
        y[j] = returns[j];

    plot.drawCurve(x, y).label(a.market_code + " EV").lineColor("red").lineWidth(3);

    delete[] returns;

    Figure fig    = {{plot}};
    Canvas canvas = {{fig}};
    canvas.size(1000, 500);
    canvas.show();
}

// ===============================================================
//  ALGORITHMS
//  Rule: max one share per company, so each stock is either taken or not (0/1)
//  Cost = purchase_price      Profit = purchase_price * change_percent / 100
// ===============================================================

// TODO 1: sortByChange(stocks)
// Sorts the stocks by change_percent, highest first. Greedy needs this order.
// Write the sort ourselves (merge sort, O(n log n)), not the library sort().
// Takes a copy of the list, so the order in the main list doesn't change.
vector<Stock> sortByChange(vector<Stock> stocks) {

    // your code here

    return stocks;
}

// TODO 2: greedy(stocks, budget)
// Goes down the sorted list and buys every stock that still fits in the budget.
// Skips any stock with change_percent of 0 or less.
// Fast, but can miss the best mix. O(n log n) because of the sort.
vector<Stock> greedy(const vector<Stock>& stocks, float budget) {

    vector<Stock> picked;

    // your code here

    return picked;
}

// TODO 3: knapsack(stocks, budget)
// Finds the best possible mix for the budget using a DP table. O(n * W)
// dp[i][w] = best profit using the first i stocks with w piasters to spend
// For each stock: skip it, or take it if it fits, and keep the bigger profit.
// Then walk back through the table to find which stocks were taken.
// Skip stocks with change_percent of 0 or less, they never help.
// Memory: 206 stocks at a 1000 EGP budget is about 165 MB as doubles, 5000 EGP is 5x that.
//
// NOTE: work in piasters here (1 EGP = 100 piasters).
// Table columns must be whole numbers, and prices have decimals (122.65 EGP).
// So cost = round(purchase_price * 100) and W = round(budget * 100).
// Round, don't just cast to int: the cast can turn 20.9 into 2089.
vector<Stock> knapsack(const vector<Stock>& stocks, float budget) {

    vector<Stock> picked;

    // your code here

    return picked;
}

// Prints the stocks picked, total cost and total expected profit
// Used by both algorithms, so they print the same way
void displayPortfolio(const vector<Stock>& picked) {

    if (picked.empty()) {
        cout << "Portfolio is empty." << endl;
        return;
    }

    float cost = 0, profit = 0;

    cout << left  << setw(6)  << "#"     << setw(8)  << "Ticker"
         << right << setw(10) << "Price" << setw(11) << "Change %" << endl;

    cout << fixed << setprecision(3);
    for (size_t i = 0; i < picked.size(); i++) {
        cout << left  << setw(6)  << i + 1 << setw(8) << picked[i].market_code
             << right << setw(10) << picked[i].purchase_price
             << setw(11) << picked[i].change_percent << endl;

        cost   += picked[i].purchase_price;
        profit += picked[i].purchase_price * picked[i].change_percent / 100;
    }

    cout << endl;
    cout << "Total cost      : " << cost   << " EGP" << endl;
    cout << "Expected profit : " << profit << " EGP a day" << endl;
    cout << defaultfloat << setprecision(6); // back to normal printing
}

// Asks if the user wants a graph of the portfolio, and which kind
void askForGraph(const vector<Stock>& picked) {

    if (picked.empty()) return;

    int choice = 0;
    cout << endl;
    cout << "Simulation graph? (1 = random run, 2 = EV, 0 = no): ";
    cin  >> choice;

    if (choice != 1 && choice != 2) return;

    cout << "How many days would you like to simulate: ";
    int days = 0;
    cin  >> days;

    plotPortfolio(picked, days, choice == 2);
}

// Runs greedy and knapsack on the same budget, times them and shows what greedy missed
void compare(const vector<Stock>& stocks, float budget) {

    vector<Stock> greedyPicks, knapsackPicks;

    // Greedy is too fast to time once, so run it 1000 times and take the average
    auto start = chrono::steady_clock::now();
    for (int i = 0; i < 1000; i++)
        greedyPicks = greedy(stocks, budget);
    auto end = chrono::steady_clock::now();
    double greedyTime = chrono::duration<double, milli>(end - start).count() / 1000;

    start = chrono::steady_clock::now();
    knapsackPicks = knapsack(stocks, budget);
    end = chrono::steady_clock::now();
    double knapsackTime = chrono::duration<double, milli>(end - start).count();

    // Add up the cost and expected profit of each portfolio
    float greedyCost = 0, greedyProfit = 0, knapsackCost = 0, knapsackProfit = 0;

    for (const Stock& stock : greedyPicks) {
        greedyCost   += stock.purchase_price;
        greedyProfit += stock.purchase_price * stock.change_percent / 100;
    }

    for (const Stock& stock : knapsackPicks) {
        knapsackCost   += stock.purchase_price;
        knapsackProfit += stock.purchase_price * stock.change_percent / 100;
    }

    cout << endl << "=== Greedy Portfolio ===" << endl;
    displayPortfolio(greedyPicks);
    cout << endl << "=== Knapsack Portfolio ===" << endl;
    displayPortfolio(knapsackPicks);

    cout << endl << "=== Comparison ===" << endl;
    cout << left  << setw(20) << "" << right << setw(12) << "Greedy" << setw(12) << "Knapsack" << endl;
    cout << left  << setw(20) << "Stocks picked"
         << right << setw(12) << greedyPicks.size() << setw(12) << knapsackPicks.size() << endl;
    cout << fixed << setprecision(3);
    cout << left  << setw(20) << "Cost (EGP)"
         << right << setw(12) << greedyCost   << setw(12) << knapsackCost   << endl;
    cout << left  << setw(20) << "Profit (EGP/day)"
         << right << setw(12) << greedyProfit << setw(12) << knapsackProfit << endl;
    cout << left  << setw(20) << "Time (ms)"
         << right << setw(12) << greedyTime   << setw(12) << knapsackTime   << endl << endl;

    if (knapsackProfit > 0) // nothing picked means nothing to compare
        cout << "Greedy missed " << knapsackProfit - greedyProfit << " EGP a day ("
             << (knapsackProfit - greedyProfit) / knapsackProfit * 100 << "%)" << endl;

    cout << defaultfloat << setprecision(6); // back to normal printing
}

// Renders execution time against number of stocks, one line per algorithm
void plotTiming(const vector<Stock>& stocks, float budget) {

    const int points = 5; // number of points on each line
    Vec x(points);
    Vec greedyTime(points);
    Vec knapsackTime(points);

    // Each point uses a bigger part of the list, the last one uses all of it
    for (int i = 0; i < points; i++) {

        int n = stocks.size() * (i + 1) / points;
        vector<Stock> part(stocks.begin(), stocks.begin() + n);
        x[i] = n;

        // Greedy is too fast to time once, so run it 1000 times and take the average
        auto start = chrono::steady_clock::now();
        for (int j = 0; j < 1000; j++)
            greedy(part, budget);
        auto end = chrono::steady_clock::now();
        greedyTime[i] = chrono::duration<double, milli>(end - start).count() / 1000;

        start = chrono::steady_clock::now();
        knapsack(part, budget);
        end = chrono::steady_clock::now();
        knapsackTime[i] = chrono::duration<double, milli>(end - start).count();

        cout << n << " stocks | Greedy: " << greedyTime[i] << " ms | Knapsack: " << knapsackTime[i] << " ms" << endl;
    }

    Plot2D plot;
    plot.xlabel("Number of stocks");
    plot.ylabel("Time (ms)");
    plot.ytics().logscale(10); // Log scale, or greedy looks like zero next to knapsack
    plot.grid().show();
    plot.legend().atOutsideRightTop(); // Move the legend out of the way of the data lines

    plot.drawCurveWithPoints(x, greedyTime).label("Greedy").lineColor("green").lineWidth(2);
    plot.drawCurveWithPoints(x, knapsackTime).label("Knapsack").lineColor("red").lineWidth(2);

    Figure fig    = {{plot}};
    Canvas canvas = {{fig}};
    canvas.size(1000, 500);
    canvas.show();
}

// ===============================================================
//  MAIN
// ===============================================================

int main() {

    vector<Stock> stocks;
    loadStocks("stocks.txt", stocks);

    int userchoice = 0;

    int terminate = 0;

    while (terminate == 0) {

        cout << "+------+----------------------------------+" << endl;
        cout << "| Case | Action                           |" << endl;
        cout << "+------+----------------------------------+" << endl;
        cout << "|  1   | View all assets                  |" << endl;
        cout << "|  2   | Add a stock                      |" << endl;
        cout << "|  3   | Run greedy                       |" << endl;
        cout << "|  4   | Run knapsack                     |" << endl;
        cout << "|  5   | Compare greedy and knapsack      |" << endl;
        cout << "|  6   | Plot single asset projection     |" << endl;
        cout << "|  7   | Plot full portfolio projection   |" << endl;
        cout << "|  8   | Save all assets                  |" << endl;
        cout << "|  9   | Plot expected value (EV)         |" << endl;
        cout << "| 10   | Plot Monte Carlo runs            |" << endl;
        cout << "| 11   | Plot time against stocks         |" << endl;
        cout << "+------+----------------------------------+" << endl;
        cout << "|  0   | Logout / Exit                    |" << endl;
        cout << "+------+----------------------------------+" << endl << endl;

        cout << "Choose your Action: ";
        cin  >> userchoice;

        switch (userchoice) {

            case 0: {
                terminate = 1;
                break;
            }

            case 1: {
                displayAllAssets(stocks);
                break;
            }

            case 2: {
                string name, code;
                float  pp, lo, hi, ch;

                cout << "Enter stock name     : "; cin >> name;
                cout << "Enter market code    : "; cin >> code;
                cout << "Enter purchase price : "; cin >> pp;
                cout << "Enter lower limit %  : "; cin >> lo;
                cout << "Enter upper limit %  : "; cin >> hi;
                cout << "Enter change %       : "; cin >> ch;

                stocks.push_back({name, pp, code, lo, hi, ch});
                break;
            }

            case 3: { // Run greedy on its own
                cout << "Enter budget (EGP): ";
                float budget = 0;
                cin  >> budget;

                vector<Stock> picked = greedy(stocks, budget);
                displayPortfolio(picked);
                askForGraph(picked);
                break;
            }

            case 4: { // Run knapsack on its own
                cout << "Enter budget (EGP): ";
                float budget = 0;
                cin  >> budget;

                vector<Stock> picked = knapsack(stocks, budget);
                displayPortfolio(picked);
                askForGraph(picked);
                break;
            }

            case 5: { // Run both on the same budget
                cout << "Enter budget (EGP): ";
                float budget = 0;
                cin  >> budget;

                compare(stocks, budget);
                break;
            }

            case 6: { // Trigger external sciplot library for single asset
                cout << "Enter ticker: ";
                string ticker;
                cin  >> ticker;
                const Stock* choosen = findAsset(stocks, ticker);

                if (choosen == nullptr) break;

                cout << "How many days would you like to simulate: ";
                int days = 0;
                cin  >> days;

                plotProjection(*choosen, days);
                break;
            }

            case 7: { // Trigger external sciplot library for whole portfolio
                cout << "How many days would you like to simulate: ";
                int days = 0;
                cin  >> days;

                // Only the first 10, because 200 lines on one graph is unreadable
                // Options 3 and 4 plot the picked stocks
                vector<Stock> first10(stocks.begin(), stocks.begin() + min<size_t>(10, stocks.size()));
                plotPortfolio(first10, days, false);
                break;
            }

            case 8: {
                saveAllAssets(stocks); // Trigger global file I/O save
                break;
            }

            case 9: { // Expected value line, no randomness
                cout << "Enter ticker: ";
                string ticker;
                cin  >> ticker;
                const Stock* choosen = findAsset(stocks, ticker);

                if (choosen == nullptr) break;

                cout << "How many days would you like to simulate: ";
                int days = 0;
                cin  >> days;

                plotExpected(*choosen, days);
                break;
            }

            case 10: { // Many random runs on one graph
                cout << "Enter ticker: ";
                string ticker;
                cin  >> ticker;
                const Stock* choosen = findAsset(stocks, ticker);

                if (choosen == nullptr) break;

                cout << "How many days would you like to simulate: ";
                int days = 0;
                cin  >> days;

                cout << "How many runs (50 or 100 works well): ";
                int runs = 0;
                cin  >> runs;

                plotMonteCarlo(*choosen, days, runs);
                break;
            }

            case 11: { // Time against number of stocks
                cout << "Enter budget (EGP): ";
                float budget = 0;
                cin  >> budget;

                plotTiming(stocks, budget);
                break;
            }

            default: {
                cout << "Invalid Choice" << endl;
                break;
            }
        }

    }
}
