#pragma once
#include <vector>
#include <unordered_map>
#include <string>

struct ASGraph {
private:
    std::vector<std::vector<int>> providers_; /* the providers for given it customer */
    std::vector<std::vector<int>> customers_; /* the customers given ith provider */
    std::vector<std::vector<int>> peers_; /* Nodes that share edges but aren't providers or customers */
    unordered_map<int,int> asn_to_index_; /* Returns index from ASNode */
    vector<int> index_to_asn_; /* Return ASNode from index */

public:
    /* Constructor */
    ASGraph() = default;
    /* Destructor not needed, vector handles its own dynamic memory */

    /* Public Methods for Vector Usage */
    int add_asn(int asn);
    void add_edge(int u, int v, int rel);
    void reserve(size_t n);
};
