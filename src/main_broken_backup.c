                    display_selected_promotion(
                        &promotions,
                        selected_ids[i]
                    );
                }

                printf("\nTotal Cost: Rs. %d\n", total_cost);
                printf("Total Expected Profit: Rs. %d\n", total_profit);

                break;
            }

            /* OPTION 6: Compare Greedy and Dynamic Programming */
            case 6:
            {
                int budget;

                int greedy_ids[MAX_PROMOTIONS];
                int dp_ids[MAX_PROMOTIONS];

                int greedy_cost = 0;
                int greedy_profit = 0;

                int dp_cost = 0;
                int dp_profit = 0;

                printf("\n========== ALGORITHM COMPARISON ==========\n");
                printf("Enter promotion budget: ");

                if (scanf("%d", &budget) != 1)
                {
                    printf("Invalid budget.\n");
                    break;
                }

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

                if (greedy_count == -1 || dp_count == -1)
                {
                    printf("Invalid budget or promotion data.\n");
                    break;
                }

                printf("\n--- GREEDY ALGORITHM ---\n");

                for (int i = 0; i < greedy_count; i++)
                {
                    display_selected_promotion(
                        &promotions,
                        greedy_ids[i]
                    );
                }

                printf("Total Cost: Rs. %d\n", greedy_cost);
                printf("Total Profit: Rs. %d\n", greedy_profit);

                printf("\n--- DYNAMIC PROGRAMMING ---\n");

                for (int i = 0; i < dp_count; i++)
                {
                    display_selected_promotion(
                        &promotions,
                        dp_ids[i]
                    );
                }

                printf("Total Cost: Rs. %d\n", dp_cost);
                printf("Total Profit: Rs. %d\n", dp_profit);

                printf("\n--- PERFORMANCE COMPARISON ---\n");

                printf("Greedy Time Complexity: O(n^2)\n");
                printf("Greedy Space Complexity: O(n)\n");

                printf("DP Time Complexity: O(n * B)\n");
                printf("DP Space Complexity: O(n * B)\n");

                printf("\nProfit Difference: Rs. %d\n",
                       dp_profit - greedy_profit);

                if (dp_profit > greedy_profit)
                {
                    printf("Dynamic Programming generated higher profit.\n");
                }
                else if (dp_profit == greedy_profit)
                {
                    printf("Both algorithms generated equal profit.\n");
                }
                else
                {
                    printf("Greedy generated higher profit.\n");
                }

                break;
            }

            /* OPTION 7: Exit */
            case 7:
            {
                printf("\nExiting DemandIQ. Goodbye!\n");
                break;
            }

            default:
            {
                printf("\nInvalid choice. Please select 1-7.\n");
                break;
            }
        }

    } while (choice != 7);

    return 0;
}