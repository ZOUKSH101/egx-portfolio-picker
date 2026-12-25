#include <iostream>
#include <vector>
#include <algorithm> // shuffle, for the random portfolio
#include <random>   // random number generator
#include <chrono>   // timing the algorithms
#include <cmath>    // llround, for counting money in whole numbers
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

// ===============================================================
//  UTILITIES
// ===============================================================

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

// Renders the whole portfolio as one line: the total value of every picked stock added up each day
// Either one random run or the expected value (EV)
void plotPortfolio(const vector<Stock>& stocks, int days, bool ev) {

    Plot2D plot;
    plot.xlabel("Day");
    plot.ylabel("Portfolio value (EGP)");
    plot.xrange(0.0, (double)days);
    plot.grid().lineColor("gray").lineWidth(1).show();
    plot.legend().atOutsideRightTop(); // Move the legend out of the way of the data line

    Vec    x       = linspace(0, days, days);
    Vec    total(days + 1);
    float* returns = new float[days + 1];

    // Simulate every stock, then add them all up into one line
    total = 0.0;
    for (const Stock& stock : stocks) {
        if (ev)
            expectedreturn(stock, days + 1, returns);  // no randomness
        else
            simulatedreturn(stock, days + 1, returns); // one random run

        for (int j = 0; j <= days; j++)
            total[j] += returns[j];
    }

    plot.drawCurve(x, total)
        .label(ev ? "Portfolio EV" : "Portfolio, one random run")
        .lineColor(ev ? "red" : "blue")
        .lineWidth(3);

    delete[] returns;

    Figure fig    = {{plot}};
    Canvas canvas = {{fig}};
    canvas.title("Portfolio Overview");
    canvas.size(1000, 500);
    canvas.show();
}

// Monte Carlo on the whole portfolio: each gray line is the total value of all the picked stocks
void plotPortfolioMonteCarlo(const vector<Stock>& picked, int days, int runs) {

    Plot2D plot;
    plot.xlabel("Day");
    plot.ylabel("Portfolio value (EGP)");
    plot.xrange(0.0, (double)days);
    plot.grid().show();
    plot.legend().atOutsideRightTop();

    Vec    x       = linspace(0, days, days);
    Vec    total(days + 1);
    float* returns = new float[days + 1];

    // Each run simulates every stock, then adds them all up
    for (int i = 0; i < runs; i++) {
        total = 0.0;

        for (const Stock& stock : picked) {
            simulatedreturn(stock, days + 1, returns);
            for (int j = 0; j <= days; j++)
                total[j] += returns[j];
        }

        plot.drawCurve(x, total).labelNone().lineColor("gray").lineWidth(1);
    }

    // Drawn last so it sits on top of the runs
    total = 0.0;
    for (const Stock& stock : picked) {
        expectedreturn(stock, days + 1, returns);
        for (int j = 0; j <= days; j++)
            total[j] += returns[j];
    }

    plot.drawCurve(x, total).label("Portfolio EV").lineColor("red").lineWidth(3);

    delete[] returns;

    Figure fig    = {{plot}};
    Canvas canvas = {{fig}};
    canvas.size(1000, 500);
    canvas.show();
}

// Adds up one run of every picked stock into total (ev = true uses the mean, no randomness)
void portfolioRun(const vector<Stock>& picked, int days, bool ev, float returns[], Vec& total) {
    total = 0.0;
    for (const Stock& stock : picked) {
        if (ev)
            expectedreturn(stock, days + 1, returns);
        else
            simulatedreturn(stock, days + 1, returns);

        for (int j = 0; j <= days; j++)
            total[j] += returns[j];
    }
}

// Draws one portfolio on its own graph: 'runs' random futures in a light colour, then the EV line on top
// Saves each run's profit, and tracks the lowest and highest value so both graphs can share one scale
void drawPortfolioRuns(Plot2D& plot, const vector<Stock>& picked, string name, int days, int runs, bool showEV,
                       string runColor, string evColor, vector<double>& profits, double& low, double& high) {

    Vec    x = linspace(0, days, days);
    Vec    total(days + 1);
    float* returns = new float[days + 1];

    for (int i = 0; i < runs; i++) {
        portfolioRun(picked, days, false, returns, total);

        if (runs == 1) // a single run gets a name in the legend
            plot.drawCurve(x, total).label(name + " run").lineColor(evColor).lineWidth(2);
        else
            plot.drawCurve(x, total).labelNone().lineColor(runColor).lineWidth(1);

        // Profit = value on the last day minus what was paid on day 0
        profits.push_back(total[days] - total[0]);
        low  = min(low,  total.min());
        high = max(high, total.max());
    }

    // Drawn last so it sits on top of the runs
    if (showEV) {
        portfolioRun(picked, days, true, returns, total);
        plot.drawCurve(x, total).label(name + " EV").lineColor(evColor).lineWidth(3);
        low  = min(low,  total.min());
        high = max(high, total.max());
    }

    delete[] returns;
}

