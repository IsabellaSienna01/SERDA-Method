#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <time.h>

#define MAX_DIM 256

static int supply[MAX_DIM];
static int demand[MAX_DIM];
static int orig_supply[MAX_DIM];
static int orig_demand[MAX_DIM];
static int cost[MAX_DIM][MAX_DIM];
static int v_cost[MAX_DIM][MAX_DIM];
static int h_cost[MAX_DIM][MAX_DIM];
static int tocm_cost[MAX_DIM][MAX_DIM];
static int allocation[MAX_DIM][MAX_DIM];
static int row_status[MAX_DIM];
static int h_min[MAX_DIM];
static int v_min[MAX_DIM];
static int min_arr[MAX_DIM];
static int min_position[MAX_DIM];
static int penalty[MAX_DIM];

int max_allocation(int i, int j);

int main(int argc, char *argv[]) {
    int i, j, jumlah_supply, jumlah_demand;
    int count = 1;

    const char *filename = "n03.txt";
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
            printf("METHOD:TOCM-TDM1,STATUS:ERROR,COST:0,FEASIBLE:0,TIME_MS:0.0\n");
        }
        return 1;
    }

    if (fscanf(in, "%d %d", &jumlah_supply, &jumlah_demand) != 2) {
        fclose(in);
        if (benchmark_mode) printf("METHOD:TOCM-TDM1,STATUS:ERROR,COST:0,FEASIBLE:0,TIME_MS:0.0\n");
        return 1;
    }

    if (jumlah_supply <= 0 || jumlah_demand <= 0 ||
        jumlah_supply >= MAX_DIM - 1 || jumlah_demand >= MAX_DIM - 1) {
        fclose(in);
        if (benchmark_mode) printf("METHOD:TOCM-TDM1,STATUS:ERROR,COST:0,FEASIBLE:0,TIME_MS:0.0\n");
        return 1;
    }

    memset(cost, 0, sizeof(cost));
    memset(supply, 0, sizeof(supply));
    memset(demand, 0, sizeof(demand));

    /* input cost */
    for (i = 0; i < jumlah_supply; i++) {
        for (j = 0; j < jumlah_demand; j++) {
            if (fscanf(in, "%d", &cost[i][j]) != 1) {
                fclose(in);
                if (benchmark_mode) printf("METHOD:TOCM-TDM1,STATUS:ERROR,COST:0,FEASIBLE:0,TIME_MS:0.0\n");
                return 1;
            }
        }
    }

    /* input supply */
    long long total_supply = 0, total_demand = 0;
    for (i = 0; i < jumlah_supply; i++) {
        if (fscanf(in, "%d", &supply[i]) != 1) {
            fclose(in);
            if (benchmark_mode) printf("METHOD:TOCM-TDM1,STATUS:ERROR,COST:0,FEASIBLE:0,TIME_MS:0.0\n");
            return 1;
        }
        total_supply += supply[i];
    }

    /* input demand */
    for (i = 0; i < jumlah_demand; i++) {
        if (fscanf(in, "%d", &demand[i]) != 1) {
            fclose(in);
            if (benchmark_mode) printf("METHOD:TOCM-TDM1,STATUS:ERROR,COST:0,FEASIBLE:0,TIME_MS:0.0\n");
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
        jumlah_supply++;
        total_supply = total_demand;
    }

    for (i = 0; i < jumlah_supply; i++) orig_supply[i] = supply[i];
    for (j = 0; j < jumlah_demand; j++) orig_demand[j] = demand[j];

    /* mengeset semua alokasi dan row_status menjadi -1 */
    for (i = 0; i < jumlah_supply; i++) {
        row_status[i] = -1;
        for (j = 0; j < jumlah_demand; j++) {
            allocation[i][j] = -1;
        }
    }

    /* mencari cost terkecil tiap baris */
    for (i = 0; i < jumlah_supply; i++) {
        h_min[i] = INT_MAX;
        for (j = 0; j < jumlah_demand; j++) {
            if (cost[i][j] < h_min[i]) h_min[i] = cost[i][j];
        }
    }

    /* mencari cost terkecil tiap kolom */
    for (j = 0; j < jumlah_demand; j++) {
        v_min[j] = INT_MAX;
        for (i = 0; i < jumlah_supply; i++) {
            if (cost[i][j] < v_min[j]) v_min[j] = cost[i][j];
        }
    }

    /* menentukan h_cost */
    for (i = 0; i < jumlah_supply; i++) {
        for (j = 0; j < jumlah_demand; j++) {
            h_cost[i][j] = cost[i][j] - h_min[i];
        }
    }

    /* menentukan v_cost */
    for (i = 0; i < jumlah_supply; i++) {
        for (j = 0; j < jumlah_demand; j++) {
            v_cost[i][j] = cost[i][j] - v_min[j];
        }
    }

    /* menghitung matrix TOCM */
    for (i = 0; i < jumlah_supply; i++) {
        for (j = 0; j < jumlah_demand; j++) {
            tocm_cost[i][j] = v_cost[i][j] + h_cost[i][j];
        }
    }

    if (!benchmark_mode) {
        printf("\n\n\n");
        printf("matrix TOCM\n");
        for (i = 0; i < jumlah_supply; i++) {
            for (j = 0; j < jumlah_demand; j++) {
                printf("%d\t", tocm_cost[i][j]);
            }
            printf("\n");
        }
    }

    int max_iter = 2000;
    int iter_count = 0;
    while (max_iter-- > 0) {
        if (!benchmark_mode) {
            printf("=== ITERASI KE-%d ===\n", count++);
        }
        if (total_supply != total_demand) {
            if (!benchmark_mode) printf("\nsoal unbalance\n");
            break;
        }

        /* Pre-mark zero-supply or zero-demand lines if any remain */
        /* Note: preserve exact loop flow; only guard indices */

        /* mencari minimal cost tiap baris pada matrix TOCM */
        for (i = 0; i < jumlah_supply; i++) {
            min_arr[i] = INT_MAX;
            min_position[i] = -1;
            if (row_status[i] == -1) {
                for (j = 0; j < jumlah_demand; j++) {
                    if (tocm_cost[i][j] < min_arr[i] && allocation[i][j] == -1) {
                        min_arr[i] = tocm_cost[i][j];
                        min_position[i] = j;
                    } else if (tocm_cost[i][j] == min_arr[i] && allocation[i][j] == -1) {
                        if (min_position[i] == -1 || max_allocation(i, j) > max_allocation(i, min_position[i])) {
                            min_arr[i] = tocm_cost[i][j];
                            min_position[i] = j;
                        }
                    }
                }
            }
        }

        /* menghitung penalty tiap baris */
        for (i = 0; i < jumlah_supply; i++) {
            penalty[i] = 0;
            if (row_status[i] == -1) {
                for (j = 0; j < jumlah_demand; j++) {
                    if (allocation[i][j] == -1) penalty[i] += tocm_cost[i][j] - min_arr[i];
                }
            }
        }

        /* mencari penalty terbesar */
        int chosen_row = -1, max = -1;
        for (i = 0; i < jumlah_supply; i++) {
            if (row_status[i] != -1 || min_position[i] == -1) continue;
            if (penalty[i] > max) {
                max = penalty[i];
                chosen_row = i;
            } else if (penalty[i] == max) {
                if (chosen_row == -1 || min_arr[i] < min_arr[chosen_row]) {
                    max = penalty[i];
                    chosen_row = i;
                } else if (min_arr[i] == min_arr[chosen_row]) {
                    int total1 = 0, total2 = 0;
                    for (j = 0; j < jumlah_demand; j++) {
                        total1 += tocm_cost[i][j];
                        total2 += tocm_cost[chosen_row][j];
                    }
                    if (total1 > total2) {
                        max = penalty[i];
                        chosen_row = i;
                    } else if (total1 == total2) {
                        if (max_allocation(i, min_position[i]) > max_allocation(chosen_row, min_position[chosen_row])) {
                            max = penalty[i];
                            chosen_row = i;
                        }
                    }
                }
            }
        }

        if (chosen_row == -1) break;
        iter_count++;

        if (!benchmark_mode) {
            printf("\n\nmax penalty baris ke-%d", chosen_row);
        }

        /* mencari next penalty */
        int next_row = -1;
        max = -1;
        for (i = 0; i < jumlah_supply; i++) {
            if (i == chosen_row || row_status[i] != -1 || min_position[i] == -1) continue;
            if (penalty[i] > max) {
                max = penalty[i];
                next_row = i;
            } else if (penalty[i] == max) {
                if (next_row == -1 || min_arr[i] < min_arr[next_row]) {
                    max = penalty[i];
                    next_row = i;
                } else if (min_arr[i] == min_arr[next_row]) {
                    int total1 = 0, total2 = 0;
                    for (j = 0; j < jumlah_demand; j++) {
                        total1 += tocm_cost[i][j];
                        total2 += tocm_cost[next_row][j];
                    }
                    if (total1 > total2) {
                        max = penalty[i];
                        next_row = i;
                    } else if (total1 == total2) {
                        if (max_allocation(i, min_position[i]) > max_allocation(next_row, min_position[next_row])) {
                            max = penalty[i];
                            next_row = i;
                        }
                    }
                }
            }
        }

        if (!benchmark_mode) {
            if (next_row != -1) printf("\nnext penalty baris ke-%d", next_row);
            else printf("\ntidak ada next-row\n");
        }

        /* apabila minimal cost chosen row <> 0 */
        if (tocm_cost[chosen_row][min_position[chosen_row]] != 0) {
            allocation[chosen_row][min_position[chosen_row]] = max_allocation(chosen_row, min_position[chosen_row]);
            supply[chosen_row] -= allocation[chosen_row][min_position[chosen_row]];
            demand[min_position[chosen_row]] -= allocation[chosen_row][min_position[chosen_row]];
        }
        /* apabila minimal cost chosen row = 0 */
        else if (next_row != -1) {
            int menang_now = 0, menang_next = 0;
            for (j = 0; j < jumlah_demand; j++) {
                if (allocation[chosen_row][j] == -1) {
                    if (tocm_cost[chosen_row][j] >= tocm_cost[next_row][j]) menang_now++;
                    else if (tocm_cost[chosen_row][j] < tocm_cost[next_row][j]) menang_next++;
                }
            }

            if (menang_next > menang_now) {
                allocation[next_row][min_position[next_row]] = max_allocation(next_row, min_position[next_row]);
                supply[next_row] -= allocation[next_row][min_position[next_row]];
                demand[min_position[next_row]] -= allocation[next_row][min_position[next_row]];
            } else {
                allocation[chosen_row][min_position[chosen_row]] = max_allocation(chosen_row, min_position[chosen_row]);
                supply[chosen_row] -= allocation[chosen_row][min_position[chosen_row]];
                demand[min_position[chosen_row]] -= allocation[chosen_row][min_position[chosen_row]];
            }
        }
        /* apabila sudah tidak ada next row */
        else {
            allocation[chosen_row][min_position[chosen_row]] = max_allocation(chosen_row, min_position[chosen_row]);
            supply[chosen_row] -= allocation[chosen_row][min_position[chosen_row]];
            demand[min_position[chosen_row]] -= allocation[chosen_row][min_position[chosen_row]];
        }

        /* satisfy row */
        int end = 0;
        for (i = 0; i < jumlah_supply; i++) {
            row_status[i] = -1;
            if (supply[i] == 0) {
                for (j = 0; j < jumlah_demand; j++) {
                    if (allocation[i][j] == -1) allocation[i][j] = 0;
                }
                row_status[i] = 0;
            }
            if (row_status[i] == -1) end = -1;
        }

        /* satisfy kolom */
        for (j = 0; j < jumlah_demand; j++) {
            if (demand[j] == 0) {
                for (i = 0; i < jumlah_supply; i++) {
                    if (allocation[i][j] == -1) allocation[i][j] = 0;
                }
            }
        }

        if (!benchmark_mode) {
            printf("\n\n\n");
            printf("ALOKASI\n");
            for (i = 0; i < jumlah_supply; i++) {
                for (j = 0; j < jumlah_demand; j++) {
                    if (allocation[i][j] != -1) printf("%d\t", allocation[i][j]);
                    else printf("X\t");
                }
                printf("-- %d\n", supply[i]);
            }
            printf("\n");
            for (j = 0; j < jumlah_demand; j++) printf("%d\t", demand[j]);
        }

        if (end == 0) break;
    }

    /* menghitung total */
    long long result = 0;
    for (i = 0; i < jumlah_supply; i++) {
        for (j = 0; j < jumlah_demand; j++) {
            if (allocation[i][j] > 0) {
                result += (long long)allocation[i][j] * cost[i][j];
            }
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
        printf("METHOD:TOCM-TDM1,STATUS:SUCCESS,COST:%lld,FEASIBLE:%d,TIME_MS:%.4f,ITER:%d\n",
               result, feasible, elapsed_ms, iter_count);
    } else {
        printf("\n\n------akhir-------\n");
        printf("total biaya = %lld\n------------------\n", result);
    }

    return 0;
}

int max_allocation(int i, int j) {
    if (supply[i] < demand[j]) return supply[i];
    else return demand[j];
}
