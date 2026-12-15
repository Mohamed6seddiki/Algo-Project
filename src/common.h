//
// Created by ilyes on 12/14/2026.
//

#ifndef KNAPSACK_PROJECT_COMMON_H
#define KNAPSACK_PROJECT_COMMON_H

#include <cstdio>

struct Instance {
    char id[9];        // e.g. KB000001
    int n;              // number of items
    int capacity;       // knapsack capacity W
    int* weights;       // weights[0..n-1]
    int* values;        // values[0..n-1]
};

/* Opens instances_nXXXX.csv and items_nXXXX.csv from root/knapsack_nXXXX/
 and skips their header lines. Returns false if either file cannot be opened.*/
bool open_dataset(const char* root, int n, FILE** instances_file, FILE** items_file);

/* Reads the next instance (capacity and its n items) into inst. Allocates
 inst->weights and inst->values; the caller releases them with free_instance.
 Returns false at end of file or on a malformed or mismatched row. */
bool read_instance(FILE* instances_file, FILE* items_file, int n, Instance* inst);

// Releases the arrays allocated by read_instance.
void free_instance(Instance* inst);

#endif //KNAPSACK_PROJECT_COMMON_H
