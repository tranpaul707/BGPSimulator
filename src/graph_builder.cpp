#include "graph_builder.hpp"
#include <fstream>
#include <sstream>
#include <stdexcept>
ASGraph buildGraph(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file)
        throw std::runtime_error("Cannot open CAIDA file: " + filepath);

    ASGraph g;
    g.reserve(150000);
    std::string line;
    bool firstLine = true;
    while (std::getline(file, line)) {
        if (firstLine) {
            // Strip UTF-8 BOM if present
            if (line.size() >= 3 &&
                (unsigned char)line[0] == 0xEF &&
                (unsigned char)line[1] == 0xBB &&
                (unsigned char)line[2] == 0xBF)
                line.erase(0, 3);
            firstLine = false;
        }

        if (line.empty() || line[0] == '#')
            continue;

        std::string ASNode1, ASNode2, Rel, Type;
        std::stringstream iss(line);

        std::getline(iss, ASNode1, '|');
        std::getline(iss, ASNode2, '|');
        std::getline(iss, Rel, '|');
        std::getline(iss, Type, '\0');

        try {
            int idx1 = g.add_asn(std::stoi(ASNode1));
            int idx2 = g.add_asn(std::stoi(ASNode2));
            g.add_edge(idx1, idx2, std::stoi(Rel));
        } catch (const std::exception&) {
            continue;
        }
    }

    return g;
}

// DFS-based cycle detection on the provider/customer directed graph.
// Edge direction: node -> providers (traversing upward through the hierarchy).
bool detectProviderCustomerCycle(const ASGraph& g) {
    int n = g.size();
    // 0 = unvisited, 1 = in-stack, 2 = done
    std::vector<uint8_t> state(n, 0);

    for (int start = 0; start < n; ++start) {
        if (state[start] != 0) continue;

        // Iterative DFS with explicit call stack: (node, edge_index)
        std::vector<std::pair<int,int>> callStack;
        callStack.reserve(256);
        callStack.emplace_back(start, 0);
        state[start] = 1;

        while (!callStack.empty()) {
            auto& [node, idx] = callStack.back();
            const auto& provs = g.get_provider(node);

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
