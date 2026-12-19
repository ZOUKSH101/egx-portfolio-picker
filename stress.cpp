#include <iostream>
#include <vector>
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
//  ALGORITHMS (copy these three from main.cpp once they work)
// ===============================================================

vector<Stock> sortByChange(vector<Stock> stocks) {

    // your code here

    return stocks;
}

vector<Stock> greedy(const vector<Stock>& stocks, float budget) {

    vector<Stock> picked;

    // your code here

    return picked;
}

vector<Stock> knapsack(const vector<Stock>& stocks, float budget) {

    vector<Stock> picked;

    // your code here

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
        for (int j = 0; j < 5; j++)
            greedy(part, budget);
        auto end = chrono::steady_clock::now();
        greedyX.push_back(n);
        greedyTime.push_back(chrono::duration<double, milli>(end - start).count() / 5);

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
