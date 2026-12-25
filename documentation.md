# EGX portfolio picker

## Problem statement

Building a stock portfolio is an optimization problem. With a fixed budget in EGP, we want to pick the EGX stocks that give the highest expected profit per day, buying at most one share of each company. This makes it a 0/1 knapsack problem: the budget is the capacity, each stock is an item, its price is the weight, and its value is the price multiplied by its mean daily change.

To estimate each stock's value we use two years of historical price data. For every stock we calculate the mean daily change and its standard deviation. Using the mean instead of a guess lowers the risk of a bad pick, and we test this by comparing our portfolios against a randomly picked one. It does not lower how much the chosen stocks move from day to day, because the picking only looks at the mean. We measure that second kind of risk afterwards, with a Monte Carlo simulation that uses each stock's standard deviation. The one share rule stops the program from buying the same stock twice, but it does not spread the money out.

The second part of the problem is the cost of finding the answer: how long it takes, how much memory it needs, and whether we are willing to risk missing the best answer to save that cost. We compare two algorithms. Greedy sorts the stocks by daily change with merge sort and buys down the list until the money runs out. It runs in O(n log n) but can miss the best mix, because a cheap stock with a high percentage earns almost nothing when you can only buy one share. 0/1 knapsack, solved with dynamic programming, always finds the best mix, but it needs O(n × B) time and memory, where B is the budget in piasters, so it gets much slower and bigger as the budget and the number of stocks grow.

## Data

Our data is two years of daily prices of Egyptian Exchange (EGX) stocks, downloaded from Yahoo Finance and kept in `data/egx-daily-changes.xlsx`. It covers 206 stocks from 18 December 2024 to 16 December 2026, which is 477 trading days and 93,650 rows.

From this we built `stocks.txt`, which the program reads when it starts. Each line is one stock: the company name, its latest closing price in EGP, its ticker, the mean daily change minus one standard deviation, the mean plus one standard deviation, and the mean daily change, all in percent. The program uses the price as the stock's cost and the mean daily change to work out its expected profit. The two limits are only used to make the random daily moves in the simulations. Prices are in whole piasters, because knapsack's table has one column per piaster. 18 stocks had a price with three decimals, such as 0.324 EGP, and we rounded those up to the next piaster (0.33 EGP), so no stock looks cheaper than it really is. The program also rounds the budget the user types down to the piaster, so neither algorithm can spend more than the budget.

23 of the 206 stocks have a mean daily change of zero or less. Neither algorithm buys them, since they are not expected to make money.

For the speed test we use a second file, `world.txt`, with 47,252 stocks from the EGX and 86 other exchanges, priced in EGP. It is only there to see how the two algorithms scale with far more stocks, and it is not used for real picks.

## The program

The program is a C++ console app (`main.cpp`). When it starts, it loads `stocks.txt` and asks for a budget once. It then runs greedy and knapsack straight away, times them both, and keeps the two portfolios, so every menu option reuses them and nothing runs twice.

It also builds a random portfolio as a baseline. It shuffles the stocks and buys every one that still fits in the budget, without looking at the daily change at all. This is what someone with no plan would buy, and it is the result both algorithms have to beat.

| Option | What it does |
|---|---|
| 1 | Points to `stocks.txt` and the Excel file, where all 206 stocks can be looked through |
| 2 | Shows the greedy portfolio |
| 3 | Shows the knapsack portfolio |
| 4 | Shows the random portfolio |
| 5 | Compares greedy, knapsack and random |
| 6 | Plots run time against the number of stocks |
| 0 | Exits |

Each portfolio is shown as a table of tickers, prices and daily changes, with the total cost and the expected profit per day. After options 2, 3 and 4 the program offers three graphs of the portfolio over a number of days the user chooses:

- **Random run:** each day, every stock moves by a random amount between its mean minus one standard deviation and its mean plus one standard deviation. The stocks are added up and drawn as one line, the value of the whole portfolio.
- **Expected value:** every stock grows by its mean daily change each day, with no randomness. Again the whole portfolio is one line.
- **Monte Carlo:** the random run is repeated many times (50 to 100 works well) for the whole portfolio. Each gray line is the total value of the portfolio in one run, and the red line is the expected value. The spread of the gray lines shows how much the outcome can swing.

Option 5 prints a table with the number of stocks, total cost, expected profit and run time of each portfolio, and how much profit greedy missed compared to knapsack. It then draws greedy and knapsack side by side on the same scale. With Monte Carlo, it also prints the average profit of each portfolio and how often knapsack beat greedy, knapsack beat random, and greedy beat random.

Option 6 runs both algorithms on 20%, 40%, 60%, 80% and 100% of the stocks with the same budget and plots their run times on a log scale, since greedy would look like zero next to knapsack on a normal scale.

The graphs are drawn with sciplot, an open source C++ library (MIT licence) that sends the plots to gnuplot. It only draws the graphs. Merge sort, greedy and knapsack are written by hand, with no library function doing the work.

## Stress test

`stress.cpp` shows how far each algorithm can go as the problem gets bigger. Knapsack's table has one row per stock and one column per piaster of budget, so it needs O(n × B) time and memory, where B is the budget in piasters, so a bigger budget makes the table grow too.

The test uses `world.txt`, which has 47,252 stocks: the 206 EGX stocks plus 47,046 from 86 other exchanges. The biggest are Tokyo (3,754), India's NSE (3,241), NASDAQ (3,010), Shenzhen (2,923) and Korea (2,637). It starts with 500 stocks and doubles the number each round, timing both algorithms and plotting their run times on log scales.

Greedy gets through the whole list. Knapsack stops once its table would need more than 4 GB, which we set as a limit so the PC does not freeze. Even without that limit it could not finish: at a 1000 EGP budget, the full list needs 47,252 × 100,000 × 8 bytes, about 37.8 GB, which is more than a 32 GB machine has.

## Roles and contributions

| Member | ID | Role |
|---|---|---|
| Ziad Ahmed Fayed | 24-101036 | Team leader. Project idea and approval, the EGX data (`stocks.txt` and the Excel file), the program frame, menu and portfolio display, the comparison, all graphs and the Monte Carlo simulation, the stress test (`stress.cpp`, `world.txt`), and the slides |
| Ahmed Amir Anwar | 24-101432 | Merge sort (`sortByChange`), and putting the team's code together into one file |
| Mariam Mahmoud | 24-101348 | Greedy algorithm (`greedy`) |
| Yehia Ahmed Galal | 24-101005 | 0/1 knapsack with dynamic programming (`knapsack`) |
