#pragma once
#include "as_graph.hpp"
#include <string>
#include <vector>

ASGraph buildGraph(const std::string& filepath);
bool detectProviderCustomerCycle(const ASGraph& g);
