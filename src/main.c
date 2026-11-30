
#include "product.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PRODUCT_FILE "data/products.csv"
#define SALES_FILE "data/sales.csv"

static ProductCollection inventory;
static SalesHistoryCollection sales_history;
static PromotionCollection promotions;

/* =========================================================
   INPUT HELPERS
   ========================================================= */

static void clear_input(void)
{
    int ch;

    while ((ch = getchar()) != '\n' && ch != EOF)
        ;
}

static int read_int(const char *prompt)
{
    int value;

    printf("%s", prompt);

    while (scanf("%d", &value) != 1)
    {
        printf("Invalid input. Enter an integer: ");
        clear_input();
    }

    clear_input();
    return value;
}

static double read_double(const char *prompt)
{
    double value;

    printf("%s", prompt);

    while (scanf("%lf", &value) != 1)
    {
        printf("Invalid input. Enter a number: ");
        clear_input();
    }

    clear_input();
    return value;
}

static void read_string(const char *prompt, char *buffer, size_t size)
{
    printf("%s", prompt);

    if (fgets(buffer, (int)size, stdin) == NULL)
    {
        buffer[0] = '\0';
        return;
    }

    buffer[strcspn(buffer, "\n")] = '\0';
}

/* =========================================================
   DISPLAY
   ========================================================= */

static void print_line(void)
{
    printf("------------------------------------------------------------\n");
}

static void display_header(void)
{
    printf("\n");
    print_line();
    printf("                 DEMANDIQ RETAIL PLANNER\n");
    printf("          Demand Forecasting & Inventory Optimisation\n");
    print_line();
}

static void display_dashboard(void)
{
    int total_stock = 0;
    int low_stock = 0;
    double inventory_value = 0.0;
    double total_demand = 0.0;

    for (int i = 0; i < inventory.count; ++i)
    {
        Product *p = &inventory.products[i];

        total_stock += p->current_stock;
        inventory_value += p->price * p->current_stock;
        total_demand += p->daily_demand;

        if (p->current_stock <= p->safety_stock)
            ++low_stock;
    }

    printf("\n========== INVENTORY DASHBOARD ==========\n");

    printf("Total products       : %d\n", inventory.count);
    printf("Total stock units    : %d\n", total_stock);
    printf("Inventory value      : Rs. %.2f\n", inventory_value);
    printf("Total daily demand   : %.2f units\n", total_demand);
    printf("Low-stock products   : %d\n", low_stock);

    printf("=========================================\n");

    if (low_stock > 0)
    {
        printf("\nLOW STOCK ALERTS\n");

        for (int i = 0; i < inventory.count; ++i)
        {
            Product *p = &inventory.products[i];

            if (p->current_stock <= p->safety_stock)
            {
                printf("  %s | Stock: %d | Safety stock: %d\n",
                       p->name,
                       p->current_stock,
                       p->safety_stock);
            }
        }
    }
}

/* =========================================================
   INVENTORY
   ========================================================= */

static void display_inventory(void)
{
    printf("\n================ INVENTORY ================\n");

    printf("%-8s %-18s %-10s %-10s %-10s\n",
           "ID", "Name", "Price", "Stock", "Demand");

    print_line();

    for (int i = 0; i < inventory.count; ++i)
    {
        Product *p = &inventory.products[i];

        printf("%-8d %-18s %-10.2f %-10d %-10.2f\n",
               p->product_id,
               p->name,
               p->price,
               p->current_stock,
               p->daily_demand);
    }

    print_line();
}

static void add_inventory_product(void)
{
    Product p = {0};

    printf("\n========== ADD PRODUCT ==========\n");

    p.product_id = read_int("Product ID: ");

    read_string("Product name: ", p.name, sizeof(p.name));

    p.price = read_double("Price: ");
    p.current_stock = read_int("Current stock: ");
    p.on_order = read_int("Units already on order: ");
    p.daily_demand = read_double("Daily demand: ");
    p.lead_time = read_int("Supplier lead time (days): ");
    p.safety_stock = read_int("Safety stock: ");

    if (!add_product(&inventory, p))
    {
        printf("\nERROR: Product could not be added.\n");
        printf("Check the values, product ID and inventory capacity.\n");
        return;
    }

    if (!save_products_csv(PRODUCT_FILE, &inventory))
    {
        remove_product(&inventory, p.product_id);
        printf("\nERROR: Could not save inventory. Addition rolled back.\n");
        return;
    }

    printf("\nProduct added and saved successfully.\n");
}