// Greedy and knapsack side by side, each on its own graph with the same scale
// Both start near the same value (the budget), so on one graph the lines sit on top of each other
// runs = 1 is one random future, showEV only is the expected value, runs > 1 with EV is Monte Carlo
// Monte Carlo also prints the average profit and how often each portfolio came out ahead,
// with the random portfolio as the baseline to beat
void plotCompare(const vector<Stock>& greedyPicks, const vector<Stock>& knapsackPicks,
                 const vector<Stock>& randomPicks, int days, int runs, bool showEV) {

    Plot2D greedyPlot, knapsackPlot;
    vector<double> greedyProfits, knapsackProfits;
    double low = 1e30, high = -1e30; // shared scale, so a bigger line really is bigger

    drawPortfolioRuns(greedyPlot,   greedyPicks,   "Greedy",   days, runs, showEV, "light-green", "dark-green", greedyProfits,   low, high);
    drawPortfolioRuns(knapsackPlot, knapsackPicks, "Knapsack", days, runs, showEV, "light-pink",  "red",        knapsackProfits, low, high);

    Plot2D* plots[] = { &greedyPlot, &knapsackPlot };
    for (Plot2D* plot : plots) {
        plot->xlabel("Day");
        plot->ylabel("Portfolio value (EGP)");
        plot->xrange(0.0, (double)days);
        plot->yrange(low, high);
        plot->grid().show();
        plot->legend().atTopLeft();
    }

    if (runs > 1) {
        // Random portfolio isn't drawn, it's only the baseline for the numbers
        vector<double> randomProfits;
        Vec    total(days + 1);
        float* returns = new float[days + 1];
        for (int i = 0; i < runs; i++) {
            portfolioRun(randomPicks, days, false, returns, total);
            randomProfits.push_back(total[days] - total[0]);
        }
        delete[] returns;

        double greedySum = 0, knapsackSum = 0, randomSum = 0;
        int    knapsackBeatsGreedy = 0, knapsackBeatsRandom = 0, greedyBeatsRandom = 0;

        for (int i = 0; i < runs; i++) {
            greedySum   += greedyProfits[i];
            knapsackSum += knapsackProfits[i];
            randomSum   += randomProfits[i];

            if (knapsackProfits[i] > greedyProfits[i]) knapsackBeatsGreedy++;
            if (knapsackProfits[i] > randomProfits[i]) knapsackBeatsRandom++;
            if (greedyProfits[i]   > randomProfits[i]) greedyBeatsRandom++;
        }

        cout << endl << "=== Monte Carlo (" << runs << " runs, " << days << " days) ===" << endl;
        cout << fixed << setprecision(3);
        cout << "Average greedy profit   : " << greedySum   / runs << " EGP" << endl;
        cout << "Average knapsack profit : " << knapsackSum / runs << " EGP" << endl;
        cout << "Average random profit   : " << randomSum   / runs << " EGP" << endl << endl;
        cout << "Knapsack beat greedy in " << knapsackBeatsGreedy << " of " << runs << " runs ("
             << 100.0 * knapsackBeatsGreedy / runs << "%)" << endl;
        cout << "Knapsack beat random in " << knapsackBeatsRandom << " of " << runs << " runs ("
             << 100.0 * knapsackBeatsRandom / runs << "%)" << endl;
        cout << "Greedy beat random in   " << greedyBeatsRandom   << " of " << runs << " runs ("
             << 100.0 * greedyBeatsRandom / runs << "%)" << endl;
        cout << defaultfloat << setprecision(6); // back to normal printing
    }

    Figure fig    = {{greedyPlot, knapsackPlot}}; // one row, two graphs
    Canvas canvas = {{fig}};
    canvas.title("Greedy vs Knapsack");
    canvas.size(1400, 500);
    canvas.show();
}

