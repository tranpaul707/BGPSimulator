#include "propagator.hpp"

/* Sends all local RIB entries from sender to each neighbor, tagging each with the given relationship */
static void send_to_neighbors(ASGraph& g, int sender_idx, const std::vector<int>& neighbor_indices, Relationship rel) {
    int sender_asn = g.index_to_asn[sender_idx];
    BGP* sender = g.get_bgp(sender_asn);
    if (!sender) return;

    for (int recv_idx : neighbor_indices) {
        int recv_asn = g.index_to_asn[recv_idx];
        BGP* recv = g.get_bgp(recv_asn);
        if (!recv) continue;
        for (const auto& [prefix, ann] : sender->get_local_rib()) {
            Announcement to_send = ann;
            to_send.next_hop = sender_asn; /* Receiver's next hop is always the direct sender */
            recv->enqueue(prefix, to_send, rel);
        }
    }
}

void propagate(ASGraph& g) {
    auto ranks = g.compute_rank();
    int max_rank = (int)ranks.size() - 1;

    /* 5.1 Upward propagation: customer -> provider, rank 0 up to max */
    for (int r = 0; r < max_rank; r++) {
        /* All ASes at rank r send their RIB upward to providers */
        for (int idx : ranks[r])
            send_to_neighbors(g, idx, g.get_provider(idx), Relationship::CUSTOMER);

        /* Providers at rank r+1 now process everything they received */
        for (int idx : ranks[r + 1]) {
            int asn = g.index_to_asn[idx];
            if (BGP* bgp = g.get_bgp(asn))
                bgp->process_queue(asn);
        }
    }

    /* 5.2 Peer propagation: one hop only — all send first, all process after */
    for (int idx = 0; idx < g.size(); idx++)
        send_to_neighbors(g, idx, g.get_peer(idx), Relationship::PEER);

    for (int idx = 0; idx < g.size(); idx++) {
        int asn = g.index_to_asn[idx];
        if (BGP* bgp = g.get_bgp(asn))
            bgp->process_queue(asn);
    }

    /* 5.3 Downward propagation: provider -> customer, highest rank down to rank 1 */
    for (int r = max_rank; r > 0; r--) {
        /* All ASes at rank r send their RIB downward to customers */
        for (int idx : ranks[r])
            send_to_neighbors(g, idx, g.get_customer(idx), Relationship::PROVIDER);

        /* Customers at rank r-1 now process everything they received */
        for (int idx : ranks[r - 1]) {
            int asn = g.index_to_asn[idx];
            if (BGP* bgp = g.get_bgp(asn))
                bgp->process_queue(asn);
        }
    }
}
