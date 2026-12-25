# EGX portfolio picker

CSE221 final project. Give it a budget and it picks which Egyptian stocks to buy, two ways: greedy and 0/1 knapsack. Then it compares them.

Rule: at most one share per company.

## Files

| File | What it is |
|---|---|
| `main.cpp` | The project |
| `stocks.txt` | 206 EGX stocks. Each line: name, price, ticker, mean - s, mean + s, mean daily change (all in %) |
| `stress.cpp` | Separate speed test, runs until knapsack needs too much memory |
| `world.txt` | 47,252 stocks from the EGX and 86 other exchanges, for `stress.cpp` only. Don't use it for real picks |
| `data/egx-daily-changes.xlsx` | Two years of daily EGX prices. The numbers in `stocks.txt` come from here |
| `sciplot/` | Graph library (MIT licence). Keep it next to the `.cpp` files |
| `documentation.pdf` | The project documentation (`documentation.md` is its source) |
| `setup-guide.html` | How to install gnuplot and set up sciplot in Code::Blocks |

## Setup

1. Install [gnuplot](http://www.gnuplot.info/) and tick "add to PATH" in the installer. The graphs need it. `setup-guide.html` walks through it step by step, with screenshots.
2. Build with C++17, from this folder:

```
g++ -std=c++17 main.cpp -o main
g++ -std=c++17 stress.cpp -o stress
```

3. Run it from this folder too, so it finds the `.txt` files.

Build one file at a time. Both have their own `main()`, so don't put them in the same Code::Blocks project.

## Check

With a 300 EGP budget, greedy picks 14 stocks for 1.326 EGP a day and knapsack 5 stocks for 1.405.