// ===============================================================
//  ALGORITHMS
//  Rule: max one share per company, so each stock is either taken or not (0/1)
//  Cost = purchase_price      Profit = purchase_price * change_percent / 100
//  main() asks for the budget once, runs greedy and knapsack straight away, times both
//  and keeps the two portfolios, so every menu option reuses them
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

// Random portfolio: what someone picking with no plan would buy
// Shuffles a copy of the list, then buys every stock that still fits in the budget
// Doesn't look at change_percent at all, that's the point, it's the baseline to beat
vector<Stock> randomPortfolio(vector<Stock> stocks, float budget) {

    mt19937 rng(random_device{}());
    shuffle(stocks.begin(), stocks.end(), rng);

    vector<Stock> picked;
    float spent = 0;

    for (const Stock& stock : stocks) {
        if (spent + stock.purchase_price <= budget) {
            picked.push_back(stock);
            spent += stock.purchase_price;
        }
    }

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
    cout << "Simulation graph? (1 = random run, 2 = EV, 3 = Monte Carlo, 0 = no): ";
    cin  >> choice;

    if (choice < 1 || choice > 3) return;

    cout << "How many days would you like to simulate: ";
    int days = 0;
    cin  >> days;

    if (choice == 3) { // whole portfolio, many runs
        cout << "How many runs (50 or 100 works well): ";
        int runs = 0;
        cin  >> runs;

        plotPortfolioMonteCarlo(picked, days, runs);
        return;
    }

    plotPortfolio(picked, days, choice == 2);
}

// Adds up the cost and expected profit (EGP a day) of a portfolio
void portfolioTotals(const vector<Stock>& picked, float& cost, float& profit) {
    cost = 0, profit = 0;
    for (const Stock& stock : picked) {
        cost   += stock.purchase_price;
        profit += stock.purchase_price * stock.change_percent / 100;
    }
}

