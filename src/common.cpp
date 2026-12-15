//
// Created by ilyes on 12/14/2026.
//

#include "../include/common.h"

#include <cstdio>

bool open_dataset(const char* root, const int n, FILE** instances_file, FILE** items_file) {
    char folder[256];
    char instances_path[512];
    char items_path[512];
    snprintf(folder, sizeof folder, "%s/knapsack_n%04d", root, n);
    snprintf(instances_path, sizeof instances_path, "%s/instances_n%04d.csv", folder, n);
    snprintf(items_path, sizeof items_path, "%s/items_n%04d.csv", folder, n);

    *instances_file = fopen(instances_path, "r");
    *items_file = fopen(items_path, "r");
    if (*instances_file == nullptr || *items_file == nullptr) {
        printf("Cannot open the dataset files. Tried:\n  %s\n  %s\n", instances_path, items_path);
        if (*instances_file != nullptr) fclose(*instances_file);
        if (*items_file != nullptr) fclose(*items_file);
        *instances_file = nullptr;
        *items_file = nullptr;
        return false;
    }

    char line[256];
    (void)fgets(line, sizeof line, *instances_file);   // skip header
    (void)fgets(line, sizeof line, *items_file);       // skip header
    return true;
}

bool read_instance(FILE* instances_file, FILE* items_file, const int n, Instance* inst) {
    if (fscanf(instances_file, " %9[^,],%*[^,],%*d,%*d,%d", inst->id, &inst->capacity) != 2) {
        return false;
    }
    inst->n = n;
    inst->weights = new int[n];
    inst->values = new int[n];

    for (int j = 0; j < n; j++) {
        char itemid[9];
        int index, w, p;
        if (fscanf(items_file, " %9[^,],%d,%d,%d", itemid, &index, &w, &p) != 4 ||
            index < 1 || index > n) {
            free_instance(inst);
            return false;
        }
        // The item row must belong to the same instance as the instance row
        bool same_id = true;
        for (int c = 0; itemid[c] != '\0' || inst->id[c] != '\0'; c++) {
            if (itemid[c] != inst->id[c]) {
                same_id = false;
                break;
            }
        }
        if (!same_id) {
            free_instance(inst);
            return false;
        }
        inst->weights[index - 1] = w;
        inst->values[index - 1] = p;
    }
    return true;
}

void free_instance(Instance* inst) {
    delete[] inst->weights;
    delete[] inst->values;
    inst->weights = nullptr;
    inst->values = nullptr;
}