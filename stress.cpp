#include <iostream>
#include <vector>
#include <algorithm> // min, used by the merge sort
#include <cmath>     // round and llround, for counting money in whole numbers
#include <chrono>   // timing the algorithms
#include <fstream>  //  reading and writing to .txt files
#include "sciplot/sciplot.hpp" // External library used for rendering 2D graphs

using namespace std;
using namespace sciplot;

// Stress test: runs greedy and knapsack on stocks from every market we could get (world.txt)
// Separate from main.cpp, which is the real EGX project

struct Stock {
    string name;            // kept in the data, but everything uses the ticker (market_code)
    float  purchase_price;
    string market_code;
    float  lower_limit;
    float  upper_limit;
    float  change_percent;
};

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

// ===============================================================
//  ALGORITHMS (same as main.cpp, if you change one, change both)
// ===============================================================

// sortByChange(stocks)
// Sorts the stocks by change_percent, highest first. Greedy needs this order.
// Uses merge sort (O(n log n)), not the library sort().
// Takes a copy of the list, so the order in the main list doesn't change.
vector<Stock> sortByChange(vector<Stock> stocks) {

    const size_t n = stocks.size();
    vector<Stock> temp(n);
    for (size_t width = 1; width < n; width *= 2) {
        for (size_t left = 0; left < n; left += 2 * width) {
            const size_t mid = min(left + width, n);
            const size_t right = min(left + 2 * width, n);
            size_t i = left, j = mid, k = left;
            while (i < mid && j < right) {
                if (stocks[i].change_percent >= stocks[j].change_percent) temp[k++] = stocks[i++];
                else temp[k++] = stocks[j++];
            }
            while (i < mid) temp[k++] = stocks[i++];
            while (j < right) temp[k++] = stocks[j++];
        }
        stocks.swap(temp);
    }

    return stocks;
}

// greedy(stocks, budget)
// Goes down the sorted list and buys every stock that still fits in the budget.
// Skips any stock with change_percent of 0 or less.
// Fast, but can miss the best mix. O(n log n) because of the sort.
// Counts money in whole units of 0.001 EGP, because subtracting floats drifts and can
// wrongly reject a stock that fits exactly. Not piasters: some prices have 3 decimals (0.324).
vector<Stock> greedy(const vector<Stock>& stocks, float budget) {

    vector<Stock> picked;

    vector<Stock> sorted = sortByChange(stocks);
    long long remaining = llround(budget * 1000.0);
    for (const Stock& stock : sorted) {
        if (stock.change_percent <= 0) break;
        long long cost = llround(stock.purchase_price * 1000.0);
        if (cost <= remaining) {
            picked.push_back(stock);
            remaining -= cost;
        }
    }


    return picked;
}

// knapsack(stocks, budget)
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

    int n = stocks.size();
    int W = round(budget * 100); // convert budget to piasters (whole numbers)

    if (n == 0 || W <= 0) return picked;

    // 1. Create the DP table: dp[i][w] = max profit using first i stocks with w piasters
    vector<vector<double>> dp(n + 1, vector<double>(W + 1, 0.0));

    // 2. Fill the table
    for (int i = 1; i <= n; i++) {
        int    cost   = round(stocks[i - 1].purchase_price * 100);
        double profit = stocks[i - 1].purchase_price * stocks[i - 1].change_percent / 100.0;

        for (int w = 0; w <= W; w++) {
            dp[i][w] = dp[i - 1][w]; // Option 1: skip this stock

            // Option 2: take this stock (only if profitable and it fits in budget w)
            if (stocks[i - 1].change_percent > 0 && cost > 0 && cost <= w) {
                double take = dp[i - 1][w - cost] + profit;
                if (take > dp[i][w])
                    dp[i][w] = take;
            }
        }
    }

    // 3. Backtrack to find which stocks were picked
    int w = W;
    for (int i = n; i >= 1; i--) {
        if (dp[i][w] != dp[i - 1][w]) { // value changed -> we took stock i
            picked.push_back(stocks[i - 1]);
            w -= (int)round(stocks[i - 1].purchase_price * 100);
        }
    }

    return picked;
}

// ===============================================================
//  STRESS TEST
// ===============================================================

// Stress test: doubles the number of stocks until knapsack needs too much memory
// Greedy keeps going until it has done the whole list
void stressTest(const vector<Stock>& stocks, float budget) {

    const double maxGB = 4; // stop knapsack here, so it doesn't freeze the PC
    bool   dead  = false;
    int    total = stocks.size();
    vector<double> greedyX, greedyTime, knapsackX, knapsackTime;

    for (int n = min(500, total); n > 0; n = (n == total) ? 0 : min(n * 2, total)) {

        vector<Stock> part(stocks.begin(), stocks.begin() + n);

        auto start = chrono::steady_clock::now();
        greedy(part, budget);
        auto end = chrono::steady_clock::now();
        greedyX.push_back(n);
        greedyTime.push_back(chrono::duration<double, milli>(end - start).count());

        cout << n << " stocks | Greedy: " << greedyTime.back() << " ms | Knapsack: ";

        // Size of the dp table: stocks * piasters * 8 bytes (one double)
        double gb = (double)n * budget * 100 * sizeof(double) / 1e9;

        if (gb > maxGB) {
            cout << (dead ? "dead" : "DIED") << ", the table needs " << gb << " GB" << endl;
            dead = true;
            continue;
        }

        start = chrono::steady_clock::now();
        knapsack(part, budget);
        end = chrono::steady_clock::now();
        knapsackX.push_back(n);
        knapsackTime.push_back(chrono::duration<double, milli>(end - start).count());

        cout << knapsackTime.back() << " ms, the table needs " << gb << " GB" << endl;
    }

    Plot2D plot;
    plot.xlabel("Number of stocks");
    plot.ylabel("Time (ms)");
    plot.xtics().logscale(10); // Both axes are log scale, the numbers get huge
    plot.ytics().logscale(10);
    plot.grid().show();
    plot.legend().atOutsideRightTop(); // Move the legend out of the way of the data lines

    plot.drawCurveWithPoints(greedyX, greedyTime).label("Greedy").lineColor("green").lineWidth(2);

    if (!knapsackX.empty()) // a big enough budget kills knapsack on the first step
        plot.drawCurveWithPoints(knapsackX, knapsackTime).label("Knapsack").lineColor("red").lineWidth(2);

    Figure fig    = {{plot}};
    Canvas canvas = {{fig}};
    canvas.size(1000, 500);
    canvas.show();
}

// ===============================================================
//  MAIN
// ===============================================================

int main() {

    vector<Stock> world;
    loadStocks("world.txt", world);
    cout << world.size() << " stocks loaded" << endl;

    if (world.empty()) return 0;

    cout << "Enter budget (EGP): ";
    float budget = 0;
    cin  >> budget;

    stressTest(world, budget);
}
