
#include <stdio.h>
#include <assert.h>
#include "product.h"

int main(void)
{
    SalesHistory history;

    /* Test 1: Moving average forecast */
    initialize_sales_history(&history, 101);

    add_daily_sale(&history, 10);
    add_daily_sale(&history, 12);
    add_daily_sale(&history, 14);
    add_daily_sale(&history, 16);
    add_daily_sale(&history, 18);

    double forecast = moving_average_forecast(&history, 3);

    printf("Testing moving average forecast...\n");
    assert(forecast == 16.0);
    printf("PASSED: Forecast = %.2f\n\n", forecast);

    /* Test 2: Replenishment calculation */
    Product milk = {
        .product_id = 101,
        .current_stock = 20,
        .on_order = 10,
        .lead_time = 3,
        .safety_stock = 5
    };

    int quantity = calculate_replenishment(&milk, 16.0);

    printf("Testing replenishment calculation...\n");
    assert(quantity == 23);
    printf("PASSED: Replenishment quantity = %d\n\n", quantity);

    /* Test 3: No replenishment required */
    Product rice = {
        .product_id = 103,
        .current_stock = 100,
        .on_order = 0,
        .lead_time = 2,
        .safety_stock = 5
    };

    quantity = calculate_replenishment(&rice, 10.0);

    printf("Testing zero replenishment...\n");
    assert(quantity == 0);
    printf("PASSED: Replenishment quantity = %d\n\n", quantity);


    /* Test 4: Merge Sort */
    Product products[3] = {
        {.product_id = 101, .daily_demand = 8.0},
        {.product_id = 102, .daily_demand = 15.0},
        {.product_id = 103, .daily_demand = 5.0}
    };

    printf("Testing merge sort...\n");

    merge_sort_products(products, 0, 2);

    assert(products[0].daily_demand == 15.0);
    assert(products[1].daily_demand == 8.0);
    assert(products[2].daily_demand == 5.0);

    printf("PASSED: Products sorted in descending demand order.\n\n");


    /* Test 5: Greedy and Dynamic Programming */
    PromotionCollection promotions;
    initialize_promotions(&promotions);

    add_promotion(&promotions, (Promotion){
        .promotion_id = 1,
        .name = "Promotion A",
        .cost = 100,
        .expected_profit = 200
    });

    add_promotion(&promotions, (Promotion){
        .promotion_id = 2,
        .name = "Promotion B",
        .cost = 200,
        .expected_profit = 500
    });

    add_promotion(&promotions, (Promotion){
        .promotion_id = 3,
        .name = "Promotion C",
        .cost = 300,
        .expected_profit = 600
    });

    int greedy_ids[MAX_PROMOTIONS];
    int dp_ids[MAX_PROMOTIONS];

    int greedy_cost = 0, greedy_profit = 0;
    int dp_cost = 0, dp_profit = 0;

    printf("Testing promotion selection...\n");

    int greedy_count = greedy_select_promotions(
        &promotions, 400, greedy_ids,
        &greedy_cost, &greedy_profit
    );

    int dp_count = dp_select_promotions(
        &promotions, 400, dp_ids,
        &dp_cost, &dp_profit
    );

    assert(greedy_count >= 0);
    assert(dp_count >= 0);
    assert(greedy_cost <= 400);
    assert(dp_cost <= 400);
    assert(dp_profit >= greedy_profit);

    printf("PASSED: Greedy profit = %d\n", greedy_profit);
    printf("PASSED: DP profit = %d\n", dp_profit);
    printf("PASSED: Both algorithms respect the budget.\n\n");


    /* Test 6: Linear Search */
    ProductCollection inventory;
    initialize_collection(&inventory);

    Product p1 = {.product_id = 101};
    Product p2 = {.product_id = 102};
    Product p3 = {.product_id = 103};

    add_product(&inventory, p1);
    add_product(&inventory, p2);
    add_product(&inventory, p3);

    printf("Testing linear search...\n");

    assert(search_product(&inventory, 102) == 1);
    assert(search_product(&inventory, 999) == -1);

    printf("PASSED: Existing product found.\n");
    printf("PASSED: Non-existing product correctly returns -1.\n\n");


    /* Test 7: Product CSV loading */
    ProductCollection csv_inventory;
    initialize_collection(&csv_inventory);

    printf("Testing product CSV loader...\n");

    int loaded = load_products_csv(
        "tests/data/products_test.csv",
        &csv_inventory
    );

    assert(loaded == 2);
    assert(csv_inventory.count == 2);
    assert(search_product(&csv_inventory, 201) != -1);
    assert(search_product(&csv_inventory, 202) != -1);
    assert(search_product(&csv_inventory, 999) == -1);

    printf("PASSED: Two valid products loaded correctly.\n");
    printf("PASSED: Product IDs verified.\n\n");


    /* Test 8: Invalid product CSV records */
    ProductCollection invalid_inventory;
    initialize_collection(&invalid_inventory);

    printf("Testing invalid product CSV handling...\n");

    loaded = load_products_csv(
        "tests/data/products_invalid.csv",
        &invalid_inventory
    );

    assert(loaded == 2);
    assert(invalid_inventory.count == 2);
    assert(search_product(&invalid_inventory, 301) != -1);
    assert(search_product(&invalid_inventory, 304) != -1);
    assert(search_product(&invalid_inventory, 302) == -1);
    assert(search_product(&invalid_inventory, 303) == -1);

    printf("PASSED: Invalid records rejected correctly.\n");
    printf("PASSED: Valid records retained.\n\n");


    printf("All tests passed successfully!\n");

    return 0;
}
