#include "graph_builder.hpp"
#include <iostream>
#include <cassert>
#include <fstream>
#include <sstream>
#include <chrono>
#include <string>

using Clock = std::chrono::high_resolution_clock;
using Ms    = std::chrono::duration<double, std::milli>;

static void runTimed(const char* name, void (*fn)()) {
    auto t0 = Clock::now();
    fn();
    double ms = Ms(Clock::now() - t0).count();
    std::cout << "  time: " << ms << " ms\n";
}

// Writes a minimal synthetic CAIDA-format file and returns its path.
static std::string writeSyntheticCAIDA(const std::string& path) {
    std::ofstream f(path);
    // Comments must be skipped
    f << "# Generated synthetic CAIDA test file\n";
    // ASN 1 (provider) -> ASN 2 (customer): rel = 1
    f << "1|2|1|bgp\n";
    // ASN 3 (customer) -> ASN 1 (provider): rel = -1
    f << "3|1|-1|bgp\n";
    // ASN 2 <-> ASN 4 peers: rel = 0
    f << "2|4|0|bgp\n";
    // ASN 5 isolated provider chain: 5 -> 6 -> 7 (no cycle)
    f << "5|6|1|bgp\n";
    f << "6|7|1|bgp\n";
    return path;
}

static std::string writeCyclicCAIDA(const std::string& path) {
    std::ofstream f(path);
    f << "# Cyclic test: 10 -> 11 -> 12 -> 10 (provider chain)\n";
    f << "10|11|1|bgp\n";  // 10 is provider of 11
    f << "11|12|1|bgp\n";  // 11 is provider of 12
    f << "12|10|1|bgp\n";  // 12 is provider of 10  <-- closes cycle
    return path;
}

static void test_node_count() {
    ASGraph g;
    g.add_asn(100);
    g.add_asn(200);
    g.add_asn(100); // duplicate
    assert(g.size() == 2);
    assert(g.index_to_asn[0] == 100);
    assert(g.index_to_asn[1] == 200);
    assert(g.asn_to_index.at(200) == 1);
    std::cout << "PASS test_node_count\n";
}

static void test_parse_relationships() {
    ASGraph g = buildGraph(writeSyntheticCAIDA("/tmp/bgp_test_basic.txt"));

    // Nodes: 1,2,3,4,5,6,7  -> 7 unique ASNs
    assert(g.size() == 7);

    int idx1 = g.asn_to_index.at(1);
    int idx2 = g.asn_to_index.at(2);
    int idx3 = g.asn_to_index.at(3);
    int idx4 = g.asn_to_index.at(4);

    // ASN 1 is provider of ASN 2 (rel=1) and ASN 3 (rel=-1 from 3's side)
    auto contains = [](const std::vector<int>& v, int x) {
        for (int e : v) if (e == x) return true;
        return false;
    };


    const auto& c2 = g.get_provider(idx2);
    const auto& c3 = g.get_provider(idx3);

    // ASN 2 and ASN 3 should have ASN 1 as a provider
    assert(contains(c2, idx1));
    assert(contains(c3, idx1));

    const auto& p1 = g.get_customer(idx1);

    // ASN 1 should have ASN 2 and ASN 3 as customers
    assert(contains(p1, idx2));
    assert(contains(p1, idx3));

    const auto& pe2 = g.get_peer(idx2);
    const auto& pe4 = g.get_peer(idx4);

    // ASN 2 and ASN 4 are peers
    assert(contains(pe2, idx4));
    assert(contains(pe4, idx2));

    std::cout << "PASS test_parse_relationships\n";
}

static void test_no_cycle_acyclic() {
    ASGraph g = buildGraph("/tmp/bgp_test_basic.txt");
    assert(!detectProviderCustomerCycle(g));
    std::cout << "PASS test_no_cycle_acyclic\n";
}

static void test_cycle_detected() {
    ASGraph g = buildGraph(writeCyclicCAIDA("/tmp/bgp_test_cyclic.txt"));
    assert(detectProviderCustomerCycle(g));
    std::cout << "PASS test_cycle_detected\n";
}

static void test_comment_and_blank_skipped() {
    std::ofstream f("/tmp/bgp_test_comments.txt");
    f << "# full comment line\n";
    f << "\n";
    f << "20|21|0|bgp\n";
    f.close();

    ASGraph g = buildGraph("/tmp/bgp_test_comments.txt");
    assert(g.size() == 2);
    std::cout << "PASS test_comment_and_blank_skipped\n";
}

static void test_reverse_mapping() {
    ASGraph g = buildGraph("/tmp/bgp_test_basic.txt");
    for (int i = 0; i < g.size(); ++i) {
        int asn = g.index_to_asn[i];
        assert(g.asn_to_index.at(asn) == i);
    }
    std::cout << "PASS test_reverse_mapping\n";
}

int main() {
    std::cout << "=== BGP Graph Builder Tests ===\n";
    auto totalStart = Clock::now();

/*    runTimed("test_node_count",            test_node_count);
    runTimed("test_parse_relationships",   test_parse_relationships);
    runTimed("test_no_cycle_acyclic",      test_no_cycle_acyclic);
    runTimed("test_cycle_detected",        test_cycle_detected);
    runTimed("test_comment_and_blank_skipped", test_comment_and_blank_skipped);
    runTimed("test_reverse_mapping",       test_reverse_mapping);

    double totalMs = Ms(Clock::now() - totalStart).count();
    std::cout << "=== All tests passed === total: " << totalMs << " ms\n";
*/

    double totalMs = Ms(Clock::now() - totalStart).count();
    std::string filepath = "src/CAIDA.txt";
    auto g = buildGraph(filepath); 
    std::cout << "Graph built : Time taken -> " << totalMs << " ms\n";
    std::cout << "AS nodes: " << g.size() << "\n";

    return 0;
}
