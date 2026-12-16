#include "common.hpp"

#include <cstdlib>
#include <limits>
#include <stdexcept>
#include <vector>

namespace {

struct Set {
    int* A;
    int size;
    long long value;
    long long weight;
    int next;
};

struct Stack {
    Set* S;
    int possibilities;
};

struct Queue {
    Set* Q;
    int head;
    int tail;
};

bool error = false;

void initSet(Set* s, int size) {
    s->A = new int[size];
    for (int i = 0; i < size; i++) {
        s->A[i] = 0;
    }
    s->size = size;
    s->value = 0;
    s->weight = 0;
    s->next = 0;
}

void initStack(Stack* st) {
    st->possibilities = 0;
    st->S = nullptr;
}

bool push(Stack* st, const Set s) {
    Set copy;
    copy.value = s.value;
    copy.weight = s.weight;
    copy.size = s.size;
    copy.next = s.next;
    copy.A = new int[copy.size];
    for (int i = 0; i < copy.size; i++) {
        copy.A[i] = s.A[i];
    }
    Set* grown = static_cast<Set*>(
        std::realloc(st->S, sizeof(Set) * (st->possibilities + 1)));
    if (grown == nullptr) {
        delete[] copy.A;
        return false;
    }
    st->S = grown;
    st->S[st->possibilities] = copy;
    st->possibilities++;
    return true;
}

bool pop(Stack* st, Set* out) {
    if (st->possibilities == 0) {
        return false;
    }
    st->possibilities--;
    *out = st->S[st->possibilities];
    return true;
}

void initQueue(Queue* q) {
    q->Q = nullptr;
    q->head = 0;
    q->tail = 0;
}

bool enqueue(Queue* q, const Set s) {
    Set copy;
    copy.value = s.value;
    copy.weight = s.weight;
    copy.size = s.size;
    copy.next = s.next;
    copy.A = new int[copy.size];
    for (int i = 0; i < copy.size; i++) {
        copy.A[i] = s.A[i];
    }
    Set* grown = static_cast<Set*>(
        std::realloc(q->Q, sizeof(Set) * (q->tail + 1)));
    if (grown == nullptr) {
        delete[] copy.A;
        return false;
    }
    q->Q = grown;
    q->Q[q->tail] = copy;
    q->tail++;
    return true;
}

bool dequeue(Queue* q, Set* out) {
    if (q->head == q->tail) {
        return false;
    }
    *out = q->Q[q->head];
    q->head++;
    return true;
}

Set getMax(const Stack st);

void recursiveDfsBuildPossibilities(
    const long long weights[], const long long values[], long long capacity,
    Set s, Stack* st) {
    const int i = s.next;
    if (i < s.size && s.weight < capacity) {
        if (s.weight + weights[i] <= capacity) {
            s.value += values[i];
            s.weight += weights[i];
            s.A[i] = 1;
            s.next = i + 1;
            recursiveDfsBuildPossibilities(weights, values, capacity, s, st);
            s.value -= values[i];
            s.weight -= weights[i];
            s.A[i] = 0;
        }
        s.next = i + 1;
        recursiveDfsBuildPossibilities(weights, values, capacity, s, st);
    } else if (!push(st, s)) {
        error = true;
    }
}

Set recursiveDfsKnapsack(
    const long long weights[], const long long values[], long long capacity, int size) {
    error = false;
    Set s;
    initSet(&s, size);
    Stack st;
    initStack(&st);
    recursiveDfsBuildPossibilities(weights, values, capacity, s, &st);

    if (!error) {
        const Set max = getMax(st);
        for (int j = 0; j < st.possibilities; j++) {
            if (st.S[j].A != max.A) {
                delete[] st.S[j].A;
            }
        }
        std::free(st.S);
        delete[] s.A;
        return max;
    }

    std::free(st.S);
    delete[] s.A;
    return {nullptr, 0, -1, 0, 0};
}

void iterativeDfsBuildPossibilities(
    const long long weights[], const long long values[], long long capacity,
    const Set s, Stack* st) {
    Stack work;
    initStack(&work);
    if (!push(&work, s)) {
        error = true;
        return;
    }

    Set cur;
    while (pop(&work, &cur)) {
        const int i = cur.next;
        if (i < cur.size && cur.weight < capacity) {
            cur.next = i + 1;
            if (!push(&work, cur)) {
                error = true;
            }
            if (cur.weight + weights[i] <= capacity) {
                cur.value += values[i];
                cur.weight += weights[i];
                cur.A[i] = 1;
                if (!push(&work, cur)) {
                    error = true;
                }
            }
        } else if (!push(st, cur)) {
            error = true;
        }
        delete[] cur.A;
    }
    std::free(work.S);
}

Set iterativeDfsKnapsack(
    const long long weights[], const long long values[], long long capacity, int size) {
    error = false;
    Set s;
    initSet(&s, size);
    Stack st;
    initStack(&st);
    iterativeDfsBuildPossibilities(weights, values, capacity, s, &st);

    if (!error) {
        const Set max = getMax(st);
        for (int j = 0; j < st.possibilities; j++) {
            if (st.S[j].A != max.A) {
                delete[] st.S[j].A;
            }
        }
        std::free(st.S);
        delete[] s.A;
        return max;
    }

    std::free(st.S);
    delete[] s.A;
    return {nullptr, 0, -1, 0, 0};
}

void iterativeBfsBuildPossibilities(
    const long long weights[], const long long values[], long long capacity,
    const Set s, Stack* st) {
    Queue q;
    initQueue(&q);
    if (!enqueue(&q, s)) {
        error = true;
        std::free(q.Q);
        return;
    }

    Set cur;
    while (dequeue(&q, &cur)) {
        const int i = cur.next;
        if (i < cur.size && cur.weight < capacity) {
            cur.next = i + 1;
            if (!enqueue(&q, cur)) {
                error = true;
            }
            if (cur.weight + weights[i] <= capacity) {
                cur.value += values[i];
                cur.weight += weights[i];
                cur.A[i] = 1;
                if (!enqueue(&q, cur)) {
                    error = true;
                }
            }
        } else if (!push(st, cur)) {
            error = true;
        }
        delete[] cur.A;
    }
    std::free(q.Q);
}

Set iterativeBfsKnapsack(
    const long long weights[], const long long values[], long long capacity, int size) {
    error = false;
    Set s;
    initSet(&s, size);
    Stack st;
    initStack(&st);
    iterativeBfsBuildPossibilities(weights, values, capacity, s, &st);

    if (!error) {
        const Set max = getMax(st);
        for (int j = 0; j < st.possibilities; j++) {
            if (st.S[j].A != max.A) {
                delete[] st.S[j].A;
            }
        }
        std::free(st.S);
        delete[] s.A;
        return max;
    }

    std::free(st.S);
    delete[] s.A;
    return {nullptr, 0, -1, 0, 0};
}

Set getMax(const Stack st) {
    int max = 0;
    const int size = st.possibilities;
    for (int i = 1; i < size; i++) {
        if (st.S[i].value > st.S[max].value) {
            max = i;
        }
    }
    return st.S[max];
}

Result makeResult(const Instance& instance, Set solution) {
    if (solution.A == nullptr) {
        throw std::runtime_error("Exhaustive search could not store its result");
    }
    Result result{static_cast<double>(solution.value), {}};
    for (int i = 0; i < solution.size; ++i) {
        if (solution.A[i] != 0) {
            result.chosen.push_back({instance.items[static_cast<std::size_t>(i)].id, 1.0});
        }
    }
    delete[] solution.A;
    return result;
}

void makeInputArrays(
    const Instance& instance, std::vector<long long>& weights,
    std::vector<long long>& values) {
    if (instance.items.size() > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
        throw std::runtime_error("Too many items for exhaustive search");
    }
    weights.reserve(instance.items.size());
    values.reserve(instance.items.size());
    for (const Item& item : instance.items) {
        weights.push_back(item.weight);
        values.push_back(item.value);
    }
}

} // namespace

Result dfsRecursive(const Instance& instance) {
    std::vector<long long> weights;
    std::vector<long long> values;
    makeInputArrays(instance, weights, values);
    if (instance.items.empty()) {
        return {0.0, {}};
    }
    return makeResult(
        instance,
        recursiveDfsKnapsack(
            weights.data(), values.data(), instance.capacity,
            static_cast<int>(instance.items.size())));
}

Result dfsIterative(const Instance& instance) {
    std::vector<long long> weights;
    std::vector<long long> values;
    makeInputArrays(instance, weights, values);
    if (instance.items.empty()) {
        return {0.0, {}};
    }
    return makeResult(
        instance,
        iterativeDfsKnapsack(
            weights.data(), values.data(), instance.capacity,
            static_cast<int>(instance.items.size())));
}

Result bfs(const Instance& instance) {
    std::vector<long long> weights;
    std::vector<long long> values;
    makeInputArrays(instance, weights, values);
    if (instance.items.empty()) {
        return {0.0, {}};
    }
    return makeResult(
        instance,
        iterativeBfsKnapsack(
            weights.data(), values.data(), instance.capacity,
            static_cast<int>(instance.items.size())));
}
