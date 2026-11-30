
# DemandIQ – Retail Replenishment & Promotion Planner

**A C17-based retail inventory management and decision-support system featuring demand forecasting, automated replenishment planning, and promotion optimisation.**

## Overview

DemandIQ is a retail inventory and promotion planning application developed using C17. It helps retailers make informed inventory decisions by analysing historical sales data, forecasting product demand, calculating replenishment requirements, and optimising promotional campaigns under a given budget.

The application provides both a Command-Line Interface (CLI) and a desktop Graphical User Interface (GUI) built using GTK 3.

## Features

- **Inventory Management:** Add, update, delete, search, and manage product records.
- **Demand Forecasting:** Predict future product demand using the Moving Average algorithm.
- **Automated Replenishment:** Calculate recommended stock quantities based on forecast demand, lead time, safety stock, and available inventory.
- **Promotion Optimisation:** Select profitable promotional campaigns using Greedy and 0/1 Knapsack Dynamic Programming algorithms.
- **Inventory Ranking:** Sort products according to daily demand using Merge Sort.
- **CSV Data Management:** Load and save inventory and historical sales records using CSV files.
- **Interactive Dashboard:** Access inventory information and application features through a GTK-based desktop interface.
- **CLI Support:** Execute application operations through the command line.

## Algorithms & Data Structures

DemandIQ implements fundamental Design and Analysis of Algorithms (DAA) concepts to solve practical retail management problems.

| Algorithm | Application | Time Complexity |
|---|---|---|
| Linear Search | Product lookup by ID | O(n) |
| Merge Sort | Ranking products by demand | O(n log n) |
| Moving Average | Demand forecasting | O(k) |
| Replenishment Calculation | Stock requirement calculation | O(1) |
| Greedy Algorithm | Promotion selection | O(p²) |
| 0/1 Knapsack (Dynamic Programming) | Budget-constrained promotion optimisation | O(pB) |

### Complexity Variables

- `n` – Number of products
- `k` – Number of sales observations used for forecasting
- `p` – Number of available promotions
- `B` – Integer promotion budget

### 1. Demand Forecasting – Moving Average

The system uses historical sales observations to estimate future daily demand.

**Formula:**

```text
Forecast = Sum of the last k sales observations / k
```

The forecast is subsequently used by the replenishment planner.

### 2. Inventory Replenishment

The recommended order quantity is calculated using:

```text
Order Quantity = max(0, ceil((Forecast × Lead Time)
                    + Safety Stock
                    - Current Stock
                    - Stock on Order))
```

Where:

- `Forecast` = Forecasted daily demand
- `Lead Time` = Supplier delivery time
- `Safety Stock` = Minimum additional stock maintained
- `Current Stock` = Available inventory
- `Stock on Order` = Existing incoming inventory

### 3. Promotion Optimisation

Two approaches are implemented:

**Greedy Algorithm**
- Calculates the expected profit-to-cost ratio of promotions.
- Prioritises promotions with higher ratios.
- Selects promotions while respecting the available budget.
- Provides a heuristic solution to the 0/1 selection problem.

**Dynamic Programming – 0/1 Knapsack**
- Uses a bottom-up DP table.
- Evaluates possible promotion combinations.
- Maximises total expected profit within the available budget.
- Finds an optimal solution for the standard 0/1 Knapsack formulation.

## Technology Stack

| Technology | Purpose |
|---|---|
| C17 | Core application and algorithm implementation |
| GTK 3 | Desktop graphical user interface |
| CMake | Build configuration and project management |
| GCC | C compiler |
| CSV | Inventory and sales data storage |

## Project Structure

```text
DemandIQ/
│
├── CMakeLists.txt
│
├── include/
│   └── product.h
│
├── src/
│   ├── main.c
│   ├── product.c
│   └── gui_main.c
│
├── tests/
│   └── test_demandiq.c
│
├── data/
│   ├── products.csv
│   └── sales.csv
│
└── README.md
```

## Installation & Setup

### Prerequisites

Make sure the following dependencies are installed:

- GCC with C17 support
- CMake
- GTK 3 development libraries
- pkg-config
- Make

### Linux / Ubuntu Setup

Install the required dependencies:

```bash
sudo apt update

sudo apt install build-essential cmake pkg-config libgtk-3-dev
```

### Clone the Repository

```bash
git clone https://github.com/YOUR-USERNAME/DemandIQ.git

cd DemandIQ
```

### Build the Project

```bash
cmake -S . -B build

cmake --build build
```

After successful compilation, locate the generated executable inside the `build` directory and run the desired CLI or GUI application.

## Testing

DemandIQ includes a dedicated test suite covering important application components.

The tests cover:

- Moving Average calculations
- Replenishment quantity calculations
- Merge Sort
- Promotion selection
- Linear Search
- CSV record validation
- Valid and invalid input handling

Run the test suite using:

```bash
cd build

ctest --output-on-failure
```

## Project Objectives

The primary objectives of DemandIQ are:

1. Apply searching and sorting algorithms to inventory management.
2. Implement demand forecasting using historical sales data.
3. Automate stock replenishment calculations.
4. Compare Greedy and Dynamic Programming optimisation techniques.
5. Develop a functional desktop application using C17 and GTK 3.
6. Demonstrate modular programming, file handling, and software testing.

## Future Enhancements

- Machine Learning-based demand forecasting.
- Seasonal demand and trend analysis.
- Supplier performance and lead-time analysis.
- Database integration for scalable inventory storage.
- Interactive analytics and visual reporting.
- Multi-store inventory synchronisation.
- Advanced promotion and pricing optimisation.

## Author

**Sanchit Arora**

B.Tech – Computer Science and Engineering (AI/ML)  
UPES, Dehradun

## License

This project is developed for academic and educational purposes. Add an appropriate open-source license before permitting reuse or redistribution.
