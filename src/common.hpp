#pragma once

#include <string>
#include <vector>

struct Item {
    int id;
    long long value;
    long long weight;
};

struct Instance {
    std::string name;
    long long capacity;
    std::vector<Item> items;
};

struct Chosen {
    int id;
    double fraction;
};

struct Result {
    double value;
    std::vector<Chosen> chosen;
};

Instance readInstance(const std::string& path);
Instance readInstance(const std::string& path, const std::string& instanceId);

Result dfsRecursive(const Instance& instance);
Result dfsIterative(const Instance& instance);
Result bfs(const Instance& instance);
Result dpTopDown(const Instance& instance);
Result dpBottomUp(const Instance& instance);
Result greedyValue(const Instance& instance);
Result greedyWeight(const Instance& instance);
Result greedyRatio(const Instance& instance);
