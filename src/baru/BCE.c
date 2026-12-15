#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <time.h>

#define MAX_DIM 256

int main(int argc, char *argv[]) {
    int i, j, jumlah_supply, jumlah_demand, p, q;
    long long total_supply = 0, total_demand = 0;
    int count = 1;

    const char *filename = "n06.txt";
    int benchmark_mode = 0;

    if (argc >= 2) {
        filename = argv[1];
    }
    if (argc >= 3 && strcmp(argv[2], "--benchmark") == 0) {
        benchmark_mode = 1;
    }

    clock_t start_time = clock();
    FILE *in = fopen(filename, "r");
    if (!in) {
        if (!benchmark_mode) {
            printf("File %s tidak ditemukan!\n", filename);
        } else {
            printf("METHOD:BCE,STATUS:ERROR,COST:0,FEASIBLE:0,TIME_MS:0.0\n");
        }
        return 1;
    }

    if (fscanf(in, "%d %d", &jumlah_supply, &jumlah_demand) != 2) {
        fclose(in);
        if (benchmark_mode) printf("METHOD:BCE,STATUS:ERROR,COST:0,FEASIBLE:0,TIME_MS:0.0\n");
        return 1;
    }

    if (jumlah_supply <= 0 || jumlah_demand <= 0 ||
        jumlah_supply >= MAX_DIM - 1 || jumlah_demand >= MAX_DIM - 1) {
        fclose(in);
        if (benchmark_mode) printf("METHOD:BCE,STATUS:ERROR,COST:0,FEASIBLE:0,TIME_MS:0.0\n");
        return 1;
    }

    static int cost[MAX_DIM][MAX_DIM];
    static int temp_cost[MAX_DIM][MAX_DIM];
    static int allocation[MAX_DIM][MAX_DIM];
    static int supply_awal[MAX_DIM];
    static int supply[MAX_DIM];
    static int demand[MAX_DIM];
    static int orig_supply[MAX_DIM];
    static int orig_demand[MAX_DIM];
    static int min_pos[MAX_DIM];
    static int row_status[MAX_DIM];
    static int total_allocation[MAX_DIM];
    static int leastPosition[MAX_DIM];
    static int secondPosition[MAX_DIM];
    static int diff_arr[MAX_DIM];

    memset(cost, 0, sizeof(cost));
    memset(temp_cost, 0, sizeof(temp_cost));
    memset(supply, 0, sizeof(supply));
    memset(demand, 0, sizeof(demand));

    /* input cost, supply, dan demand */
    for (i = 0; i < jumlah_supply; i++) {
        for (j = 0; j < jumlah_demand; j++) {
            if (fscanf(in, "%d", &cost[i][j]) != 1) {
                fclose(in);
                if (benchmark_mode) printf("METHOD:BCE,STATUS:ERROR,COST:0,FEASIBLE:0,TIME_MS:0.0\n");
                return 1;
            }
            temp_cost[i][j] = cost[i][j];
        }
    }

    for (i = 0; i < jumlah_supply; i++) {
        if (fscanf(in, "%d", &supply[i]) != 1) {
            fclose(in);
            if (benchmark_mode) printf("METHOD:BCE,STATUS:ERROR,COST:0,FEASIBLE:0,TIME_MS:0.0\n");
            return 1;
        }
        total_supply += supply[i];
        supply_awal[i] = supply[i];
    }

    for (i = 0; i < jumlah_demand; i++) {
        if (fscanf(in, "%d", &demand[i]) != 1) {
            fclose(in);
            if (benchmark_mode) printf("METHOD:BCE,STATUS:ERROR,COST:0,FEASIBLE:0,TIME_MS:0.0\n");
            return 1;
        }
        total_demand += demand[i];
    }
    fclose(in);

    /* Balancing dengan dummy row/col berbiaya 0 */
    if (total_supply > total_demand) {
        for (i = 0; i < jumlah_supply; i++) {
            cost[i][jumlah_demand] = 0;
            temp_cost[i][jumlah_demand] = 0;
        }
        demand[jumlah_demand] = (int)(total_supply - total_demand);
        jumlah_demand++;
        total_demand = total_supply;
    } else if (total_demand > total_supply) {
        for (j = 0; j < jumlah_demand; j++) {
            cost[jumlah_supply][j] = 0;
            temp_cost[jumlah_supply][j] = 0;
        }
        supply[jumlah_supply] = (int)(total_demand - total_supply);
        supply_awal[jumlah_supply] = supply[jumlah_supply];
        jumlah_supply++;
        total_supply = total_demand;
    }

    for (i = 0; i < jumlah_supply; i++) orig_supply[i] = supply[i];
    for (j = 0; j < jumlah_demand; j++) orig_demand[j] = demand[j];

    /* mengeset alokasi semua cell menjadi -1 */
    for (i = 0; i < jumlah_supply; i++) {
        for (j = 0; j < jumlah_demand; j++) {
            allocation[i][j] = -1;
        }
    }

    /* menjustifikasi balanced atau unbalanced */
    int balanced = 1;
    if (total_supply != total_demand) balanced = 0;

    if (!benchmark_mode) {
        printf("\n\nTabel Awal");
        printf("\n--------------------------------------------\n");
        for (p = 0; p < jumlah_supply; p++) {
            for (q = 0; q < jumlah_demand; q++) {
                if (allocation[p][q] == -1) printf("%d\t", cost[p][q]);
                else printf("%d\t", allocation[p][q]);
            }
            printf("| %d\n", supply[p]);
        }
        for (q = 0; q < jumlah_demand; q++) printf("_______\t");
        printf("\n");
        for (q = 0; q < jumlah_demand; q++) printf("%d\t", demand[q]);
        printf("\n\n--------------------------------------------------------\n\n");
    }

    /* menginisiasi, mengalokasikan demand kepada cost terkecil tiap kolom */
    int min_val;
    for (j = 0; j < jumlah_demand; j++) {
        min_val = INT_MAX;
        min_pos[j] = 0;
        for (i = 0; i < jumlah_supply; i++) {
            if (cost[i][j] < min_val) {
                min_pos[j] = i;
                min_val = cost[i][j];
            }
        }
        allocation[min_pos[j]][j] = demand[j];
        supply[min_pos[j]] -= allocation[min_pos[j]][j];
    }

    /* menjustifikasi unmet setiap row:
     * 1 = unmet (total demand > supply)
     * 2 = tidak unmet (total demand <= supply)
     */
    for (i = 0; i < jumlah_supply; i++) {
        total_allocation[i] = 0;
        for (j = 0; j < jumlah_demand; j++) {
            if (allocation[i][j] != -1) total_allocation[i] += allocation[i][j];
        }
        if (supply[i] < 0) row_status[i] = 1;
        else row_status[i] = 2;
    }

    /* Cek jika sejak inisiasi sudah tidak ada unmet row */
    int initial_done = 1;
    for (i = 0; i < jumlah_supply; i++) {
        if (supply[i] < 0) {
            initial_done = 0;
            break;
        }
    }

    int outer_iter = 2000;
    int iter_count = 0;
    while (!initial_done && outer_iter-- > 0) {
        int chosen_i = -1, chosen_j = -1;
        int min_diff = INT_MAX;

        for (j = 0; j < jumlah_demand; j++) {
            /* mencari least */
            leastPosition[j] = -1;
            for (i = 0; i < jumlah_supply; i++) {
                if (allocation[i][j] > 0 && row_status[i] == 1) leastPosition[j] = i;
            }

            /* mencari second */
            secondPosition[j] = -1;
            if (leastPosition[j] > -1) {
                min_val = INT_MAX;
                for (i = 0; i < jumlah_supply; i++) {
                    if (cost[i][j] < min_val && allocation[i][j] == -1) {
                        min_val = cost[i][j];
                        secondPosition[j] = i;
                    }
                }

                if (secondPosition[j] != -1) {
                    diff_arr[j] = cost[secondPosition[j]][j] - cost[leastPosition[j]][j];
                    if (diff_arr[j] < min_diff) {
                        min_diff = diff_arr[j];
                        chosen_i = leastPosition[j];
                        chosen_j = j;
                    }
                }
            }
        }

        if (chosen_i == -1 || chosen_j == -1 || secondPosition[chosen_j] == -1) break;

        if (!benchmark_mode) {
            printf("\n");
            for (p = 0; p < jumlah_supply; p++) {
                for (q = 0; q < jumlah_demand; q++) {
                    if (allocation[p][q] == -1) printf("%d\t", cost[p][q]);
                    else printf("%d=>%d\t", temp_cost[p][q], allocation[p][q]);
                }
                printf("| %d  (unmet=%d)\n", supply[p], row_status[p]);
            }
            for (q = 0; q < jumlah_demand; q++) printf("_______\t");
            printf("\n");
            for (q = 0; q < jumlah_demand; q++) printf("%d\t", demand[q]);
            printf("\n\nmaka yang terpilih adalah '%d' [%d][%d]\n", cost[chosen_i][chosen_j], chosen_i + 1, chosen_j + 1);
            printf("\n--------------------------------------------------------\n\n");
        }

        int inner_iter = 2000;
        while (inner_iter-- > 0) {
            if (!benchmark_mode) {
                printf("=== ITERASI KE-%d ===\n", count++);
            }
            if (chosen_i == -1 || chosen_j == -1 || secondPosition[chosen_j] == -1) break;
            iter_count++;

            /* menghitung total alokasi tiap row */
            for (i = 0; i < jumlah_supply; i++) {
                total_allocation[i] = 0;
                for (j = 0; j < jumlah_demand; j++) {
                    if (allocation[i][j] != -1) total_allocation[i] += allocation[i][j];
                }
            }

            /* buang */
            if (balanced == 1) {
                if (cost[chosen_i][chosen_j] != cost[secondPosition[chosen_j]][chosen_j] &&
                    supply_awal[chosen_i] != supply_awal[secondPosition[chosen_j]]) {
                    int mod, diff_sup, diff_cost;
                    diff_sup = supply_awal[chosen_i] - supply_awal[secondPosition[chosen_j]];
                    diff_cost = cost[chosen_i][chosen_j] - cost[secondPosition[chosen_j]][chosen_j];
                    mod = diff_sup % diff_cost;
                    if (!benchmark_mode) printf("Mod saat ini = %d\n\n", mod);

                    if (row_status[secondPosition[chosen_j]] == 1) {
                        if (total_allocation[chosen_i] - allocation[chosen_i][chosen_j] > supply_awal[chosen_i]) {
                            allocation[secondPosition[chosen_j]][chosen_j] = allocation[chosen_i][chosen_j];
                            allocation[chosen_i][chosen_j] = 0;
                            supply[secondPosition[chosen_j]] -= allocation[secondPosition[chosen_j]][chosen_j];
                            supply[chosen_i] += allocation[secondPosition[chosen_j]][chosen_j];
                        } else {
                            int tmp = allocation[chosen_i][chosen_j];
                            allocation[chosen_i][chosen_j] += supply[chosen_i];
                            allocation[secondPosition[chosen_j]][chosen_j] = tmp - allocation[chosen_i][chosen_j];
                            supply[secondPosition[chosen_j]] -= allocation[secondPosition[chosen_j]][chosen_j];
                            supply[chosen_i] = 0;
                        }
                    } else if (mod == 0) {
                        int total_cost_least = 0, total_cost_second = 0;
                        for (j = 0; j < jumlah_demand; j++) {
                            total_cost_least += cost[chosen_i][j];
                            total_cost_second += cost[secondPosition[chosen_j]][j];
                        }

                        if (total_cost_least <= total_cost_second) {
                            if (allocation[chosen_i][chosen_j] < supply[secondPosition[chosen_j]]) {
                                allocation[secondPosition[chosen_j]][chosen_j] = allocation[chosen_i][chosen_j];
                                allocation[chosen_i][chosen_j] = 0;
                                supply[secondPosition[chosen_j]] -= allocation[secondPosition[chosen_j]][chosen_j];
                                supply[chosen_i] += allocation[secondPosition[chosen_j]][chosen_j];
                            } else if (allocation[chosen_i][chosen_j] >= supply[secondPosition[chosen_j]]) {
                                allocation[secondPosition[chosen_j]][chosen_j] = supply[secondPosition[chosen_j]];
                                allocation[chosen_i][chosen_j] -= allocation[secondPosition[chosen_j]][chosen_j];
                                supply[secondPosition[chosen_j]] = 0;
                                supply[chosen_i] += allocation[secondPosition[chosen_j]][chosen_j];
                            }
                        }
                        if (total_cost_least > total_cost_second) {
                            if (total_allocation[chosen_i] - allocation[chosen_i][chosen_j] > supply_awal[chosen_i]) {
                                allocation[secondPosition[chosen_j]][chosen_j] = allocation[chosen_i][chosen_j];
                                allocation[chosen_i][chosen_j] = 0;
                                supply[secondPosition[chosen_j]] -= allocation[secondPosition[chosen_j]][chosen_j];
                                supply[chosen_i] += allocation[secondPosition[chosen_j]][chosen_j];
                            } else {
                                int tmp = allocation[chosen_i][chosen_j];
                                allocation[chosen_i][chosen_j] += supply[chosen_i];
                                allocation[secondPosition[chosen_j]][chosen_j] = tmp - allocation[chosen_i][chosen_j];
                                supply[secondPosition[chosen_j]] -= allocation[secondPosition[chosen_j]][chosen_j];
                                supply[chosen_i] = 0;
                            }
                        }
                    } else if (mod != 0) {
                        if (total_allocation[chosen_i] - allocation[chosen_i][chosen_j] > supply_awal[chosen_i]) {
                            allocation[secondPosition[chosen_j]][chosen_j] = allocation[chosen_i][chosen_j];
                            allocation[chosen_i][chosen_j] = 0;
                            supply[secondPosition[chosen_j]] -= allocation[secondPosition[chosen_j]][chosen_j];
                            supply[chosen_i] += allocation[secondPosition[chosen_j]][chosen_j];
                        } else {
                            int tmp = allocation[chosen_i][chosen_j];
                            allocation[chosen_i][chosen_j] += supply[chosen_i];
                            allocation[secondPosition[chosen_j]][chosen_j] = tmp - allocation[chosen_i][chosen_j];
                            supply[secondPosition[chosen_j]] -= allocation[secondPosition[chosen_j]][chosen_j];
                            supply[chosen_i] = 0;
                        }
                    }
                } else if (cost[chosen_i][chosen_j] != cost[secondPosition[chosen_j]][chosen_j] &&
                           supply_awal[chosen_i] == supply_awal[secondPosition[chosen_j]]) {
                    if (total_allocation[chosen_i] - allocation[chosen_i][chosen_j] > supply_awal[chosen_i]) {
                        allocation[secondPosition[chosen_j]][chosen_j] = allocation[chosen_i][chosen_j];
                        allocation[chosen_i][chosen_j] = 0;
                        supply[secondPosition[chosen_j]] -= allocation[secondPosition[chosen_j]][chosen_j];
                        supply[chosen_i] += allocation[secondPosition[chosen_j]][chosen_j];
                    } else {
                        int tmp = allocation[chosen_i][chosen_j];
                        allocation[chosen_i][chosen_j] += supply[chosen_i];
                        allocation[secondPosition[chosen_j]][chosen_j] = tmp - allocation[chosen_i][chosen_j];
                        supply[secondPosition[chosen_j]] -= allocation[secondPosition[chosen_j]][chosen_j];
                        supply[chosen_i] = 0;
                    }
                } else if (cost[chosen_i][chosen_j] == cost[secondPosition[chosen_j]][chosen_j]) {
                    int total_cost_least = 0, total_cost_second = 0;
                    for (j = 0; j < jumlah_demand; j++) {
                        total_cost_least += cost[chosen_i][j];
                        total_cost_second += cost[secondPosition[chosen_j]][j];
                    }

                    if (total_cost_least < total_cost_second) {
                        allocation[secondPosition[chosen_j]][chosen_j] = allocation[chosen_i][chosen_j];
                        allocation[chosen_i][chosen_j] = 0;
                        supply[secondPosition[chosen_j]] -= allocation[secondPosition[chosen_j]][chosen_j];
                        supply[chosen_i] += allocation[secondPosition[chosen_j]][chosen_j];
                    } else if (total_cost_least > total_cost_second) {
                        if (total_allocation[chosen_i] - allocation[chosen_i][chosen_j] > supply_awal[chosen_i]) {
                            allocation[secondPosition[chosen_j]][chosen_j] = allocation[chosen_i][chosen_j];
                            allocation[chosen_i][chosen_j] = 0;
                            supply[secondPosition[chosen_j]] -= allocation[secondPosition[chosen_j]][chosen_j];
                            supply[chosen_i] += allocation[secondPosition[chosen_j]][chosen_j];
                        } else {
                            int tmp = allocation[chosen_i][chosen_j];
                            allocation[chosen_i][chosen_j] += supply[chosen_i];
                            allocation[secondPosition[chosen_j]][chosen_j] = tmp - allocation[chosen_i][chosen_j];
                            supply[secondPosition[chosen_j]] -= allocation[secondPosition[chosen_j]][chosen_j];
                            supply[chosen_i] = 0;
                        }
                    } else {
                        /* Fallback aman jika total cost juga sama agar tidak infinite loop */
                        if (total_allocation[chosen_i] - allocation[chosen_i][chosen_j] > supply_awal[chosen_i]) {
                            allocation[secondPosition[chosen_j]][chosen_j] = allocation[chosen_i][chosen_j];
                            allocation[chosen_i][chosen_j] = 0;
                            supply[secondPosition[chosen_j]] -= allocation[secondPosition[chosen_j]][chosen_j];
                            supply[chosen_i] += allocation[secondPosition[chosen_j]][chosen_j];
                        } else {
                            int tmp = allocation[chosen_i][chosen_j];
                            allocation[chosen_i][chosen_j] += supply[chosen_i];
                            allocation[secondPosition[chosen_j]][chosen_j] = tmp - allocation[chosen_i][chosen_j];
                            supply[secondPosition[chosen_j]] -= allocation[secondPosition[chosen_j]][chosen_j];
                            supply[chosen_i] = 0;
                        }
                    }
                }
            } else if (balanced == 0) {
                if (supply[secondPosition[chosen_j]] > 0) {
                    if (total_allocation[chosen_i] - supply[secondPosition[chosen_j]] >= supply_awal[chosen_i]) {
                        if (allocation[chosen_i][chosen_j] < supply[secondPosition[chosen_j]]) {
                            allocation[secondPosition[chosen_j]][chosen_j] = allocation[chosen_i][chosen_j];
                            allocation[chosen_i][chosen_j] = 0;
                            supply[secondPosition[chosen_j]] -= allocation[secondPosition[chosen_j]][chosen_j];
                            supply[chosen_i] += allocation[secondPosition[chosen_j]][chosen_j];
                        } else if (allocation[chosen_i][chosen_j] >= supply[secondPosition[chosen_j]]) {
                            allocation[secondPosition[chosen_j]][chosen_j] = supply[secondPosition[chosen_j]];
                            allocation[chosen_i][chosen_j] -= allocation[secondPosition[chosen_j]][chosen_j];
                            supply[secondPosition[chosen_j]] = 0;
                            supply[chosen_i] += allocation[secondPosition[chosen_j]][chosen_j];
                        }
                    } else if (total_allocation[chosen_i] - supply[secondPosition[chosen_j]] < supply_awal[chosen_i]) {
                        if (total_allocation[chosen_i] - allocation[chosen_i][chosen_j] <= supply_awal[chosen_i]) {
                            int tmp = allocation[chosen_i][chosen_j];
                            allocation[chosen_i][chosen_j] += supply[chosen_i];
                            allocation[secondPosition[chosen_j]][chosen_j] = tmp - allocation[chosen_i][chosen_j];
                            supply[secondPosition[chosen_j]] -= allocation[secondPosition[chosen_j]][chosen_j];
                            supply[chosen_i] = 0;
                        } else if (total_allocation[chosen_i] - allocation[chosen_i][chosen_j] > supply_awal[chosen_i]) {
                            allocation[secondPosition[chosen_j]][chosen_j] = allocation[chosen_i][chosen_j];
                            allocation[chosen_i][chosen_j] = 0;
                            supply[secondPosition[chosen_j]] -= allocation[secondPosition[chosen_j]][chosen_j];
                            supply[chosen_i] += allocation[secondPosition[chosen_j]][chosen_j];
                        }
                    }
                } else if (supply[secondPosition[chosen_j]] < 0) {
                    int tmp = allocation[chosen_i][chosen_j];
                    allocation[chosen_i][chosen_j] += supply[chosen_i];
                    allocation[secondPosition[chosen_j]][chosen_j] = tmp - allocation[chosen_i][chosen_j];
                    supply[secondPosition[chosen_j]] -= allocation[secondPosition[chosen_j]][chosen_j];
                    supply[chosen_i] = 0;
                } else {
                    break;
                }
            }

            /* mengecek status row */
            if (supply[chosen_i] == 0) {
                for (j = 0; j < jumlah_demand; j++) if (allocation[chosen_i][j] == -1) allocation[chosen_i][j] = 0;
                row_status[chosen_i] = 0;
            } else if (supply[chosen_i] < 0) row_status[chosen_i] = 1;
            else if (supply[chosen_i] > 0) row_status[chosen_i] = 2;

            if (supply[secondPosition[chosen_j]] == 0) {
                for (j = 0; j < jumlah_demand; j++) if (allocation[secondPosition[chosen_j]][j] == -1) allocation[secondPosition[chosen_j]][j] = 0;
                row_status[secondPosition[chosen_j]] = 0;
            } else if (supply[secondPosition[chosen_j]] < 0) row_status[secondPosition[chosen_j]] = 1;
            else if (supply[secondPosition[chosen_j]] > 0) row_status[secondPosition[chosen_j]] = 2;

            if (!benchmark_mode) {
                for (p = 0; p < jumlah_supply; p++) {
                    for (q = 0; q < jumlah_demand; q++) {
                        if (allocation[p][q] == -1 || allocation[p][q] == 0) printf("%d\t", cost[p][q]);
                        else printf("%d=>%d\t", temp_cost[p][q], allocation[p][q]);
                    }
                    printf("| %d  (unmet=%d)\n", supply[p], row_status[p]);
                }
                for (q = 0; q < jumlah_demand; q++) printf("_______\t");
                printf("\n");
                for (q = 0; q < jumlah_demand; q++) printf("%d\t", demand[q]);
                if (row_status[chosen_i] == 1) printf("\nmasih unmet\n");
                printf("\n--------------------------------------------------------\n\n");
            }

            if (row_status[chosen_i] != 1) break;
            else if (row_status[chosen_i] == 1) {
                min_diff = INT_MAX;
                int next_j = -1;
                for (j = 0; j < jumlah_demand; j++) {
                    if (allocation[chosen_i][j] > 0) {
                        min_val = INT_MAX;
                        secondPosition[j] = -1;
                        for (i = 0; i < jumlah_supply; i++) {
                            if (cost[i][j] < min_val && allocation[i][j] == -1) {
                                min_val = cost[i][j];
                                secondPosition[j] = i;
                            }
                        }
                        if (secondPosition[j] != -1) {
                            diff_arr[j] = cost[secondPosition[j]][j] - cost[chosen_i][j];
                            if (diff_arr[j] < min_diff) {
                                min_diff = diff_arr[j];
                                next_j = j;
                            }
                        }
                    }
                }
                chosen_j = next_j;
                if (chosen_j == -1 || secondPosition[chosen_j] == -1) break;
                if (!benchmark_mode) {
                    printf("selanjutnya yang terpilih adalah '%d' [%d][%d]\n\n", cost[chosen_i][chosen_j], chosen_i + 1, chosen_j + 1);
                }
            }
        }

        int akhir = 1;
        for (i = 0; i < jumlah_supply; i++) if (supply[i] < 0) akhir = 0;
        if (akhir == 1) break;
    }

    long long sum = 0;
    for (i = 0; i < jumlah_supply; i++) {
        for (j = 0; j < jumlah_demand; j++) {
            if (allocation[i][j] > 0) sum += (long long)allocation[i][j] * cost[i][j];
        }
    }

    /* Feasibility check */
    int feasible = 1;
    for (i = 0; i < jumlah_supply; i++) {
        long long r_sum = 0;
        for (j = 0; j < jumlah_demand; j++) {
            if (allocation[i][j] == -1) continue;
            if (allocation[i][j] < 0) feasible = 0;
            r_sum += allocation[i][j];
        }
        if (r_sum != orig_supply[i]) feasible = 0;
    }
    for (j = 0; j < jumlah_demand; j++) {
        long long c_sum = 0;
        for (i = 0; i < jumlah_supply; i++) {
            if (allocation[i][j] > 0) c_sum += allocation[i][j];
        }
        if (c_sum != orig_demand[j]) feasible = 0;
    }

    clock_t end_time = clock();
    double elapsed_ms = ((double)(end_time - start_time) / CLOCKS_PER_SEC) * 1000.0;

    if (benchmark_mode) {
        printf("METHOD:BCE,STATUS:SUCCESS,COST:%lld,FEASIBLE:%d,TIME_MS:%.4f,ITER:%d\n",
               sum, feasible, elapsed_ms, iter_count);
    } else {
        printf("\n------akhir-------\n");
        printf("total biaya = %lld\n------------------\n", sum);
    }

    return 0;
}
