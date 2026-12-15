#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <time.h>

#define MAX_DIM 256

int main(int argc, char *argv[]) {
    static int c[MAX_DIM][MAX_DIM];
    static int alloc[MAX_DIM][MAX_DIM];
    static int dem[MAX_DIM], sup[MAX_DIM];
    static int orig_dem[MAX_DIM], orig_sup[MAX_DIM];
    static int rf[MAX_DIM], cf[MAX_DIM];
    int i, j, min, m, n, b, d, c2, c1, p = -1, q = -1;
    long long sum = 0;

    const char *filename = "test1.txt";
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
            printf("METHOD:LCM,STATUS:ERROR,COST:0,FEASIBLE:0,TIME_MS:0.0\n");
        }
        return 1;
    }

    if (fscanf(in, "%d %d", &m, &n) != 2) {
        fclose(in);
        if (benchmark_mode) printf("METHOD:LCM,STATUS:ERROR,COST:0,FEASIBLE:0,TIME_MS:0.0\n");
        return 1;
    }

    if (m <= 0 || n <= 0 || m >= MAX_DIM - 1 || n >= MAX_DIM - 1) {
        fclose(in);
        if (benchmark_mode) printf("METHOD:LCM,STATUS:ERROR,COST:0,FEASIBLE:0,TIME_MS:0.0\n");
        return 1;
    }

    memset(c, 0, sizeof(c));
    memset(alloc, 0, sizeof(alloc));
    memset(sup, 0, sizeof(sup));
    memset(dem, 0, sizeof(dem));
    memset(rf, 0, sizeof(rf));
    memset(cf, 0, sizeof(cf));

    for (i = 0; i < m; i++) {
        for (j = 0; j < n; j++) {
            if (fscanf(in, "%d", &c[i][j]) != 1) {
                fclose(in);
                if (benchmark_mode) printf("METHOD:LCM,STATUS:ERROR,COST:0,FEASIBLE:0,TIME_MS:0.0\n");
                return 1;
            }
        }
    }

    long long total_supply = 0, total_demand = 0;
    for (i = 0; i < m; i++) {
        if (fscanf(in, "%d", &sup[i]) != 1) {
            fclose(in);
            if (benchmark_mode) printf("METHOD:LCM,STATUS:ERROR,COST:0,FEASIBLE:0,TIME_MS:0.0\n");
            return 1;
        }
        total_supply += sup[i];
    }

    for (i = 0; i < n; i++) {
        if (fscanf(in, "%d", &dem[i]) != 1) {
            fclose(in);
            if (benchmark_mode) printf("METHOD:LCM,STATUS:ERROR,COST:0,FEASIBLE:0,TIME_MS:0.0\n");
            return 1;
        }
        total_demand += dem[i];
    }
    fclose(in);

    /* Balancing dengan dummy row/col berbiaya 0 */
    if (total_supply > total_demand) {
        for (i = 0; i < m; i++) c[i][n] = 0;
        dem[n] = (int)(total_supply - total_demand);
        n++;
    } else if (total_demand > total_supply) {
        for (j = 0; j < n; j++) c[m][j] = 0;
        sup[m] = (int)(total_demand - total_supply);
        m++;
    }

    for (i = 0; i < m; i++) orig_sup[i] = sup[i];
    for (j = 0; j < n; j++) orig_dem[j] = dem[j];

    if (!benchmark_mode) {
        printf("\nMatrix:\n");
        for (i = 0; i < m; i++) {
            for (j = 0; j < n; j++)
                printf(" %d | ", c[i][j]);
            printf("%d  \n", sup[i]);
        }
        for (j = 0; j < n; j++)
            printf("%d  ", dem[j]);
    }

    for (i = 0; i < m; i++) rf[i] = 0;
    for (i = 0; i < n; i++) cf[i] = 0;
    b = m;
    d = n;
    int iter_count = 0;

    while (b > 0 && d > 0) {
        min = INT_MAX;
        p = -1;
        q = -1;
        for (i = 0; i < m; i++) {
            if (rf[i] != 1) {
                for (j = 0; j < n; j++) {
                    if (cf[j] != 1) {
                        if (min > c[i][j]) {
                            min = c[i][j];
                            p = i;
                            q = j;
                        }
                    }
                }
            }
        }
        if (p < 0 || q < 0) break;
        iter_count++;

        if (sup[p] < dem[q])
            c1 = sup[p];
        else
            c1 = dem[q];

        for (i = 0; i < m; i++) {
            if (rf[i] != 1) {
                for (j = 0; j < n; j++) {
                    if (cf[j] != 1) {
                        if (min == c[i][j]) {
                            if (sup[i] < dem[j])
                                c2 = sup[i];
                            else
                                c2 = dem[j];
                            if (c2 > c1) {
                                c1 = c2;
                                p = i;
                                q = j;
                            }
                        }
                    }
                }
            }
        }

        if (sup[p] < dem[q]) {
            alloc[p][q] += sup[p];
            sum += (long long)c[p][q] * sup[p];
            dem[q] -= sup[p];
            sup[p] = 0;
            rf[p] = 1;
            b--;
        } else if (sup[p] > dem[q]) {
            alloc[p][q] += dem[q];
            sum = sum + (long long)c[p][q] * dem[q];
            sup[p] -= dem[q];
            dem[q] = 0;
            cf[q] = 1;
            d--;
        } else {
            alloc[p][q] += sup[p];
            sum = sum + (long long)c[p][q] * sup[p];
            sup[p] = 0;
            dem[q] = 0;
            rf[p] = 1;
            cf[q] = 1;
            b--;
            d--;
        }
    }

    /* Feasibility check */
    int feasible = 1;
    for (i = 0; i < m; i++) {
        long long r_sum = 0;
        for (j = 0; j < n; j++) {
            if (alloc[i][j] < 0) feasible = 0;
            r_sum += alloc[i][j];
        }
        if (r_sum != orig_sup[i]) feasible = 0;
    }
    for (j = 0; j < n; j++) {
        long long c_sum = 0;
        for (i = 0; i < m; i++) {
            c_sum += alloc[i][j];
        }
        if (c_sum != orig_dem[j]) feasible = 0;
    }

    clock_t end_time = clock();
    double elapsed_ms = ((double)(end_time - start_time) / CLOCKS_PER_SEC) * 1000.0;

    if (benchmark_mode) {
        printf("METHOD:LCM,STATUS:SUCCESS,COST:%lld,FEASIBLE:%d,TIME_MS:%.4f,ITER:%d\n",
               sum, feasible, elapsed_ms, iter_count);
    } else {
        printf("\n\n Biaya Minimumnya : %lld\n\n", sum);
    }

    return 0;
}
