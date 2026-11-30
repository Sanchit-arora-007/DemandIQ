
#include "product.h"

#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_PROMOTION_BUDGET 100000
#define CSV_LINE_SIZE 512

/* =========================================================
   VALIDATION
   ========================================================= */

static int valid_product(const Product *p)
{
    return p != NULL &&
           p->product_id > 0 &&
           p->name[0] != '\0' &&
           memchr(p->name, '\0', MAX_NAME_LENGTH) != NULL &&
           strpbrk(p->name, ",\"\r\n") == NULL &&
           isfinite(p->price) &&
           p->price > 0.0 &&
           isfinite(p->daily_demand) &&
           p->daily_demand >= 0.0 &&
           p->current_stock >= 0 &&
           p->on_order >= 0 &&
           p->lead_time > 0 &&
           p->safety_stock >= 0;
}

static int valid_collection(const ProductCollection *c)
{
    return c != NULL &&
           c->count >= 0 &&
           c->count <= MAX_PRODUCTS;
}

/* =========================================================
   PRODUCT MANAGEMENT
   ========================================================= */

void initialize_collection(ProductCollection *collection)
{
    if (collection != NULL)
        collection->count = 0;
}

int search_product(const ProductCollection *collection, int target_id)
{
    if (!valid_collection(collection) || target_id <= 0)
        return -1;

    for (int i = 0; i < collection->count; ++i)
    {
        if (collection->products[i].product_id == target_id)
            return i;
    }

    return -1;
}

int add_product(ProductCollection *collection, Product product)
{
    if (!valid_collection(collection) ||
        collection->count == MAX_PRODUCTS ||
        product.product_id <= 0 ||
        search_product(collection, product.product_id) != -1)
    {
        return 0;
    }

    collection->products[collection->count++] = product;
    return 1;
}

int update_product(ProductCollection *collection, Product product)
{
    if (!valid_collection(collection) ||
        !valid_product(&product))
    {
        return 0;
    }

    int index = search_product(collection, product.product_id);

    if (index < 0)
        return 0;

    collection->products[index] = product;
    return 1;
}

int remove_product(ProductCollection *collection, int product_id)
{
    if (!valid_collection(collection))
        return 0;

    int index = search_product(collection, product_id);

    if (index < 0)
        return 0;

    for (int i = index; i < collection->count - 1; ++i)
    {
        collection->products[i] =
            collection->products[i + 1];
    }

    --collection->count;
    return 1;
}

void display_product(Product product)
{
    printf("\n========== PRODUCT DETAILS ==========\n");

    printf("Product ID: %d\n", product.product_id);
    printf("Product Name: %s\n", product.name);
    printf("Price: %.2f\n", product.price);
    printf("Current Stock: %d\n", product.current_stock);
    printf("On Order: %d\n", product.on_order);
    printf("Daily Demand: %.2f\n", product.daily_demand);
    printf("Lead Time: %d days\n", product.lead_time);
    printf("Safety Stock: %d\n", product.safety_stock);

    printf("=====================================\n");
}

/* =========================================================
   MERGE SORT
   Time Complexity: O(n log n)
   Sorts products by descending daily demand.
   ========================================================= */

static void merge(
    Product products[],
    int left,
    int mid,
    int right
)
{
    Product temp[MAX_PRODUCTS];

    int i = left;
    int j = mid + 1;
    int k = 0;

    while (i <= mid && j <= right)
    {
        if (products[i].daily_demand >=
            products[j].daily_demand)
        {
            temp[k++] = products[i++];
        }
        else
        {
            temp[k++] = products[j++];
        }
    }

    while (i <= mid)
        temp[k++] = products[i++];

    while (j <= right)
        temp[k++] = products[j++];

    for (i = 0; i < k; ++i)
        products[left + i] = temp[i];
}

void merge_sort_products(
    Product products[],
    int left,
    int right
)
{
    if (products == NULL ||
        left < 0 ||
        right < left ||
        right >= MAX_PRODUCTS)
    {
        return;
    }

    if (left < right)
    {
        int mid = left + (right - left) / 2;

        merge_sort_products(products, left, mid);
        merge_sort_products(products, mid + 1, right);

        merge(products, left, mid, right);
    }
}

/* =========================================================
   SALES HISTORY
   ========================================================= */

