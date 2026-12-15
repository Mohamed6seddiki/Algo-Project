#include <cstdio>
#include "common.h"
#include "exhaustive.h"

// Every dataset size provided by the course
const int DATASET_SIZES[] = {10, 20, 30, 50, 75, 100, 150, 250, 400, 650, 1000, 1600, 2500, 4000, 10000};
const int DATASET_COUNT = 15;

int main() {
    const char* root = "../data/datasets";

    int total_solved = 0;
    for (int d = 0; d < DATASET_COUNT; d++) {
        const int n = DATASET_SIZES[d];

        printf("== n=%d\n", n);
        FILE* fi = nullptr;
        FILE* fx = nullptr;
        if (!open_dataset(root, n, &fi, &fx)) {
            printf("== n=%d: skipped (dataset not found)\n", n);
            continue;
        }

        Instance inst{};
        int solved = 0;
        int failed = 0;
        while (read_instance(fi, fx, n, &inst)) {
            const set best = iterative_bfs_Knapsack(inst.weights, inst.values, inst.capacity, inst.n);
            if (best.A == nullptr) {
                printf("%s: search failed (out of memory)\n", inst.id);
                failed++;
            } else {
                printf("%s cap=%d best=%d weight=%d items:", inst.id, inst.capacity, best.value, best.weight);
                for (int j = 0; j < inst.n; j++) {
                    if (best.A[j] == 1) {
                        printf(" %d", j + 1);
                    }
                }
                printf("\n");
                delete[] best.A;
                solved++;
            }
            free_instance(&inst);
        }

        printf("== n=%d: %d instances solved, %d failed\n", n, solved, failed);
        total_solved += solved;
        fclose(fi);
        fclose(fx);
    }

    printf("Total instances solved: %d\n", total_solved);
    return 0;
}
