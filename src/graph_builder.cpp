#include "graph_builder.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <cstring>
#include <cstdint>
ASGraph buildGraph(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file)
        throw std::runtime_error("Cannot open CAIDA file: " + filepath);

    ASGraph g;
    g.reserve(150000);
    int line_count = 0;
    std::string line;
    while (std::getline(file, line)) {
        if (line[0] == '#' || line[0] == '\0'){
            continue;
	}
	std::string ASNode1, ASNode2, Rel, Type;
	std::stringstream iss(line);

	std::getline(iss, ASNode1, '|');
	std::getline(iss, ASNode2, '|');
	std::getline(iss, Rel, '|');
	std::getline(iss, Type, '\0');

	int idx1 = g.add_asn(std::stoi(ASNode1));
	int idx2 = g.add_asn(std::stoi(ASNode2));

	g.add_edge(idx1, idx2, std::stoi(Rel));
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
