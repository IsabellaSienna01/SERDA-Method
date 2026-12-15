#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <time.h>

#define MAX_DIM 256

static int jumlah_supply, jumlah_demand;
static long long total_supply = 0, total_demand = 0;
static int cost[MAX_DIM][MAX_DIM];
static int allocation[MAX_DIM][MAX_DIM], total_allocation[MAX_DIM];
static int supply_awal[MAX_DIM];
static int supply[MAX_DIM], demand[MAX_DIM];
static int orig_supply[MAX_DIM], orig_demand[MAX_DIM];
static int min_val, min_pos[MAX_DIM];
static int row_status[MAX_DIM];
static int leastPosition[MAX_DIM], secondPosition[MAX_DIM];
static int min_diff, diff_arr[MAX_DIM];
static int chosen_i, chosen_j;
static int i, j, p, q, balanced;
static int count = 1;

void satisfy_least(void);
void satisfy_second(void);
void drop_all_to_second(void);
void print_state(int indeks);
void totalize_allocation_at_row(int r);
void initiate_allocation(void);
void cross_row(int r);
void print_result(void);

int main(int argc, char *argv[]) {
    const char *filename = "s4.txt";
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
            printf("METHOD:JHM,STATUS:ERROR,COST:0,FEASIBLE:0,TIME_MS:0.0\n");
        }
        return 1;
    }

    if (fscanf(in, "%d %d", &jumlah_supply, &jumlah_demand) != 2) {
        fclose(in);
        if (benchmark_mode) printf("METHOD:JHM,STATUS:ERROR,COST:0,FEASIBLE:0,TIME_MS:0.0\n");
        return 1;
    }

    if (jumlah_supply <= 0 || jumlah_demand <= 0 ||
        jumlah_supply >= MAX_DIM - 1 || jumlah_demand >= MAX_DIM - 1) {
        fclose(in);
        if (benchmark_mode) printf("METHOD:JHM,STATUS:ERROR,COST:0,FEASIBLE:0,TIME_MS:0.0\n");
        return 1;
    }

    memset(cost, 0, sizeof(cost));
    memset(supply, 0, sizeof(supply));
    memset(demand, 0, sizeof(demand));
    total_supply = 0;
    total_demand = 0;

    /* input cost */
    for (i = 0; i < jumlah_supply; i++) {
        for (j = 0; j < jumlah_demand; j++) {
            if (fscanf(in, "%d", &cost[i][j]) != 1) {
                fclose(in);
                if (benchmark_mode) printf("METHOD:JHM,STATUS:ERROR,COST:0,FEASIBLE:0,TIME_MS:0.0\n");
                return 1;
            }
        }
    }

    /* input supply */
    for (i = 0; i < jumlah_supply; i++) {
        if (fscanf(in, "%d", &supply[i]) != 1) {
            fclose(in);
            if (benchmark_mode) printf("METHOD:JHM,STATUS:ERROR,COST:0,FEASIBLE:0,TIME_MS:0.0\n");
            return 1;
        }
        total_supply += supply[i];
        supply_awal[i] = supply[i];
    }

    /* input demand */
    for (i = 0; i < jumlah_demand; i++) {
        if (fscanf(in, "%d", &demand[i]) != 1) {
            fclose(in);
            if (benchmark_mode) printf("METHOD:JHM,STATUS:ERROR,COST:0,FEASIBLE:0,TIME_MS:0.0\n");
            return 1;
        }
        total_demand += demand[i];
    }
    fclose(in);

    /* Balancing dengan dummy row/col berbiaya 0 */
    if (total_supply > total_demand) {
        for (i = 0; i < jumlah_supply; i++) cost[i][jumlah_demand] = 0;
        demand[jumlah_demand] = (int)(total_supply - total_demand);
        jumlah_demand++;
        total_demand = total_supply;
    } else if (total_demand > total_supply) {
        for (j = 0; j < jumlah_demand; j++) cost[jumlah_supply][j] = 0;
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
    if (total_supply == total_demand) balanced = 1;
    else balanced = 0;

    if (!benchmark_mode) print_state(0);

    /* menginisiasi, mengalokasikan demand kepada cost terkecil tiap kolom */
    initiate_allocation();

    /* menjustifikasi unmet setiap row:
     * row status :
     * 1 = unmet ( total demand > supply )
     * 2 = tidak unmet ( total demand <= supply )
     */
    for (i = 0; i < jumlah_supply; i++) {
        totalize_allocation_at_row(i);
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
        /* mencari least, second, dan diff tiap cell pada unmet row */
        min_diff = INT_MAX;
        chosen_i = -1;
        chosen_j = -1;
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

                /* mencari diff tiap kolom dan diff terkecil */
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
            print_state(1);
            printf("maka yang terpilih adalah %d [%d][%d]\n\n", cost[chosen_i][chosen_j], chosen_i, chosen_j);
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
                totalize_allocation_at_row(i);
            }

            /* buang */
            if (balanced == 1) {
                /* apabila least != second */
                if (cost[chosen_i][chosen_j] != cost[secondPosition[chosen_j]][chosen_j]) {
                    satisfy_least();
                }
                /* apabila least == second */
                else if (cost[chosen_i][chosen_j] == cost[secondPosition[chosen_j]][chosen_j]) {
                    int total_cost_least = 0, total_cost_second = 0;

                    for (j = 0; j < jumlah_demand; j++) {
                        total_cost_least += cost[chosen_i][j];
                        total_cost_second += cost[secondPosition[chosen_j]][j];
                    }

                    if (total_cost_least < total_cost_second) {
                        drop_all_to_second();
                    } else if (total_cost_least > total_cost_second) {
                        satisfy_least();
                    } else {
                        /* Fallback aman jika total cost juga sama agar tidak infinite loop */
                        satisfy_least();
                    }
                }
            } else if (balanced == 0) {
                if (supply[secondPosition[chosen_j]] > 0) {
                    if (total_allocation[chosen_i] - supply[secondPosition[chosen_j]] >= supply_awal[chosen_i]) {
                        satisfy_second();
                    } else if (total_allocation[chosen_i] - supply[secondPosition[chosen_j]] < supply_awal[chosen_i]) {
                        satisfy_least();
                    }
                } else if (supply[secondPosition[chosen_j]] < 0) {
                    satisfy_least();
                } else {
                    break;
                }
            }

            /* mengecek status least row */
            if (supply[chosen_i] == 0) {
                cross_row(chosen_i);
                row_status[chosen_i] = 0;
            } else if (supply[chosen_i] < 0) row_status[chosen_i] = 1;
            else if (supply[chosen_i] > 0) row_status[chosen_i] = 2;

            /* mengecek status second row */
            if (supply[secondPosition[chosen_j]] == 0) {
                cross_row(secondPosition[chosen_j]);
                row_status[secondPosition[chosen_j]] = 0;
            } else if (supply[secondPosition[chosen_j]] < 0) row_status[secondPosition[chosen_j]] = 1;
            else if (supply[secondPosition[chosen_j]] > 0) row_status[secondPosition[chosen_j]] = 2;

            if (!benchmark_mode) print_state(1);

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
                    printf("selanjutnya yang terpilih adalah %d [%d][%d]\n\n", cost[chosen_i][chosen_j], chosen_i, chosen_j);
                }
            }
        }

        /* mengecek apakah masih ada row yang unmet */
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
        printf("METHOD:JHM,STATUS:SUCCESS,COST:%lld,FEASIBLE:%d,TIME_MS:%.4f,ITER:%d\n",
               sum, feasible, elapsed_ms, iter_count);
    } else {
        print_result();
    }

    return 0;
}

