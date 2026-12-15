//
// Created by ilyes on 12/14/2026.
//

#include "exhaustive.h"

#include <cstdlib>
#include <cmath>

bool error=false;

void initSet(set* s, const int size) {
    s->A = new int[size];
    for (int i = 0; i < size; i++) {
        s->A[i] = 0;
    }
    s->size = size;
    s->value = 0;
    s->weight = 0;
    s->next = 0;
}

void initStack(stack* st) {
    st->possibilities = 0;
    st->S = nullptr;
}

bool push(stack* st, const set s) {
    set copy;
    copy.value = s.value;
    copy.weight = s.weight;
    copy.size = s.size;
    copy.next = s.next;
    copy.A = new int[copy.size];
    for (int i = 0; i < copy.size; i++) {
        copy.A[i] = s.A[i];
    }
    set* grown = (set*)realloc(st->S, sizeof(set) * (st->possibilities + 1));   // also works when S == nullptr
    if (grown == nullptr) {
        delete[] copy.A;
        return false;
    }
    st->S = grown;
    st->S[st->possibilities] = copy;
    st->possibilities++;
    return true;
}

bool pop(stack* st, set* out) {
    if (st->possibilities == 0) {
        return false;
    }
    st->possibilities--;
    *out = st->S[st->possibilities];   // the caller now owns out.A
    return true;
}

void initQueue(queue* q) {
    q->Q = nullptr;
    q->head = 0;
    q->tail = 0;
}

bool enqueue(queue* q, const set s) {
    set copy;
    copy.value = s.value;
    copy.weight = s.weight;
    copy.size = s.size;
    copy.next = s.next;
    copy.A = new int[copy.size];
    for (int i = 0; i < copy.size; i++) {
        copy.A[i] = s.A[i];
    }
    set* grown = (set*)realloc(q->Q, sizeof(set) * (q->tail + 1));   // also works when Q == nullptr
    if (grown == nullptr) {
        delete[] copy.A;
        return false;
    }
    q->Q = grown;
    q->Q[q->tail] = copy;
    q->tail++;
    return true;
}

bool dequeue(queue* q, set* out) {
    if (q->head == q->tail) {
        return false;
    }
    *out = q->Q[q->head];              // the caller now owns out.A
    q->head++;
    return true;
}

void recursive_dfs_build_possibilities(const int weights[], const int values[], const int k, set s, stack* st) {
    const int i = s.next;
    if (i < s.size && s.weight < k) {
        if (s.weight + weights[i] <= k) {
            s.value += values[i];
            s.weight += weights[i];
            s.A[i] = 1;
            s.next = i + 1;
            recursive_dfs_build_possibilities(weights, values, k, s, st);
            s.value -= values[i];
            s.weight -= weights[i];
            s.A[i] = 0;
        }
        s.next = i + 1;
        recursive_dfs_build_possibilities(weights, values, k, s, st);
    } else {
        if (!push(st, s)) {
            error = true; // no solution was stored (e.g. out of memory)
        }
    }
}

set recursive_dfs_Knapsack(const int weights[], const int values[], const int k, const int size) {
    error = false;
    set s;
    initSet(&s, size);
    stack st;
    initStack(&st);
    recursive_dfs_build_possibilities(weights, values, k, s, &st);

    if (!error) {
        const set max = getMax(st);
        for (int j = 0; j < st.possibilities; j++) {
            if (st.S[j].A != max.A) {
                delete[] st.S[j].A;
            }
        }
        free(st.S);
        delete[] s.A;
        return max;
    } else {
        free(st.S);
        delete[] s.A;
        set failed;                 // a set cannot be NULL, so signal failure with A == nullptr
        failed.A = nullptr;
        failed.size = 0;
        failed.value = -1;
        failed.weight = 0;
        failed.next = 0;
        return failed;
    }
}

void iterative_dfs_build_possibilities(const int weights[], const int values[], const int k, const set s, stack* st) {
    // Same order as the recursive version: "skip" is pushed first, so "take" is popped first.
    stack work;
    initStack(&work);
    if (!push(&work, s)) {
        error = true;
        return;
    }

    set cur;
    while (pop(&work, &cur)) {
        const int i = cur.next;
        if (i < cur.size && cur.weight < k) {
            cur.next = i + 1;
            if (!push(&work, cur)) {          // "skip" child
                error = true;
            }
            if (cur.weight + weights[i] <= k) {
                cur.value += values[i];
                cur.weight += weights[i];
                cur.A[i] = 1;
                if (!push(&work, cur)) {      // "take" child
                    error = true;
                }
            }
        } else {
            if (!push(st, cur)) {             // leaf: store a copy in the results
                error = true;
            }
        }
        delete[] cur.A;                       // push copied cur.A, so release the popped array
    }
    free(work.S);
}

set iterative_dfs_Knapsack(const int weights[], const int values[], const int k, const int size) {
    error = false;
    set s;
    initSet(&s, size);
    stack st;
    initStack(&st);
    iterative_dfs_build_possibilities(weights, values, k, s, &st);

    if (!error) {
        const set max = getMax(st);
        for (int j = 0; j < st.possibilities; j++) {
            if (st.S[j].A != max.A) {
                delete[] st.S[j].A;
            }
        }
        free(st.S);
        delete[] s.A;
        return max;
    } else {
        free(st.S);
        delete[] s.A;
        set failed;                 // a set cannot be NULL, so signal failure with A == nullptr
        failed.A = nullptr;
        failed.size = 0;
        failed.value = -1;
        failed.weight = 0;
        failed.next = 0;
        return failed;
    }
}

void iterative_bfs_build_possibilities(const int weights[], const int values[], const int k, const set s, stack* st) {
    // Level by level: every node of depth d is expanded before any node of depth d + 1.
    queue q;
    initQueue(&q);
    if (!enqueue(&q, s)) {
        error = true;
        free(q.Q);
        return;
    }

    set cur;
    while (dequeue(&q, &cur)) {
        const int i = cur.next;
        if (i < cur.size && cur.weight < k) {
            cur.next = i + 1;
            if (!enqueue(&q, cur)) {          // "skip" child
                error = true;
            }
            if (cur.weight + weights[i] <= k) {
                cur.value += values[i];
                cur.weight += weights[i];
                cur.A[i] = 1;
                if (!enqueue(&q, cur)) {      // "take" child
                    error = true;
                }
            }
        } else {
            if (!push(st, cur)) {             // leaf: store a copy in the results
                error = true;
            }
        }
        delete[] cur.A;                       // enqueue copied cur.A, so release the dequeued array
    }
    free(q.Q);
}

set iterative_bfs_Knapsack(const int weights[], const int values[], const int k, const int size) {
    error = false;
    set s;
    initSet(&s, size);
    stack st;
    initStack(&st);
    iterative_bfs_build_possibilities(weights, values, k, s, &st);

    if (!error) {
        const set max = getMax(st);
        for (int j = 0; j < st.possibilities; j++) {
            if (st.S[j].A != max.A) {
                delete[] st.S[j].A;
            }
        }
        free(st.S);
        delete[] s.A;
        return max;
    } else {
        free(st.S);
        delete[] s.A;
        set failed;                 // a set cannot be NULL, so signal failure with A == nullptr
        failed.A = nullptr;
        failed.size = 0;
        failed.value = -1;
        failed.weight = 0;
        failed.next = 0;
        return failed;
    }
}

set getMax(const stack st) {
    int max = 0;
    const int size = st.possibilities;
    for (int i = 1; i < size; i++) {
        if (st.S[i].value > st.S[max].value) {
            max = i;
        }
    }
    return st.S[max];
}
