#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <float.h>
#include <time.h>

#define BENCHMARK_LIB
#include "SERDA.c"

typedef struct {
    int r;
    int c;
} CellCoord;

typedef struct {
    int r;
    int c;
    double cost;
} ZeroCand;

static int cmp_zero_cand(const void *a, const void *b) {
    const ZeroCand *ca = (const ZeroCand *)a;
    const ZeroCand *cb = (const ZeroCand *)b;
    if (fabs(ca->cost - cb->cost) > EPSILON) {
        return (ca->cost < cb->cost) ? -1 : 1;
    }
    if (ca->r != cb->r) return (ca->r < cb->r) ? -1 : 1;
    return (ca->c < cb->c) ? -1 : (ca->c > cb->c ? 1 : 0);
}

static int dsu_find(int *parent, int x) {
    while (parent[x] != x) {
        parent[x] = parent[parent[x]];
        x = parent[x];
    }
    return x;
}

static void dsu_union(int *parent, int a, int b) {
    int ra = dsu_find(parent, a);
    int rb = dsu_find(parent, b);
    if (ra != rb) parent[rb] = ra;
}

/* Complete degenerate basis into a spanning tree of size (m + n - 1) */
static int init_spanning_basis(TPProblem *prob, TPSolution *sol, int **is_basic) {
    int m = prob->m;
    int n = prob->n;
    int num_nodes = m + n;
    int *parent = (int*)malloc((size_t)num_nodes * sizeof(int));
    for (int k = 0; k < num_nodes; k++) parent[k] = k;

    int basic_count = 0;
    for (int i = 0; i < m; i++) {
        for (int j = 0; j < n; j++) {
            is_basic[i][j] = 0;
            if (sol->alloc[i][j] > EPSILON) {
                is_basic[i][j] = 1;
                dsu_union(parent, i, m + j);
                basic_count++;
            }
        }
    }

    int target = m + n - 1;
    if (basic_count < target) {
        ZeroCand *cands = (ZeroCand*)malloc((size_t)m * (size_t)n * sizeof(ZeroCand));
        int n_cands = 0;
        for (int i = 0; i < m; i++) {
            for (int j = 0; j < n; j++) {
                if (!is_basic[i][j]) {
                    cands[n_cands].r = i;
                    cands[n_cands].c = j;
                    cands[n_cands].cost = prob->cost[i][j];
                    n_cands++;
                }
            }
        }
        qsort(cands, (size_t)n_cands, sizeof(ZeroCand), cmp_zero_cand);
        for (int k = 0; k < n_cands && basic_count < target; k++) {
            int r = cands[k].r;
            int c = cands[k].c;
            if (dsu_find(parent, r) != dsu_find(parent, m + c)) {
                is_basic[r][c] = 1;
                dsu_union(parent, r, m + c);
                basic_count++;
            }
        }
        free(cands);
    }

    free(parent);
    return basic_count;
}

/* Find unique alternating closed loop starting at non-basic (sr, sc)
 * Traverses bipartite basis tree from row node sr to col node (m + sc).
 * Loop nodes: L[0]=(sr,sc) [+], L[1]=(sr,c1) [-], L[2]=(r1,c1) [+], ..., L[len-1]=(rk,sc) [-]
 */