void initialize_sales_history(
    SalesHistory *history,
    int product_id
)
{
    if (history == NULL)
        return;

    memset(history, 0, sizeof(*history));

    history->product_id = product_id;
}

int add_daily_sale(SalesHistory *history, double sales)
{
    if (history == NULL ||
        history->count < 0 ||
        history->count >= MAX_SALES_DAYS ||
        !isfinite(sales) ||
        sales < 0.0)
    {
        return 0;
    }

    history->daily_sales[history->count++] = sales;

    return 1;
}

/* =========================================================
   MOVING AVERAGE FORECAST
   Time Complexity: O(window)
   ========================================================= */

double moving_average_forecast(
    const SalesHistory *history,
    int window
)
{
    if (history == NULL ||
        history->count < 0 ||
        history->count > MAX_SALES_DAYS ||
        window <= 0 ||
        window > history->count)
    {
        return -1.0;
    }

    double sum = 0.0;

    for (int i = history->count - window;
         i < history->count;
         ++i)
    {
        sum += history->daily_sales[i];
    }

    return sum / (double)window;
}

/* =========================================================
   REPLENISHMENT CALCULATION
   ========================================================= */

int calculate_replenishment(
    const Product *product,
    double forecast
)
{
    if (product == NULL ||
        !isfinite(forecast) ||
        forecast < 0.0 ||
        product->lead_time <= 0 ||
        product->safety_stock < 0 ||
        product->current_stock < 0 ||
        product->on_order < 0)
    {
        return -1;
    }

    double required_stock =
        forecast * product->lead_time +
        product->safety_stock;

    double order_quantity =
        required_stock -
        product->current_stock -
        product->on_order;

    if (order_quantity <= 0.0)
        return 0;

    if (order_quantity > INT_MAX)
        return -1;

    return (int)ceil(order_quantity);
}

/* =========================================================
   PROMOTION MANAGEMENT
   ========================================================= */

void initialize_promotions(PromotionCollection *collection)
{
    if (collection != NULL)
        collection->count = 0;
}

int add_promotion(
    PromotionCollection *collection,
    Promotion promotion
)
{
    if (collection == NULL ||
        collection->count < 0 ||
        collection->count >= MAX_PROMOTIONS ||
        promotion.promotion_id <= 0 ||
        promotion.cost <= 0 ||
        promotion.expected_profit < 0 ||
        promotion.name[0] == '\0' ||
        memchr(promotion.name, '\0', MAX_NAME_LENGTH) == NULL ||
        strpbrk(promotion.name, ",\"\r\n") != NULL)
    {
        return 0;
    }

    for (int i = 0; i < collection->count; ++i)
    {
        if (collection->promotions[i].promotion_id ==
            promotion.promotion_id)
        {
            return 0;
        }
    }

    collection->promotions[collection->count++] = promotion;

    return 1;
}

/* =========================================================
   GREEDY PROMOTION SELECTION
   Sort by profit-to-cost ratio.
   Time Complexity: O(n^2)
   ========================================================= */

static void sort_promotions_by_ratio(
    Promotion promotions[],
    int count
)
{
    for (int i = 0; i < count - 1; ++i)
    {
        for (int j = 0; j < count - i - 1; ++j)
        {
            double ratio1 =
                (double)promotions[j].expected_profit /
                promotions[j].cost;

            double ratio2 =
                (double)promotions[j + 1].expected_profit /
                promotions[j + 1].cost;

            if (ratio1 < ratio2)
            {
                Promotion temp = promotions[j];

                promotions[j] = promotions[j + 1];
                promotions[j + 1] = temp;
            }
        }
    }
}

int greedy_select_promotions(
    const PromotionCollection *collection,
    int budget,
    int selected_ids[],
    int *total_cost,
    int *total_profit
)
{
    if (collection == NULL ||
        selected_ids == NULL ||
        total_cost == NULL ||
        total_profit == NULL ||
        budget < 0 ||
        collection->count < 0 ||
        collection->count > MAX_PROMOTIONS)
    {
        return -1;
    }

    Promotion sorted[MAX_PROMOTIONS];

    for (int i = 0; i < collection->count; ++i)
    {
        if (collection->promotions[i].cost <= 0 ||
            collection->promotions[i].expected_profit < 0)
        {
            return -1;
        }

        sorted[i] = collection->promotions[i];
    }

    sort_promotions_by_ratio(sorted, collection->count);

    *total_cost = 0;
    *total_profit = 0;

    int selected_count = 0;

    for (int i = 0; i < collection->count; ++i)
    {
        Promotion p = sorted[i];

        if (p.cost <= budget - *total_cost)
        {
            if (p.expected_profit > INT_MAX - *total_profit)
                return -1;

            selected_ids[selected_count++] = p.promotion_id;

            *total_cost += p.cost;
            *total_profit += p.expected_profit;
        }
    }

    return selected_count;
}

