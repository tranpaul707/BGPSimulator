#pragma once
#include <vector>
#include <unordered_map>
#include <string>

struct ASGraph {
    std::vector<std::vector<int>> providers;
    std::vector<std::vector<int>> customers;
    std::vector<std::vector<int>> peers;

    std::unordered_map<int, int> asnToIndex;
    std::vector<int> indexToAsn;

    int size() const { return static_cast<int>(indexToAsn.size()); }

    int getOrAddIndex(int asn) {
        auto [it, inserted] = asnToIndex.emplace(asn, static_cast<int>(indexToAsn.size()));
        if (inserted) {
            indexToAsn.push_back(asn);
            providers.emplace_back();
            customers.emplace_back();
            peers.emplace_back();
        }
        return it->second;
    }
};