static void edit_inventory_product(void)
{
    int id = read_int("\nEnter product ID to edit: ");

    int index = search_product(&inventory, id);

    if (index == -1)
    {
        printf("Product not found.\n");
        return;
    }

    Product updated = inventory.products[index];

    printf("\nEditing: %s\n", updated.name);

    read_string("New name: ", updated.name, sizeof(updated.name));

    updated.price = read_double("New price: ");
    updated.current_stock = read_int("New current stock: ");
    updated.on_order = read_int("New on-order quantity: ");
    updated.daily_demand = read_double("New daily demand: ");
    updated.lead_time = read_int("New lead time: ");
    updated.safety_stock = read_int("New safety stock: ");

    Product original = inventory.products[index];

    if (!update_product(&inventory, updated))
    {
        printf("Invalid product details. No changes saved.\n");
        return;
    }

    if (!save_products_csv(PRODUCT_FILE, &inventory))
    {
        inventory.products[index] = original;
        printf("Could not save changes. Update rolled back.\n");
        return;
    }

    printf("Product updated successfully.\n");
}

static void delete_inventory_product(void)
{
    int id = read_int("\nEnter product ID to delete: ");

    int index = search_product(&inventory, id);

    if (index == -1)
    {
        printf("Product not found.\n");
        return;
    }

    Product original = inventory.products[index];

    if (!remove_product(&inventory, id))
    {
        printf("Could not delete product.\n");
        return;
    }

    if (!save_products_csv(PRODUCT_FILE, &inventory))
    {
        add_product(&inventory, original);
        printf("Could not save deletion. Operation rolled back.\n");
        return;
    }

    printf("Product deleted successfully.\n");
    printf("Note: associated sales history is not deleted by this CLI operation.\n");
}

static void search_inventory_product(void)
{
    int id = read_int("\nEnter product ID: ");

    int index = search_product(&inventory, id);

    if (index == -1)
    {
        printf("Product not found.\n");
        return;
    }

    display_product(inventory.products[index]);
}

static void sort_inventory(void)
{
    if (inventory.count == 0)
    {
        printf("Inventory is empty.\n");
        return;
    }

    merge_sort_products(
        inventory.products,
        0,
        inventory.count - 1
    );

    printf("\nInventory sorted by descending daily demand.\n");

    display_inventory();
}

/* =========================================================
   DEMAND FORECASTING
   ========================================================= */

static void forecast_demand(void)
{
    int id = read_int("\nEnter product ID: ");

    int index = search_product(&inventory, id);

    if (index == -1)
    {
        printf("Product not found.\n");
        return;
    }

    SalesHistory *history =
        find_sales_history(&sales_history, id);

    if (history == NULL || history->count == 0)
    {
        printf("No sales history available for this product.\n");
        printf("Using configured daily demand: %.2f\n",
               inventory.products[index].daily_demand);
        return;
    }

    int window = read_int(
        "Enter moving-average window (number of recent days): "
    );

    double forecast = moving_average_forecast(history, window);

    if (forecast < 0.0)
    {
        printf("Invalid window or insufficient sales history.\n");
        return;
    }

    printf("\n========== DEMAND FORECAST ==========\n");
    printf("Product          : %s\n", inventory.products[index].name);
    printf("History records  : %d\n", history->count);
    printf("Forecast window  : %d days\n", window);
    printf("Forecast demand  : %.2f units/day\n", forecast);
    printf("=====================================\n");
}

/* =========================================================
   REPLENISHMENT
   ========================================================= */

static void replenishment_planner(void)
{
    int id = read_int("\nEnter product ID: ");

    int index = search_product(&inventory, id);

    if (index == -1)
    {
        printf("Product not found.\n");
        return;
    }

    Product *p = &inventory.products[index];

    double forecast = p->daily_demand;

    SalesHistory *history =
        find_sales_history(&sales_history, id);

    if (history != NULL && history->count > 0)
    {
        int window = read_int(
            "Forecast window (days): "
        );

        forecast = moving_average_forecast(history, window);

        if (forecast < 0.0)
        {
            printf("Invalid forecast window.\n");
            return;
        }
    }
    else
    {
        printf("No sales history found. Using configured daily demand.\n");
    }

    int quantity = calculate_replenishment(p, forecast);

    if (quantity < 0)
    {
        printf("Could not calculate replenishment.\n");
        return;
    }

    printf("\n========== REPLENISHMENT PLAN ==========\n");
    printf("Product          : %s\n", p->name);
    printf("Forecast demand  : %.2f units/day\n", forecast);
    printf("Lead time        : %d days\n", p->lead_time);
    printf("Safety stock     : %d units\n", p->safety_stock);
    printf("Current stock    : %d units\n", p->current_stock);
    printf("Already ordered  : %d units\n", p->on_order);
    printf("Recommended order: %d units\n", quantity);
    printf("========================================\n");
}

/* =========================================================
   PROMOTION PLANNER
   ========================================================= */