static int find_closed_loop(int m, int n, int **is_basic, int sr, int sc,
                            CellCoord *loop_out, int *visited, int *parent_node, int *queue) {
    int num_nodes = m + n;
    for (int k = 0; k < num_nodes; k++) {
        visited[k] = 0;
        parent_node[k] = -1;
    }

    int start_node = sr;
    int goal_node = m + sc;
    int head = 0, tail = 0;
    queue[tail++] = start_node;
    visited[start_node] = 1;

    int found = 0;
    while (head < tail) {
        int u = queue[head++];
        if (u == goal_node) {
            found = 1;
            break;
        }
        if (u < m) {
            /* Row node u -> adjacent basic column nodes */
            for (int j = 0; j < n; j++) {
                if (is_basic[u][j]) {
                    int v = m + j;
                    if (!visited[v]) {
                        visited[v] = 1;
                        parent_node[v] = u;
                        queue[tail++] = v;
                    }
                }
            }
        } else {
            /* Column node (u - m) -> adjacent basic row nodes */
            int c = u - m;
            for (int i = 0; i < m; i++) {
                if (is_basic[i][c]) {
                    int v = i;
                    if (!visited[v]) {
                        visited[v] = 1;
                        parent_node[v] = u;
                        queue[tail++] = v;
                    }
                }
            }
        }
    }

    if (!found) return 0;

    /* Reconstruct path of nodes from start_node (row) to goal_node (col) */
    int *path = (int*)malloc((size_t)(num_nodes + 1) * sizeof(int));
    int plen = 0;
    int cur = goal_node;
    while (cur != -1) {
        path[plen++] = cur;
        cur = parent_node[cur];
    }
    /* Reverse path in place */
    for (int k = 0; k < plen / 2; k++) {
        int tmp = path[k];
        path[k] = path[plen - 1 - k];
        path[plen - 1 - k] = tmp;
    }

    /* Convert node path (r0, c1, r1, c2, ..., rk, ck=sc) + entering edge (rk->r0 via sc/r0) into alternating loop:
     * L[0] = (sr, sc)          [+]
     * L[1] = (path[0], path[1]-m) [-]
     * L[2] = (path[2], path[1]-m) [+]
     * ...
     * L[len-1] = (path[plen-2], path[plen-1]-m) [-]
     */
    int len = 0;
    loop_out[len].r = sr;
    loop_out[len].c = sc;
    len++;

    for (int k = 0; k < plen - 1; k++) {
        int u = path[k];
        int v = path[k + 1];
        if (u < m) {
            loop_out[len].r = u;
            loop_out[len].c = v - m;
        } else {
            loop_out[len].r = v;
            loop_out[len].c = u - m;
        }
        len++;
    }

    free(path);
    return len;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("Penggunaan: %s <file_testcase.txt> [--benchmark]\n", argv[0]);
        return 1;
    }

    const char *filepath = argv[1];
    int benchmark_mode = (argc >= 3 && strcmp(argv[2], "--benchmark") == 0);

    clock_t total_start = clock();

    TPProblem *prob = read_problem_from_file(filepath);
    if (!prob) {
        if (benchmark_mode) {
            printf("METHOD:SERDA_SS,STATUS:ERROR,IBFS_COST:0.00,OPT_COST:0.00,FEASIBLE:0,SS_ITER:0,SS_IMPROVE_ITER:0,TIME_MS:0.0000\n");
        } else {
            fprintf(stderr, "Error: Tidak dapat membaca file %s\n", filepath);
        }
        return 1;
    }

    TPSolution *sol = solve_SERDA(prob, 0);
    double ibfs_cost = sol->total_cost;

    int m = prob->m;
    int n = prob->n;
    int **is_basic = (int**)malloc((size_t)m * sizeof(int*));
    for (int i = 0; i < m; i++) {
        is_basic[i] = (int*)calloc((size_t)n, sizeof(int));
    }

    init_spanning_basis(prob, sol, is_basic);

    CellCoord *loop_buf = (CellCoord*)malloc((size_t)(m + n + 4) * sizeof(CellCoord));
    CellCoord *best_loop = (CellCoord*)malloc((size_t)(m + n + 4) * sizeof(CellCoord));
    int *visited = (int*)malloc((size_t)(m + n) * sizeof(int));
    int *parent_node = (int*)malloc((size_t)(m + n) * sizeof(int));
    int *queue = (int*)malloc((size_t)(m + n) * sizeof(int));

    int ss_iter = 0;
    int ss_improve_iter = 0;
    int consec_degenerate = 0;
    int max_ss_iter = m * n * 10 + 1000;

    if (!benchmark_mode) {
        printf("============================================================\n");
        printf("       METODE STEPPING STONE PADA HASIL IBFS SERDA          \n");
        printf("============================================================\n");
        printf("Dimensi (Balanced): %d sumber x %d tujuan\n", m, n);
        printf("Biaya IBFS SERDA  : %.2f\n\n", ibfs_cost);
    }

    while (ss_iter < max_ss_iter) {
        int use_bland = (consec_degenerate >= 20);
        int enter_r = -1, enter_c = -1;
        double best_delta = 0.0;
        int best_len = 0;

        for (int i = 0; i < m; i++) {
            int stop_search = 0;
            for (int j = 0; j < n; j++) {
                if (is_basic[i][j]) continue;
                int len = find_closed_loop(m, n, is_basic, i, j, loop_buf, visited, parent_node, queue);
                if (len < 4) continue;

                double delta = 0.0;
                for (int p = 0; p < len; p++) {
                    double c = prob->cost[loop_buf[p].r][loop_buf[p].c];
                    delta += (p % 2 == 0) ? c : -c;
                }

                if (delta < -1e-7) {
                    if (use_bland) {
                        enter_r = i;
                        enter_c = j;
                        best_delta = delta;
                        best_len = len;
                        memcpy(best_loop, loop_buf, (size_t)len * sizeof(CellCoord));
                        stop_search = 1;
                        break;
                    } else if (enter_r == -1 || delta < best_delta - 1e-9) {
                        enter_r = i;
                        enter_c = j;
                        best_delta = delta;
                        best_len = len;
                        memcpy(best_loop, loop_buf, (size_t)len * sizeof(CellCoord));
                    }
                }
            }
            if (stop_search) break;
        }

        if (enter_r == -1) {
            /* Optimal: semua non-basic cell memiliki net cost change >= 0 */
            break;
        }

        /* Find theta = min alloc over odd cells ('-' positions) */
        double theta = DBL_MAX;
        int leave_idx = -1;
        for (int p = 1; p < best_len; p += 2) {
            double a = sol->alloc[best_loop[p].r][best_loop[p].c];
            if (a < theta - 1e-9) {
                theta = a;
                leave_idx = p;
            }
        }
        if (leave_idx == -1) break;

        ss_iter++;
        if (theta > EPSILON) {
            ss_improve_iter++;
            consec_degenerate = 0;
        } else {
            consec_degenerate++;
        }

        for (int p = 0; p < best_len; p++) {
            int lr = best_loop[p].r;
            int lc = best_loop[p].c;
            if (p % 2 == 0) {
                sol->alloc[lr][lc] += theta;
            } else {
                sol->alloc[lr][lc] -= theta;
                if (sol->alloc[lr][lc] < EPSILON) sol->alloc[lr][lc] = 0.0;
            }
        }

        int leave_r = best_loop[leave_idx].r;
        int leave_c = best_loop[leave_idx].c;
        is_basic[enter_r][enter_c] = 1;
        is_basic[leave_r][leave_c] = 0;

        /* Recompute current total cost */
        double cur_cost = 0.0;
        for (int i = 0; i < m; i++) {
            for (int j = 0; j < n; j++) {
                cur_cost += sol->alloc[i][j] * prob->cost[i][j];
            }
        }
        sol->total_cost = cur_cost;

        if (!benchmark_mode) {
            printf("Iterasi Stepping Stone %d:\n", ss_iter);
            printf("  Entering cell : [%d, %d] (Delta = %.2f, Panjang Loop = %d)\n",
                   enter_r + 1, enter_c + 1, best_delta, best_len);
            printf("  Leaving cell  : [%d, %d] (Theta = %.2f)\n",
                   leave_r + 1, leave_c + 1, theta);
            printf("  Total Cost    : %.2f\n\n", cur_cost);
        }
    }

    /* Final total cost and feasibility check */
    double opt_cost = 0.0;
    for (int i = 0; i < m; i++) {
        for (int j = 0; j < n; j++) {
            opt_cost += sol->alloc[i][j] * prob->cost[i][j];
        }
    }
    sol->total_cost = opt_cost;

    int feasible = 1;
    for (int i = 0; i < m; i++) {
        double r_sum = 0.0;
        for (int j = 0; j < n; j++) {
            if (sol->alloc[i][j] < -1e-6) feasible = 0;
            r_sum += sol->alloc[i][j];
        }
        if (fabs(r_sum - prob->supply[i]) > 1e-4) feasible = 0;
    }
    for (int j = 0; j < n; j++) {
        double c_sum = 0.0;
        for (int i = 0; i < m; i++) c_sum += sol->alloc[i][j];
        if (fabs(c_sum - prob->demand[j]) > 1e-4) feasible = 0;
    }
    sol->feasible = feasible;

    clock_t total_end = clock();
    double elapsed_ms = ((double)(total_end - total_start) / CLOCKS_PER_SEC) * 1000.0;

    if (benchmark_mode) {
        printf("METHOD:SERDA_SS,STATUS:SUCCESS,IBFS_COST:%.2f,OPT_COST:%.2f,FEASIBLE:%d,SS_ITER:%d,SS_IMPROVE_ITER:%d,TIME_MS:%.4f\n",
               ibfs_cost, opt_cost, feasible, ss_iter, ss_improve_iter, elapsed_ms);
    } else {
        printf("======================= HASIL AKHIR =======================\n");
        printf("Status Feasibility        : %s\n", feasible ? "FEASIBLE" : "INFEASIBLE");
        printf("Biaya IBFS SERDA          : %.2f\n", ibfs_cost);
        printf("Biaya Optimal (Stepping)  : %.2f\n", opt_cost);
        printf("Iterasi Stepping Stone    : %d (Improving: %d)\n", ss_iter, ss_improve_iter);
        printf("Waktu Total               : %.4f ms\n", elapsed_ms);
        printf("===========================================================\n");
    }

    for (int i = 0; i < m; i++) free(is_basic[i]);
    free(is_basic);
    free(loop_buf);
    free(best_loop);
    free(visited);
    free(parent_node);
    free(queue);
    free_solution(sol);
    free_problem(prob);

    return feasible ? 0 : 2;
}