/* =========================================================
   DYNAMIC PROGRAMMING - 0/1 KNAPSACK
   Time Complexity: O(n * budget)
   Space Complexity: O(n * budget)
   ========================================================= */

int dp_select_promotions(
    const PromotionCollection *collection,
    int budget,
    int selected_ids[],
    int *total_cost,
    int *total_profit
)
{
    if (collection == NULL ||
        selected_ids == NULL ||
        total_cost == NULL ||
        total_profit == NULL ||
        budget < 0 ||
        budget > MAX_PROMOTION_BUDGET ||
        collection->count < 0 ||
        collection->count > MAX_PROMOTIONS)
    {
        return -1;
    }

    int n = collection->count;
    int width = budget + 1;

    for (int i = 0; i < n; ++i)
    {
        if (collection->promotions[i].cost <= 0 ||
            collection->promotions[i].expected_profit < 0)
        {
            return -1;
        }
    }

    size_t cells =
        (size_t)(n + 1) * (size_t)width;

    int *dp = calloc(cells, sizeof(int));

    if (dp == NULL)
        return -1;

    for (int i = 1; i <= n; ++i)
    {
        int cost =
            collection->promotions[i - 1].cost;

        int profit =
            collection->promotions[i - 1].expected_profit;

        for (int w = 0; w <= budget; ++w)
        {
            int exclude_profit =
                dp[(size_t)(i - 1) * width + w];

            int best = exclude_profit;

            if (cost <= w)
            {
                long long include_profit =
                    (long long)profit +
                    dp[(size_t)(i - 1) * width + (w - cost)];

                if (include_profit > INT_MAX)
                {
                    free(dp);
                    return -1;
                }

                if (include_profit > best)
                    best = (int)include_profit;
            }

            dp[(size_t)i * width + w] = best;
        }
    }

    *total_cost = 0;

    *total_profit =
        dp[(size_t)n * width + budget];

    int selected_count = 0;
    int remaining_budget = budget;

    for (int i = n; i > 0; --i)
    {
        if (dp[(size_t)i * width + remaining_budget] !=
            dp[(size_t)(i - 1) * width + remaining_budget])
        {
            Promotion p =
                collection->promotions[i - 1];

            selected_ids[selected_count++] =
                p.promotion_id;

            *total_cost += p.cost;

            remaining_budget -= p.cost;
        }
    }

    free(dp);

    return selected_count;
}

/* =========================================================
   CSV PRODUCT LOADING
   ========================================================= */

static int parse_product_line(
    const char *line,
    Product *product
)
{
    char extra;

    int fields = sscanf(
        line,
        "%d,%99[^,],%lf,%d,%d,%lf,%d,%d %c",
        &product->product_id,
        product->name,
        &product->price,
        &product->current_stock,
        &product->on_order,
        &product->daily_demand,
        &product->lead_time,
        &product->safety_stock,
        &extra
    );

    return fields == 8 && valid_product(product);
}

int load_products_csv(
    const char *filename,
    ProductCollection *collection
)
{
    if (filename == NULL || !valid_collection(collection))
        return -1;

    FILE *file = fopen(filename, "r");

    if (file == NULL)
        return -1;

    ProductCollection loaded;

    initialize_collection(&loaded);

    char line[CSV_LINE_SIZE];

    if (fgets(line, sizeof(line), file) == NULL)
    {
        fclose(file);
        return -1;
    }

    int count = 0;

    while (fgets(line, sizeof(line), file) != NULL)
    {
        if (line[0] == '\n' ||
            line[0] == '\r' ||
            line[0] == '\0')
        {
            continue;
        }

        if (strncmp(line, "product_id,", 11) == 0)
            continue;

        Product p = {0};

        if (!parse_product_line(line, &p) ||
            loaded.count >= MAX_PRODUCTS ||
            search_product(&loaded, p.product_id) != -1)
        {
            continue;
        }

        loaded.products[loaded.count++] = p;
        ++count;
    }

    int failed = ferror(file);

    fclose(file);

    if (failed)
        return -1;

    *collection = loaded;

    return count;
}

