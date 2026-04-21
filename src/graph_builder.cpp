#include "../include/graph_builder.hpp"
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <cstring>

ASGraph buildGraph(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open())
        throw std::runtime_error("Cannot open CAIDA file: " + filepath);

    ASGraph g;
    g.asnToIndex.reserve(150000);
    g.indexToAsn.reserve(150000);

    char line[256];
    while (file.getline(line, sizeof(line))) {
        if (line[0] == '#' || line[0] == '\0')
            continue;

        // Parse: A|B|rel|bgp
        char* ptr = line;
        char* end;

        int asnA = static_cast<int>(strtol(ptr, &end, 10));
        if (end == ptr || *end != '|') continue;
        ptr = end + 1;

        int asnB = static_cast<int>(strtol(ptr, &end, 10));
        if (end == ptr || *end != '|') continue;
        ptr = end + 1;

        int rel = static_cast<int>(strtol(ptr, &end, 10));
        if (end == ptr) continue;

        int idxA = g.getOrAddIndex(asnA);
        int idxB = g.getOrAddIndex(asnB);

        if (rel == 0) {
            // peer <-> peer
            g.peers[idxA].push_back(idxB);
            g.peers[idxB].push_back(idxA);
        } else if (rel == -1) {
            // A is customer, B is provider
            g.providers[idxA].push_back(idxB);
            g.customers[idxB].push_back(idxA);
        } else if (rel == 1) {
            // A is provider, B is customer
            g.customers[idxA].push_back(idxB);
            g.providers[idxB].push_back(idxA);
        }
    }

    return g;
}

// DFS-based cycle detection on the provider/customer directed graph.
// Edge direction: customer -> provider (following the "customers" lists as out-edges).
bool detectProviderCustomerCycle(const ASGraph& g) {
    int n = g.size();
    // 0 = unvisited, 1 = in-stack, 2 = done
    std::vector<uint8_t> state(n, 0);
    std::vector<int> stack;
    stack.reserve(512);

    for (int start = 0; start < n; ++start) {
        if (state[start] != 0) continue;

        // Iterative DFS with explicit call stack: (node, edge_index)
        stack.push_back(start);
        std::vector<std::pair<int,int>> callStack;
        callStack.reserve(256);
        callStack.emplace_back(start, 0);
        state[start] = 1;

        while (!callStack.empty()) {
            auto& [node, idx] = callStack.back();
            const auto& provs = g.providers[node];

            if (idx < static_cast<int>(provs.size())) {
                int next = provs[idx++];
                if (state[next] == 1) return true;  // back edge = cycle
                if (state[next] == 0) {
                    state[next] = 1;
                    callStack.emplace_back(next, 0);
                }
            } else {
                state[node] = 2;
                callStack.pop_back();
            }
        }
    }

    return false;
}