void satisfy_least(void) {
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

void drop_all_to_second(void) {
    allocation[secondPosition[chosen_j]][chosen_j] = allocation[chosen_i][chosen_j];
    allocation[chosen_i][chosen_j] = 0;
    supply[secondPosition[chosen_j]] -= allocation[secondPosition[chosen_j]][chosen_j];
    supply[chosen_i] += allocation[secondPosition[chosen_j]][chosen_j];
}

void satisfy_second(void) {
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

void print_state(int indeks) {
    printf("\n\n");
    for (p = 0; p < jumlah_supply; p++) {
        for (q = 0; q < jumlah_demand; q++) {
            if (allocation[p][q] == -1) printf("X\t");
            else printf("%d\t", allocation[p][q]);
        }
        printf("- %d\t", supply[p]);
        if (indeks == 1 && row_status[p] == 1) printf("(unmet)");
        printf("\n");
    }
    printf("\n");
    for (q = 0; q < jumlah_demand; q++) printf("%d\t", demand[q]);
    if (indeks == 1 && chosen_i >= 0 && row_status[chosen_i] == 1) printf("\nmasih unmet");
    printf("\n\n");
}

void initiate_allocation(void) {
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
}

void totalize_allocation_at_row(int r) {
    total_allocation[r] = 0;
    for (j = 0; j < jumlah_demand; j++) {
        if (allocation[r][j] != -1) total_allocation[r] += allocation[r][j];
    }
}

void cross_row(int r) {
    for (j = 0; j < jumlah_demand; j++) {
        if (allocation[r][j] == -1) allocation[r][j] = 0;
    }
}

void print_result(void) {
    printf("\n\n------akhir-------\n");
    long long sum = 0;
    for (i = 0; i < jumlah_supply; i++) {
        for (j = 0; j < jumlah_demand; j++) {
            if (allocation[i][j] != -1) sum += (long long)allocation[i][j] * cost[i][j];
        }
    }
    printf("total biaya = %lld\n------------------\n", sum);
}