/* =========================================================
   CSV PRODUCT SAVING
   Writes to a temporary file before replacing the original.
   ========================================================= */

int save_products_csv(
    const char *filename,
    const ProductCollection *collection
)
{
    if (filename == NULL || !valid_collection(collection))
        return 0;

    for (int i = 0; i < collection->count; ++i)
    {
        if (!valid_product(&collection->products[i]))
            return 0;

        for (int j = 0; j < i; ++j)
        {
            if (collection->products[i].product_id ==
                collection->products[j].product_id)
            {
                return 0;
            }
        }
    }

    size_t length = strlen(filename);

    if (length > SIZE_MAX - 5)
        return 0;

    char *temporary = malloc(length + 5);

    if (temporary == NULL)
        return 0;

    snprintf(temporary, length + 5, "%s.tmp", filename);

    FILE *file = fopen(temporary, "w");

    if (file == NULL)
    {
        free(temporary);
        return 0;
    }

    int success = fprintf(
        file,
        "product_id,name,price,current_stock,on_order,"
        "daily_demand,lead_time,safety_stock\n"
    ) >= 0;

    for (int i = 0; success && i < collection->count; ++i)
    {
        const Product *p = &collection->products[i];

        success = fprintf(
            file,
            "%d,%s,%.2f,%d,%d,%.2f,%d,%d\n",
            p->product_id,
            p->name,
            p->price,
            p->current_stock,
            p->on_order,
            p->daily_demand,
            p->lead_time,
            p->safety_stock
        ) >= 0;
    }

    if (fflush(file) != 0)
        success = 0;

    if (fclose(file) != 0)
        success = 0;

    if (success && rename(temporary, filename) != 0)
        success = 0;

    if (!success)
        remove(temporary);

    free(temporary);

    return success;
}

/* =========================================================
   SALES HISTORY LOOKUP
   ========================================================= */

SalesHistory *find_sales_history(
    SalesHistoryCollection *collection,
    int product_id
)
{
    if (collection == NULL ||
        collection->count < 0 ||
        collection->count > MAX_PRODUCTS)
    {
        return NULL;
    }

    for (int i = 0; i < collection->count; ++i)
    {
        if (collection->histories[i].product_id == product_id)
            return &collection->histories[i];
    }

    return NULL;
}

/* =========================================================
   SALES CSV LOADING
   ========================================================= */

int load_sales_csv(
    const char *filename,
    SalesHistoryCollection *collection,
    const ProductCollection *inventory
)
{
    if (filename == NULL ||
        collection == NULL ||
        !valid_collection(inventory))
    {
        return -1;
    }

    FILE *file = fopen(filename, "r");

    if (file == NULL)
        return -1;

    SalesHistoryCollection loaded = {0};

    char line[CSV_LINE_SIZE];

    if (fgets(line, sizeof(line), file) == NULL)
    {
        fclose(file);
        return -1;
    }

    int records = 0;

    while (fgets(line, sizeof(line), file) != NULL)
    {
        if (line[0] == '\n' ||
            line[0] == '\r' ||
            line[0] == '\0' ||
            strncmp(line, "product_id,", 11) == 0)
        {
            continue;
        }

        int product_id;
        int day;
        double units_sold;
        char extra;

        int fields = sscanf(
            line,
            "%d,%d,%lf %c",
            &product_id,
            &day,
            &units_sold,
            &extra
        );

        if (fields != 3 ||
            product_id <= 0 ||
            day <= 0 ||
            !isfinite(units_sold) ||
            units_sold < 0.0 ||
            search_product(inventory, product_id) < 0)
        {
            continue;
        }

        SalesHistory *history =
            find_sales_history(&loaded, product_id);

        if (history == NULL)
        {
            if (loaded.count >= MAX_PRODUCTS)
                continue;

            history = &loaded.histories[loaded.count++];

            initialize_sales_history(history, product_id);
        }

        if (day <= history->last_day ||
            history->count >= MAX_SALES_DAYS)
        {
            continue;
        }

        if (add_daily_sale(history, units_sold))
        {
            history->last_day = day;
            ++records;
        }
    }

    int failed = ferror(file);

    fclose(file);

    if (failed)
        return -1;

    *collection = loaded;

    return records;
}