static void load_sample_promotions(void)
{
    initialize_promotions(&promotions);

    Promotion samples[] =
    {
        {1, "Weekend Discount", 200, 400},
        {2, "Festival Campaign", 400, 700},
        {3, "Bundle Offer", 300, 600},
        {4, "Loyalty Rewards", 250, 350},
        {5, "Flash Sale", 350, 650}
    };

    int count = (int)(sizeof(samples) / sizeof(samples[0]));

    for (int i = 0; i < count; ++i)
        add_promotion(&promotions, samples[i]);
}

static void display_selected_promotions(
    const char *title,
    const int selected_ids[],
    int count,
    int total_cost,
    int total_profit
)
{
    printf("\n%s\n", title);

    for (int i = 0; i < count; ++i)
    {
        for (int j = 0; j < promotions.count; ++j)
        {
            Promotion *p = &promotions.promotions[j];

            if (p->promotion_id == selected_ids[i])
            {
                printf("  %-20s Cost: Rs. %-5d Profit: Rs. %d\n",
                       p->name,
                       p->cost,
                       p->expected_profit);
                break;
            }
        }
    }

    printf("Total investment : Rs. %d\n", total_cost);
    printf("Expected profit  : Rs. %d\n", total_profit);
}

static void promotion_planner(void)
{
    int budget = read_int("\nEnter promotion budget: ");

    if (budget < 0)
    {
        printf("Budget cannot be negative.\n");
        return;
    }

    int greedy_ids[MAX_PROMOTIONS] = {0};
    int dp_ids[MAX_PROMOTIONS] = {0};

    int greedy_cost = 0;
    int greedy_profit = 0;

    int dp_cost = 0;
    int dp_profit = 0;

    int greedy_count = greedy_select_promotions(
        &promotions,
        budget,
        greedy_ids,
        &greedy_cost,
        &greedy_profit
    );

    int dp_count = dp_select_promotions(
        &promotions,
        budget,
        dp_ids,
        &dp_cost,
        &dp_profit
    );

    if (greedy_count < 0 || dp_count < 0)
    {
        printf("Promotion optimisation failed.\n");
        return;
    }

    printf("\n========== PROMOTION OPTIMISATION ==========\n");

    display_selected_promotions(
        "GREEDY ALGORITHM",
        greedy_ids,
        greedy_count,
        greedy_cost,
        greedy_profit
    );

    display_selected_promotions(
        "DYNAMIC PROGRAMMING (0/1 KNAPSACK)",
        dp_ids,
        dp_count,
        dp_cost,
        dp_profit
    );

    printf("\nDP profit improvement: Rs. %d\n",
           dp_profit - greedy_profit);

    printf("============================================\n");
}

/* =========================================================
   STARTUP
   ========================================================= */

static void load_application_data(void)
{
    initialize_collection(&inventory);
    memset(&sales_history, 0, sizeof(sales_history));

    int products_loaded =
        load_products_csv(PRODUCT_FILE, &inventory);

    if (products_loaded < 0)
    {
        printf("WARNING: Could not load %s\n", PRODUCT_FILE);
    }
    else
    {
        printf("Loaded %d products.\n", products_loaded);
    }

    int sales_loaded =
        load_sales_csv(SALES_FILE, &sales_history, &inventory);

    if (sales_loaded < 0)
    {
        printf("WARNING: Could not load %s\n", SALES_FILE);
    }
    else
    {
        printf("Loaded %d sales records.\n", sales_loaded);
    }

    load_sample_promotions();
}

/* =========================================================
   MAIN MENU
   ========================================================= */

static void display_menu(void)
{
    printf("\n");
    print_line();

    printf("1.  Dashboard\n");
    printf("2.  View Inventory\n");
    printf("3.  Add Product\n");
    printf("4.  Edit Product\n");
    printf("5.  Delete Product\n");
    printf("6.  Search Product\n");
    printf("7.  Sort by Demand (Merge Sort)\n");
    printf("8.  Demand Forecasting\n");
    printf("9.  Replenishment Planner\n");
    printf("10. Promotion Optimisation\n");
    printf("0.  Exit\n");

    print_line();
}

int main(void)
{
    load_application_data();

    int running = 1;

    while (running)
    {
        display_header();
        display_menu();

        int choice = read_int("Select an option: ");

        switch (choice)
        {
            case 1:
                display_dashboard();
                break;

            case 2:
                display_inventory();
                break;

            case 3:
                add_inventory_product();
                break;

            case 4:
                edit_inventory_product();
                break;

            case 5:
                delete_inventory_product();
                break;

            case 6:
                search_inventory_product();
                break;

            case 7:
                sort_inventory();
                break;

            case 8:
                forecast_demand();
                break;

            case 9:
                replenishment_planner();
                break;

            case 10:
                promotion_planner();
                break;

            case 0:
                running = 0;
                printf("\nThank you for using DemandIQ.\n");
                break;

            default:
                printf("\nInvalid option. Please try again.\n");
        }

        if (running)
        {
            printf("\nPress Enter to continue...");
            getchar();
        }
    }

    return 0;
}
