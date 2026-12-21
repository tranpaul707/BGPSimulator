#include "propagator.hpp"
#include <algorithm>
#include <atomic>
#include <future>
#include <memory>
#include <string>
#include <thread>
#include <unordered_map>
#include <utility>

void assign_rov_policies(ASGraph& g, const std::vector<int>& rov_asns) { /* Assigns ROV policies to each ASN in the list */
    for (int asn : rov_asns) {
        if (g.asn_to_index.count(asn)) {
            int idx = g.asn_to_index.at(asn);
            g.ASN_to_rov_policy(idx);
        }
    }
}

/* One batch's private routing state: a policy per AS index, or nullptr if the AS has none */
using RoutingState = std::vector<std::unique_ptr<BGP>>;

/* One origin announcement and the AS index that holds it */
struct Seed {
    int idx;
    Announcement ann;
};

/* Sends all local RIB entries from sender to each neighbor, tagging each with the given relationship */
static void send_to_neighbors(const ASGraph& g, RoutingState& state, int sender_idx,
                              const std::vector<int>& neighbor_indices, Relationship rel) {
    const BGP* sender = state[sender_idx].get();
    if (!sender || sender->get_local_rib().empty()) return;
    int sender_asn = g.index_to_asn[sender_idx];

    for (int recv_idx : neighbor_indices) {
        BGP* recv = state[recv_idx].get();
        if (!recv) continue;
        for (const auto& [prefix, ann] : sender->get_local_rib())
            recv->enqueue(prefix, ann, rel, sender_asn); /* next_hop and from_rel set inside enqueue — one copy total */
    }
}

/* Runs the three phases for one batch. Only reads g, so batches can run at the same time. */
static void propagate_batch(const ASGraph& g, const std::vector<std::vector<int>>& ranks, RoutingState& state) {
    int max_rank = (int)ranks.size() - 1;

    auto process = [&](int idx) {
        if (BGP* bgp = state[idx].get())
            bgp->process_queue(g.index_to_asn[idx]);
    };

    /* 5.1 Upward propagation: customer -> provider, rank 0 up to max */
    for (int r = 0; r < max_rank; r++) {
        /* All ASes at rank r send their RIB upward to providers */
        for (int idx : ranks[r])
            send_to_neighbors(g, state, idx, g.get_provider(idx), Relationship::CUSTOMER);

        /* Providers at rank r+1 now process everything they received */
        for (int idx : ranks[r + 1]) process(idx);
    }

    /* 5.2 Peer propagation: one hop only — all send first, all process after */
    for (int idx = 0; idx < g.size(); idx++)
        send_to_neighbors(g, state, idx, g.get_peer(idx), Relationship::PEER);

    for (int idx = 0; idx < g.size(); idx++) process(idx);

    /* 5.3 Downward propagation: provider -> customer, highest rank down to rank 1 */
    for (int r = max_rank; r > 0; r--) {
        /* All ASes at rank r send their RIB downward to customers */
        for (int idx : ranks[r])
            send_to_neighbors(g, state, idx, g.get_customer(idx), Relationship::PROVIDER);

        /* Customers at rank r-1 now process everything they received */
        for (int idx : ranks[r - 1]) process(idx);
    }
}

/* Calls fn(0) .. fn(count - 1) on up to num_threads threads, including this one.
   Threads take the next index when free, so slower cores do less of the work. */
template <typename Fn>
static void parallel_for(int count, int num_threads, Fn fn) {
    std::atomic<int> next{0};
    auto work = [&] {
        for (int i; (i = next.fetch_add(1)) < count;) fn(i);
    };
    std::vector<std::future<void>> helpers; /* Each future waits for its thread when destroyed */
    for (int t = 1; t < std::min(num_threads, count); t++)
        helpers.push_back(std::async(std::launch::async, work));
    work();
    for (auto& h : helpers) h.get(); /* Rethrows any exception from the thread */
}

void propagate(ASGraph& g, int num_threads) {
    if (num_threads <= 0)
        num_threads = std::max(1, (int)std::thread::hardware_concurrency());
    const int n = g.size();

    /* Move the seeded routes out of the graph, grouped by prefix */
    std::vector<BGP*> bgps(n);
    std::unordered_map<std::string, int> prefix_ids;
    std::vector<std::vector<Seed>> seeds;
    for (int idx = 0; idx < n; idx++) {
        bgps[idx] = g.get_bgp(g.index_to_asn[idx]);
        if (!bgps[idx]) continue;
        for (auto& [prefix, ann] : bgps[idx]->take_rib()) {
            int id = prefix_ids.try_emplace(prefix, (int)seeds.size()).first->second;
            if (id == (int)seeds.size()) seeds.emplace_back();
            seeds[id].push_back({idx, std::move(ann)});
        }
    }
    if (seeds.empty()) return;

    /* More batches than threads, so a thread that finishes early has more to take */
    const int num_prefixes = (int)seeds.size();
    const int num_batches = num_threads == 1 ? 1 : (int)std::min<long long>(num_prefixes, 2LL * num_threads);
    const auto ranks = g.compute_rank();
    std::vector<RoutingState> states(num_batches);

    parallel_for(num_batches, num_threads, [&](int b) {
        RoutingState& state = states[b];
        state.resize(n);
        for (int idx = 0; idx < n; idx++)
            if (bgps[idx]) state[idx] = bgps[idx]->make_empty();
        for (int p = b; p < num_prefixes; p += num_batches)
            for (Seed& s : seeds[p])
                state[s.idx]->set_rib_entry(std::move(s.ann));
        propagate_batch(g, ranks, state);
    });

    /* Move each batch's routes back into the graph. Each AS is handled by exactly one thread. */
    constexpr int CHUNK = 1024;
    parallel_for((n + CHUNK - 1) / CHUNK, num_threads, [&](int c) {
        for (int idx = c * CHUNK; idx < std::min(n, (c + 1) * CHUNK); idx++) {
            if (!bgps[idx]) continue;
            for (RoutingState& state : states) {
                bgps[idx]->merge_rib(state[idx]->take_rib());
                state[idx].reset();
            }
        }
    });
}