// Compares the portfolios main() already filled: table first, then a graph with greedy and knapsack side by side
void compare(const vector<Stock>& greedyPicks, const vector<Stock>& knapsackPicks,
             const vector<Stock>& randomPicks, double greedyTime, double knapsackTime) {

    float greedyCost, greedyProfit, knapsackCost, knapsackProfit, randomCost, randomProfit;
    portfolioTotals(greedyPicks,   greedyCost,   greedyProfit);
    portfolioTotals(knapsackPicks, knapsackCost, knapsackProfit);
    portfolioTotals(randomPicks,   randomCost,   randomProfit);

    cout << endl << "=== Comparison ===" << endl;
    cout << left  << setw(20) << "" << right << setw(12) << "Greedy" << setw(12) << "Knapsack" << setw(12) << "Random" << endl;
    cout << left  << setw(20) << "Stocks picked"
         << right << setw(12) << greedyPicks.size() << setw(12) << knapsackPicks.size() << setw(12) << randomPicks.size() << endl;
    cout << fixed << setprecision(3);
    cout << left  << setw(20) << "Cost (EGP)"
         << right << setw(12) << greedyCost   << setw(12) << knapsackCost   << setw(12) << randomCost   << endl;
    cout << left  << setw(20) << "Profit (EGP/day)"
         << right << setw(12) << greedyProfit << setw(12) << knapsackProfit << setw(12) << randomProfit << endl;
    cout << left  << setw(20) << "Time (ms)"
         << right << setw(12) << greedyTime   << setw(12) << knapsackTime   << endl << endl;

    if (knapsackProfit > 0) // nothing picked means nothing to compare
        cout << "Greedy missed " << knapsackProfit - greedyProfit << " EGP a day ("
             << (knapsackProfit - greedyProfit) / knapsackProfit * 100 << "%)" << endl;

    cout << defaultfloat << setprecision(6); // back to normal printing

    int choice = 0;
    cout << endl << "Graph? (1 = random run, 2 = EV, 3 = Monte Carlo, 0 = no): ";
    cin  >> choice;

    if (choice < 1 || choice > 3) return;

    cout << "How many days would you like to simulate: ";
    int days = 0;
    cin  >> days;
    if (days < 1) return;

    int runs = 1;
    if (choice == 2) runs = 0;      // EV only, no random runs
    if (choice == 3) {
        cout << "How many runs (50 or 100 works well): ";
        cin  >> runs;
        if (runs < 2) return;
    }

    plotCompare(greedyPicks, knapsackPicks, randomPicks, days, runs, choice != 1);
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

        auto start = chrono::steady_clock::now();
        greedy(part, budget);
        auto end = chrono::steady_clock::now();
        greedyTime[i] = chrono::duration<double, milli>(end - start).count();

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

    // Budget is asked once, then both algorithms run straight away and fill their portfolios
    // Every option below uses these portfolios, so nothing has to be run twice
    float budget = 0;
    while (budget <= 0) {
        cout << "Enter budget (EGP): ";
        if (!(cin >> budget)) return 0; // typed letters or closed the input
    }

    // Prices in stocks.txt are whole piasters, so the budget is too: round it down to the piaster
    // (1021.059 becomes 1021.05), so neither algorithm can spend a fraction of a piaster too much
    budget = (llround(budget * 1000.0) / 10) / 100.0f;
    if (budget <= 0) {
        cout << "Budget is under one piaster, nothing can be bought." << endl;
        return 0;
    }

    auto start = chrono::steady_clock::now();
    vector<Stock> greedyPicks = greedy(stocks, budget);
    auto end = chrono::steady_clock::now();
    double greedyTime = chrono::duration<double, milli>(end - start).count();

    start = chrono::steady_clock::now();
    vector<Stock> knapsackPicks = knapsack(stocks, budget);
    end = chrono::steady_clock::now();
    double knapsackTime = chrono::duration<double, milli>(end - start).count();

    // Random picks are the baseline: what you get with no algorithm at all
    vector<Stock> randomPicks = randomPortfolio(stocks, budget);

    cout << fixed << setprecision(3);
    cout << "Greedy took   " << greedyTime   << " ms, picked " << greedyPicks.size()   << " stocks" << endl;
    cout << "Knapsack took " << knapsackTime << " ms, picked " << knapsackPicks.size() << " stocks" << endl << endl;
    cout << defaultfloat << setprecision(6); // back to normal printing

    int userchoice = 0;

    int terminate = 0;

    while (terminate == 0) {

        cout << "+------+----------------------------------+" << endl;
        cout << "| Case | Action                           |" << endl;
        cout << "+------+----------------------------------+" << endl;
        cout << "|  1   | All stocks: see stocks.txt       |" << endl;
        cout << "|  2   | View greedy portfolio            |" << endl;
        cout << "|  3   | View knapsack portfolio          |" << endl;
        cout << "|  4   | View random portfolio            |" << endl;
        cout << "|  5   | Compare greedy and knapsack      |" << endl;
        cout << "|  6   | Plot time against stocks         |" << endl;
        cout << "+------+----------------------------------+" << endl;
        cout << "|  0   | Logout / Exit                    |" << endl;
        cout << "+------+----------------------------------+" << endl << endl;

        cout << "Choose your Action: ";
        if (!(cin >> userchoice)) break; // input closed

        switch (userchoice) {

            case 0: {
                terminate = 1;
                break;
            }

            case 1: { // The full list is in the files, not printed here
                cout << "All " << stocks.size() << " stocks are in stocks.txt (price, ticker and daily change)." << endl;
                cout << "Two years of daily prices are in data/egx-daily-changes.xlsx." << endl;
                break;
            }

            case 2: { // Greedy portfolio, filled at the start
                cout << endl << "=== Greedy Portfolio ===" << endl;
                displayPortfolio(greedyPicks);
                askForGraph(greedyPicks);
                break;
            }

            case 3: { // Knapsack portfolio, filled at the start
                cout << endl << "=== Knapsack Portfolio ===" << endl;
                displayPortfolio(knapsackPicks);
                askForGraph(knapsackPicks);
                break;
            }

            case 4: { // Random portfolio, the baseline
                cout << endl << "=== Random Portfolio ===" << endl;
                displayPortfolio(randomPicks);
                askForGraph(randomPicks);
                break;
            }

            case 5: { // Greedy vs knapsack, with random as the baseline
                compare(greedyPicks, knapsackPicks, randomPicks, greedyTime, knapsackTime);
                break;
            }

            case 6: { // Time against number of stocks, same budget as the start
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
