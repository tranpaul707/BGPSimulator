#pragma once
#include "as_graph.hpp"
#include <vector>

void assign_rov_policies(ASGraph& g, const std::vector<int>& rov_asns); /* Marks the given ASNs as ROV-enabled */

/* Propagates every seeded prefix. Prefixes are independent, so batches of them run on separate threads.
   num_threads <= 0 uses every hardware thread; the result is the same for any thread count. */
void propagate(ASGraph& g, int num_threads = 0);
