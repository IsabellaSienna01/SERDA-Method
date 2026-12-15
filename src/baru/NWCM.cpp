#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_DIM 256

int main(int argc, char *argv[]) {
    int r, c, msizerow, msizecol;
    int orig_rows, orig_cols;
    static int matrix[MAX_DIM][MAX_DIM];
    static int supply[MAX_DIM], demand[MAX_DIM];
    static int orig_supply[MAX_DIM], orig_demand[MAX_DIM];
    static int value[MAX_DIM][MAX_DIM];
    long long cost = 0;

    const char *filename = "p1717.txt";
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
            printf("METHOD:NWCM,STATUS:ERROR,COST:0,FEASIBLE:0,TIME_MS:0.0\n");
        }
        return 1;
    }

    if (fscanf(in, "%d %d", &msizerow, &msizecol) != 2) {
        fclose(in);
        if (benchmark_mode) {
            printf("METHOD:NWCM,STATUS:ERROR,COST:0,FEASIBLE:0,TIME_MS:0.0\n");
        }
        return 1;
    }

    if (msizerow <= 0 || msizecol <= 0 || msizerow >= MAX_DIM - 1 || msizecol >= MAX_DIM - 1) {
        fclose(in);
        if (benchmark_mode) {
            printf("METHOD:NWCM,STATUS:ERROR,COST:0,FEASIBLE:0,TIME_MS:0.0\n");
        }
        return 1;
    }

    memset(matrix, 0, sizeof(matrix));
    memset(supply, 0, sizeof(supply));
    memset(demand, 0, sizeof(demand));
    memset(orig_supply, 0, sizeof(orig_supply));
    memset(orig_demand, 0, sizeof(orig_demand));
    memset(value, 0, sizeof(value));

    for (r = 0; r < msizerow; r++) {
        for (c = 0; c < msizecol; c++) {
            if (fscanf(in, "%d", &matrix[r][c]) != 1) {
                fclose(in);
                if (benchmark_mode) printf("METHOD:NWCM,STATUS:ERROR,COST:0,FEASIBLE:0,TIME_MS:0.0\n");
                return 1;
            }
        }
    }

    long long total_supply = 0, total_demand = 0;
    for (r = 0; r < msizerow; r++) {
        if (fscanf(in, "%d", &supply[r]) != 1) {
            fclose(in);
            if (benchmark_mode) printf("METHOD:NWCM,STATUS:ERROR,COST:0,FEASIBLE:0,TIME_MS:0.0\n");
            return 1;
        }
        total_supply += supply[r];
    }

    for (c = 0; c < msizecol; c++) {
        if (fscanf(in, "%d", &demand[c]) != 1) {
            fclose(in);
            if (benchmark_mode) printf("METHOD:NWCM,STATUS:ERROR,COST:0,FEASIBLE:0,TIME_MS:0.0\n");
            return 1;
        }
        total_demand += demand[c];
    }
    fclose(in);

    /* Balancing dengan dummy row/col berbiaya 0 */
    if (total_supply > total_demand) {
        for (r = 0; r < msizerow; r++) matrix[r][msizecol] = 0;
        demand[msizecol] = (int)(total_supply - total_demand);
        msizecol++;
    } else if (total_demand > total_supply) {
        for (c = 0; c < msizecol; c++) matrix[msizerow][c] = 0;
        supply[msizerow] = (int)(total_demand - total_supply);
        msizerow++;
    }

    orig_rows = msizerow;
    orig_cols = msizecol;
    for (r = 0; r < orig_rows; r++) orig_supply[r] = supply[r];
    for (c = 0; c < orig_cols; c++) orig_demand[c] = demand[c];

    /* North-West Corner Method */
    r = 0;
    c = 0;
    int iter_count = 0;
    while (r < msizerow && c < msizecol) {
        iter_count++;
        int q = (supply[r] < demand[c]) ? supply[r] : demand[c];
        value[r][c] = q;
        supply[r] -= q;
        demand[c] -= q;

        if (supply[r] == 0 && demand[c] == 0) {
            r++;
            c++;
        } else if (supply[r] == 0) {
            r++;
        } else {
            c++;
        }
    }

    cost = 0;
    for (r = 0; r < msizerow; r++) {
        for (c = 0; c < msizecol; c++) {
            cost += (long long)matrix[r][c] * value[r][c];
        }
    }

    /* Feasibility check */
    int feasible = 1;
    for (r = 0; r < orig_rows; r++) {
        long long r_sum = 0;
        for (c = 0; c < orig_cols; c++) {
            if (value[r][c] < 0) feasible = 0;
            r_sum += value[r][c];
        }
        if (r_sum != orig_supply[r]) feasible = 0;
    }
    for (c = 0; c < orig_cols; c++) {
        long long c_sum = 0;
        for (r = 0; r < orig_rows; r++) {
            c_sum += value[r][c];
        }
        if (c_sum != orig_demand[c]) feasible = 0;
    }

    clock_t end_time = clock();
    double elapsed_ms = ((double)(end_time - start_time) / CLOCKS_PER_SEC) * 1000.0;

    if (benchmark_mode) {
        printf("METHOD:NWCM,STATUS:SUCCESS,COST:%lld,FEASIBLE:%d,TIME_MS:%.4f,ITER:%d\n",
               cost, feasible, elapsed_ms, iter_count);
    } else {
        printf("\n");
        for (r = 0; r < msizerow; r++) {
            for (c = 0; c < msizecol; c++) {
                printf("\n Value[%d][%d]=%d", r + 1, c + 1, value[r][c]);
            }
        }

        printf("\n The Transportation Problem \n");
        for (r = 0; r < msizerow; r++) {
            for (c = 0; c < msizecol; c++) {
                printf("\t%d", matrix[r][c]);
            }
            printf("\n");
        }

        printf("\n\n The Initial Matrix \n");
        for (r = 0; r < msizerow; r++) {
            for (c = 0; c < msizecol; c++) {
                printf("\t%d", value[r][c]);
            }
            printf("\n");
        }
        printf("\n Cost=%lld\n", cost);
    }

    return 0;
}
