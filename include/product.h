
#ifndef DEMANDIQ_PRODUCT_H
#define DEMANDIQ_PRODUCT_H

/* =========================================================
   DEMANDIQ - CORE DATA STRUCTURES AND FUNCTION DECLARATIONS
   Language: C17
   ========================================================= */

#define MAX_NAME_LENGTH 100
#define MAX_PRODUCTS 100
#define MAX_SALES_DAYS 30
#define MAX_PROMOTIONS 50

/* =========================================================
   PRODUCT
   ========================================================= */

typedef struct
{
    int product_id;
    char name[MAX_NAME_LENGTH];

    double price;

    int current_stock;
    int on_order;

    double daily_demand;

    int lead_time;
    int safety_stock;

} Product;

/* =========================================================
   PRODUCT COLLECTION
   ========================================================= */

typedef struct
{
    Product products[MAX_PRODUCTS];
    int count;

} ProductCollection;

/* =========================================================
   SALES HISTORY
   ========================================================= */

typedef struct
{
    int product_id;

    double daily_sales[MAX_SALES_DAYS];

    int count;
    int last_day;

} SalesHistory;

typedef struct
{
    SalesHistory histories[MAX_PRODUCTS];
    int count;

} SalesHistoryCollection;

/* =========================================================
   PROMOTION
   ========================================================= */

typedef struct
{
    int promotion_id;
    char name[MAX_NAME_LENGTH];

    int cost;
    int expected_profit;

} Promotion;

typedef struct
{
    Promotion promotions[MAX_PROMOTIONS];
    int count;

} PromotionCollection;

/* =========================================================
   PRODUCT MANAGEMENT
   ========================================================= */

/* Initialize an empty inventory collection. */
void initialize_collection(ProductCollection *collection);

/* Add a new product. Returns 1 on success, 0 on failure. */
int add_product(ProductCollection *collection, Product product);

/* Update an existing product using its product ID. */
int update_product(ProductCollection *collection, Product product);

/* Delete a product using its product ID. */
int remove_product(ProductCollection *collection, int product_id);

/* Search by product ID. Returns array index or -1. */
int search_product(
    const ProductCollection *collection,
    int target_id
);

/* Display product details in the terminal. */
void display_product(Product product);

/* Save the complete inventory to a CSV file. */
int save_products_csv(
    const char *filename,
    const ProductCollection *collection
);

/* Load inventory records from a CSV file. */
int load_products_csv(
    const char *filename,
    ProductCollection *collection
);

/* =========================================================
   DEMAND FORECASTING
   ========================================================= */

/* Initialize sales history for a product. */
void initialize_sales_history(
    SalesHistory *history,
    int product_id
);

/* Add one day's sales to a product's history. */
int add_daily_sale(
    SalesHistory *history,
    double sales
);

/*
   Calculate moving average forecast.

   window = number of most recent days to consider.

   Returns:
   Forecast value on success.
   -1.0 on invalid input.
*/
double moving_average_forecast(
    const SalesHistory *history,
    int window
);

/* Find sales history for a particular product. */
SalesHistory *find_sales_history(
    SalesHistoryCollection *collection,
    int product_id
);

/* Load historical sales from CSV. */
int load_sales_csv(
    const char *filename,
    SalesHistoryCollection *collection,
    const ProductCollection *inventory
);

/* =========================================================
   REPLENISHMENT
   ========================================================= */

/*
   Calculate the required replenishment quantity.

   Uses:
   - Forecast daily demand
   - Lead time
   - Safety stock
   - Current stock
   - Existing orders

   Returns:
   Required order quantity.
   -1 on invalid input.
*/
int calculate_replenishment(
    const Product *product,
    double forecast
);

/* =========================================================
   DEMAND-BASED PRODUCT SORTING
   MERGE SORT
   ========================================================= */

/*
   Sort products in descending order of daily demand.

   left  = starting index
   right = ending index
*/
void merge_sort_products(
    Product products[],
    int left,
    int right
);

/* =========================================================
   PROMOTION MANAGEMENT
   ========================================================= */

/* Initialize an empty promotion collection. */
void initialize_promotions(
    PromotionCollection *collection
);

/* Add a promotion to the collection. */
int add_promotion(
    PromotionCollection *collection,
    Promotion promotion
);

/* =========================================================
   GREEDY PROMOTION SELECTION
   ========================================================= */

/*
   Select promotions according to profit-to-cost ratio.

   Returns:
   Number of selected promotions.
   -1 on invalid input.
*/
int greedy_select_promotions(
    const PromotionCollection *collection,
    int budget,
    int selected_ids[],
    int *total_cost,
    int *total_profit
);

/* =========================================================
   DYNAMIC PROGRAMMING - 0/1 KNAPSACK
   ========================================================= */

/*
   Select the combination of promotions that maximizes
   expected profit without exceeding the budget.

   Returns:
   Number of selected promotions.
   -1 on invalid input or allocation failure.
*/
int dp_select_promotions(
    const PromotionCollection *collection,
    int budget,
    int selected_ids[],
    int *total_cost,
    int *total_profit
);

#endif
