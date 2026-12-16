//
// Created by ilyes on 12/14/2026.
//

#ifndef KNAPSACK_PROJECT_EXHAUSTIVE_H
#define KNAPSACK_PROJECT_EXHAUSTIVE_H

typedef struct set{
    int* A;
    int size;
    int value;
    int weight;
    int next;           // index of the next item to decide
}set;

typedef struct stack {
    set* S;
    int possibilities;
}stack;

typedef struct queue {
    set* Q;
    int head;           // position of the next entry to dequeue
    int tail;           // number of entries ever enqueued (next free position)
}queue;

void initSet(set* s, int size);

void initStack(stack* st);

bool push(stack* st, set s);

bool pop(stack* st, set* out);

void initQueue(queue* q);

bool enqueue(queue* q, set s);

bool dequeue(queue* q, set* out);

void recursive_dfs_build_possibilities(const int weights[], const int values[], int k, set s, stack* st);

set recursive_dfs_Knapsack(const int weights[], const int values[], int k, int size);

void iterative_dfs_build_possibilities(const int weights[], const int values[], int k, set s, stack* st);

set iterative_dfs_Knapsack(const int weights[], const int values[], int k, int size);

void iterative_bfs_build_possibilities(const int weights[], const int values[], int k, set s, stack* st);

set iterative_bfs_Knapsack(const int weights[], const int values[], int k, int size);

set getMax(stack st);

#endif //KNAPSACK_PROJECT_EXHAUSTIVE_H