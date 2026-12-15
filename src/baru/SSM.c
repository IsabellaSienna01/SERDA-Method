#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_S 256
#define MAX_D 256

int main(int argc, char *argv[]) {
    int jumlah_supply, jumlah_demand, p, q;
    long long total_supply = 0, total_demand = 0;

    const char *filename = "ss5.txt";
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
            printf("METHOD:SSM,STATUS:ERROR,COST:0,FEASIBLE:0,TIME_MS:0.0\n");
        }
        return 1;
    }

    int coordinat;
    int jumlah_ER;
    int temp = 0;
    int coorselisih;
    long long total_alloc = 0;

    if (fscanf(in, "%d %d", &jumlah_supply, &jumlah_demand) != 2) {
        fclose(in);
        if (benchmark_mode) printf("METHOD:SSM,STATUS:ERROR,COST:0,FEASIBLE:0,TIME_MS:0.0\n");
        return 1;
    }

    if (jumlah_supply <= 0 || jumlah_demand <= 0 ||
        jumlah_supply >= MAX_S - 1 || jumlah_demand >= MAX_D - 1) {
        fclose(in);
        if (benchmark_mode) printf("METHOD:SSM,STATUS:ERROR,COST:0,FEASIBLE:0,TIME_MS:0.0\n");
        return 1;
    }

    static int cost[MAX_S][MAX_D];
    static int alloc[MAX_S][MAX_D];
    static int allocation[MAX_S][MAX_D];
    static int total_alloc_baris[MAX_S];
    static int supply[MAX_S];
    static int demand[MAX_D];
    static int orig_supply[MAX_S];
    static int orig_demand[MAX_D];
    static int arr[MAX_S];
    static int satisfy[MAX_S];

    static int flc[MAX_D];
    static int slc[MAX_D];
    static int diff[MAX_D];
    static int konflik[MAX_D];
    int itertemp = 0;

    memset(cost, 0, sizeof(cost));
    memset(alloc, 0, sizeof(alloc));
    memset(supply, 0, sizeof(supply));
    memset(demand, 0, sizeof(demand));

    /* Input Cost */
    for (int i = 0; i < jumlah_supply; i++) {
        for (int j = 0; j < jumlah_demand; j++) {
            if (fscanf(in, "%d", &cost[i][j]) != 1) {
                fclose(in);
                if (benchmark_mode) printf("METHOD:SSM,STATUS:ERROR,COST:0,FEASIBLE:0,TIME_MS:0.0\n");
                return 1;
            }
        }
    }

    /* Input Supply */
    for (int i = 0; i < jumlah_supply; i++) {
        if (fscanf(in, "%d", &supply[i]) != 1) {
            fclose(in);
            if (benchmark_mode) printf("METHOD:SSM,STATUS:ERROR,COST:0,FEASIBLE:0,TIME_MS:0.0\n");
            return 1;
        }
        total_supply += supply[i];
    }

    /* Input Demand */
    for (int i = 0; i < jumlah_demand; i++) {
        if (fscanf(in, "%d", &demand[i]) != 1) {
            fclose(in);
            if (benchmark_mode) printf("METHOD:SSM,STATUS:ERROR,COST:0,FEASIBLE:0,TIME_MS:0.0\n");
            return 1;
        }
        total_demand += demand[i];
    }
    fclose(in);

    /* Balancing dengan dummy row/col berbiaya 0 */
    if (total_supply > total_demand) {
        int dummy_col = jumlah_demand;
        for (int i = 0; i < jumlah_supply; i++) cost[i][dummy_col] = 0;
        demand[dummy_col] = (int)(total_supply - total_demand);
        jumlah_demand++;
    } else if (total_demand > total_supply) {
        int dummy_row = jumlah_supply;
        for (int j = 0; j < jumlah_demand; j++) cost[dummy_row][j] = 0;
        supply[dummy_row] = (int)(total_demand - total_supply);
        jumlah_supply++;
    }

    for (int i = 0; i < jumlah_supply; i++) orig_supply[i] = supply[i];
    for (int j = 0; j < jumlah_demand; j++) orig_demand[j] = demand[j];

    /* Mengeset alokasi semua cell menjadi -1 */
    for (int i = 0; i < jumlah_supply; i++) {
        for (int j = 0; j < jumlah_demand; j++) {
            allocation[i][j] = -1;
        }
    }

    if (!benchmark_mode) {
        printf("Jumlah Supply: %d\n", jumlah_supply);
        printf("Jumlah Demand: %d\n", jumlah_demand);
        printf("\n\n(Tabel Awal)");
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
        printf("\n--------------------------------------------\n\n");
    }

    for (p = 0; p < jumlah_supply; p++) {
        for (q = 0; q < jumlah_demand; q++) {
            alloc[p][q] = 0;
        }
    }

    /* Cari cost terkecil pada tiap kolom */
    for (p = 0; p < jumlah_demand; p++) {
        coordinat = 0;
        for (q = 0; q < jumlah_supply; q++) {
            if (cost[coordinat][p] > cost[q][p])
                coordinat = q;
            if (!benchmark_mode) printf("%d\t", cost[q][p]);
        }
        if (!benchmark_mode) printf("lokasi min : %d,%d\n", coordinat, p);
        alloc[coordinat][p] = demand[p];
    }

    while (1) {
        if (!benchmark_mode) printf("ITER %d\n\n\n", itertemp);
        jumlah_ER = 0;

        for (p = 0; p < jumlah_supply; p++) {
            arr[p] = 0;
            satisfy[p] = 0;
            total_alloc_baris[p] = 0;
            for (q = 0; q < jumlah_demand; q++) {
                if (!benchmark_mode) printf("%d [%d]\t", cost[p][q], alloc[p][q]);
                total_alloc_baris[p] = total_alloc_baris[p] + alloc[p][q];
            }

            if (!benchmark_mode) {
                printf("| %d\tTotal alloc : %d\t", supply[p], total_alloc_baris[p]);
            }
            if (total_alloc_baris[p] > supply[p]) {
                if (!benchmark_mode) printf("Status : ER\t");
                arr[p] = 1;
                jumlah_ER++;
            } else if (total_alloc_baris[p] == supply[p]) {
                if (!benchmark_mode) printf("Status = SATISFY");
                satisfy[p] = 1;
            }
            if (!benchmark_mode) printf("\n");
        }
        if (!benchmark_mode) printf("\n");

        if (jumlah_ER == 0) {
            if (!benchmark_mode) printf("Sudah habis\n");
            break;
        }
        itertemp++;
        if (itertemp >= 2000) {
            if (!benchmark_mode) printf("ITER LEWATTTTT\n");
            break;
        }

        for (q = 0; q < jumlah_demand; q++) {
            konflik[q] = 0;
            for (p = 0; p < jumlah_supply; p++) {
                if (alloc[p][q] > 0 && arr[p] == 1) {
                    konflik[q] = 1;
                    break;
                }
            }
        }

        /* Menghitung FLC */
        for (q = 0; q < jumlah_demand; q++) {
            flc[q] = -1;
            if (konflik[q] == 1) {
                int iter = 0;
                for (p = 0; p < jumlah_supply; p++) {
                    iter++;
                    if (satisfy[p] != 1 && alloc[p][q] > 0) {
                        temp = cost[p][q];
                        flc[q] = p;
                        break;
                    }
                }
                for (p = iter; p < jumlah_supply; p++) {
                    if (satisfy[p] != 1 && temp > cost[p][q] && alloc[p][q] > 0) {
                        temp = cost[p][q];
                        flc[q] = p;
                    }
                }
            }
        }

        /* Menghitung SLC */
        for (q = 0; q < jumlah_demand; q++) {
            slc[q] = -1;
            if (konflik[q] == 1) {
                int iter = 0;
                for (p = 0; p < jumlah_supply; p++) {
                    iter++;
                    if (flc[q] != p && arr[p] != 1 && satisfy[p] != 1) {
                        temp = cost[p][q];
                        slc[q] = p;
                        break;
                    }
                }
                for (p = iter; p < jumlah_supply; p++) {
                    if (flc[q] != p && arr[p] != 1 && satisfy[p] != 1) {
                        if (temp > cost[p][q]) {
                            temp = cost[p][q];
                            slc[q] = p;
                        }
                    }
                }
            }
        }

        if (!benchmark_mode) printf("\n");

        /* Menyimpan diff tiap kolom */
        for (q = 0; q < jumlah_demand; q++) {
            if (konflik[q] == 1 && flc[q] != -1 && slc[q] != -1) {
                diff[q] = cost[slc[q]][q] - cost[flc[q]][q];
            }
        }

        coorselisih = -1;
        int iter = 0;
        for (q = 0; q < jumlah_demand; q++) {
            iter++;
            if (konflik[q] == 1 && flc[q] != -1 && slc[q] != -1) {
                coorselisih = q;
                break;
            }
        }

        if (coorselisih == -1) break;

        for (q = iter; q < jumlah_demand; q++) {
            if (konflik[q] == 1 && flc[q] != -1 && slc[q] != -1) {
                if (diff[coorselisih] == diff[q]) {
                    if (alloc[flc[coorselisih]][coorselisih] < alloc[flc[q]][q]) {
                        coorselisih = q;
                    }
                } else if (diff[coorselisih] > diff[q]) {
                    coorselisih = q;
                }
            }
        }
        if (!benchmark_mode) printf("Selisih terkecil ada di kolom ke : %d\n", coorselisih);

        int baris_slc = slc[coorselisih];
        int baris_flc = flc[coorselisih];
        if (baris_slc < 0 || baris_flc < 0) break;

        if (supply[baris_flc] == supply[baris_slc]) {
            if (!benchmark_mode) printf("Sama");
            if (total_alloc_baris[baris_flc] - alloc[baris_flc][coorselisih] <= supply[baris_flc]) {
                alloc[baris_flc][coorselisih] -= (total_alloc_baris[baris_flc] - supply[baris_flc]);
                alloc[baris_slc][coorselisih] += (total_alloc_baris[baris_flc] - supply[baris_flc]);
            } else if (total_alloc_baris[baris_slc] + alloc[baris_flc][coorselisih] >= supply[baris_slc]) {
                alloc[baris_slc][coorselisih] += (supply[baris_slc] - total_alloc_baris[baris_slc]);
                alloc[baris_flc][coorselisih] -= (supply[baris_slc] - total_alloc_baris[baris_slc]);
            } else {
                alloc[baris_slc][coorselisih] += alloc[baris_flc][coorselisih];
                alloc[baris_flc][coorselisih] = 0;
            }
        } else if (jumlah_ER >= 2) {
            if (supply[baris_flc] > supply[baris_slc]) {
                if (!benchmark_mode) printf("satisfy supply baris index %d dulu", baris_flc);
                if (total_alloc_baris[baris_flc] - alloc[baris_flc][coorselisih] <= supply[baris_flc]) {
                    alloc[baris_flc][coorselisih] -= (total_alloc_baris[baris_flc] - supply[baris_flc]);
                    alloc[baris_slc][coorselisih] += (total_alloc_baris[baris_flc] - supply[baris_flc]);
                } else {
                    alloc[baris_slc][coorselisih] += alloc[baris_flc][coorselisih];
                    alloc[baris_flc][coorselisih] = 0;
                }
            } else {
                if (!benchmark_mode) printf("satisfy supply baris index %d dulu - else", baris_slc);
                int alloc_sisa = supply[baris_slc] - total_alloc_baris[baris_slc];
                if (alloc_sisa >= alloc[baris_flc][coorselisih]) {
                    if (!benchmark_mode) printf("lebihbesar\n");
                    alloc[baris_slc][coorselisih] += alloc[baris_flc][coorselisih];
                    alloc[baris_flc][coorselisih] = 0;
                } else {
                    if (!benchmark_mode) printf("lebihkecil\n");
                    alloc[baris_slc][coorselisih] = alloc_sisa;
                    alloc[baris_flc][coorselisih] -= alloc_sisa;
                }
            }
        } else {
            if (!benchmark_mode) printf("ER Lebih Kecil \n");
            if (supply[baris_flc] < supply[baris_slc]) {
                if (!benchmark_mode) printf("satisfy supply baris index %d dulu", baris_flc);
                if (total_alloc_baris[baris_flc] - alloc[baris_flc][coorselisih] <= supply[baris_flc]) {
                    alloc[baris_flc][coorselisih] -= (total_alloc_baris[baris_flc] - supply[baris_flc]);
                    alloc[baris_slc][coorselisih] += (total_alloc_baris[baris_flc] - supply[baris_flc]);
                    if (!benchmark_mode) printf("hey");
                } else {
                    alloc[baris_slc][coorselisih] += alloc[baris_flc][coorselisih];
                    alloc[baris_flc][coorselisih] = 0;
                }
            } else {
                if (!benchmark_mode) printf("satisfy supply baris index %d dulu - else", baris_slc);
                int alloc_sisa = supply[baris_slc] - total_alloc_baris[baris_slc];
                if (alloc_sisa >= alloc[baris_flc][coorselisih]) {
                    if (!benchmark_mode) printf("lebihbesar\n");
                    alloc[baris_slc][coorselisih] += alloc[baris_flc][coorselisih];
                    alloc[baris_flc][coorselisih] = 0;
                } else {
                    if (!benchmark_mode) printf("lebihkecil\n");
                    alloc[baris_slc][coorselisih] = alloc_sisa;
                    alloc[baris_flc][coorselisih] -= alloc_sisa;
                }
            }
        }
    }

    if (!benchmark_mode) {
        printf("\n\n");
        for (p = 0; p < jumlah_supply; p++) {
            total_alloc_baris[p] = 0;
            for (q = 0; q < jumlah_demand; q++) {
                printf("%d [%d]\t", cost[p][q], alloc[p][q]);
                total_alloc_baris[p] = total_alloc_baris[p] + alloc[p][q];
            }
            printf("| %d\tTotal alloc : %d\t", supply[p], total_alloc_baris[p]);
            if (total_alloc_baris[p] > supply[p]) {
                printf("Status : ER\t");
            }
            printf("\n");
        }
    }

    total_alloc = 0;
    for (p = 0; p < jumlah_supply; p++) {
        for (q = 0; q < jumlah_demand; q++) {
            total_alloc += (long long)cost[p][q] * alloc[p][q];
        }
    }

    /* Feasibility check */
    int feasible = 1;
    for (p = 0; p < jumlah_supply; p++) {
        long long r_sum = 0;
        for (q = 0; q < jumlah_demand; q++) {
            if (alloc[p][q] < 0) feasible = 0;
            r_sum += alloc[p][q];
        }
        if (r_sum != orig_supply[p]) feasible = 0;
    }
    for (q = 0; q < jumlah_demand; q++) {
        long long c_sum = 0;
        for (p = 0; p < jumlah_supply; p++) {
            c_sum += alloc[p][q];
        }
        if (c_sum != orig_demand[q]) feasible = 0;
    }

    clock_t end_time = clock();
    double elapsed_ms = ((double)(end_time - start_time) / CLOCKS_PER_SEC) * 1000.0;

    if (benchmark_mode) {
        printf("METHOD:SSM,STATUS:SUCCESS,COST:%lld,FEASIBLE:%d,TIME_MS:%.4f,ITER:%d\n",
               total_alloc, feasible, elapsed_ms, itertemp);
    } else {
        printf("\n Total Alokasi tabel adalah: %lld\n", total_alloc);
    }

    return 0;
}
