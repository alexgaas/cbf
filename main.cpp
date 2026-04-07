#include <iostream>
#include <vector>
#include <map>
#include <random>
#include "lib/cbf.h"

struct TrafficEvent {
    uint64_t UserID;
    uint32_t ClientIP;
    uint64_t UserAgentHash;
    uint64_t URLHash;
};

int main() {
    // Initialize CBF for each key type
    const int KEY_TYPES = 4;
    std::vector<CountingBloomFilter> cbf_filters(KEY_TYPES);
    std::vector<std::string> key_names = {"UserID", "ClientIP", "UserAgentHash", "URLHash"};

    std::cout << "1. Initialized " << KEY_TYPES << " counting bloom filters:\n";
    for (int i = 0; i < KEY_TYPES; ++i) {
        std::cout << "   [" << i << "] " << key_names[i] << std::endl;
    }
    std::cout << std::endl;

    // Generate simulated traffic events
    std::cout << "2. Generating simulated traffic events\n";
    std::mt19937 gen(42);
    std::uniform_int_distribution<uint64_t> large_dist(0, 1000000);
    std::uniform_int_distribution<uint32_t> ip_dist(0, 65535);

    std::vector<TrafficEvent> events;
    for (int i = 0; i < 1000; ++i) {
        TrafficEvent e{};
        e.UserID = large_dist(gen) % 50;      // ~50 unique users
        e.ClientIP = ip_dist(gen);             // Various IPs
        e.UserAgentHash = large_dist(gen) % 20; // ~20 user agents
        e.URLHash = large_dist(gen) % 100;    // ~100 URLs
        events.push_back(e);
    }
    std::cout << "   Generated " << events.size() << " events\n\n";

    // Process events through CBF filters
    std::cout << "3. Processing events through CBF filters\n";
    std::map<std::string, std::vector<uint64_t>> high_frequency_keys;

    for (const auto& event : events) {
        uint64_t counts[] = {
            cbf_filters[0].insert(event.UserID),
            cbf_filters[1].insert(event.ClientIP),
            cbf_filters[2].insert(event.UserAgentHash),
            cbf_filters[3].insert(event.URLHash)
        };

        // Flag suspicious activity: count > 50 (potential abuse)
        for (int i = 0; i < KEY_TYPES; ++i) {
            if (counts[i] > 50) {
                high_frequency_keys[key_names[i]].push_back(counts[i]);
            }
        }
    }

    // Display detection results
    std::cout << "   Processing complete.\n\n";
    std::cout << "4. Results:\n";
    std::cout << "   (Keys with count > 50 flagged as suspicious)\n\n";

    for (int i = 0; i < KEY_TYPES; ++i) {
        std::cout << "   " << key_names[i] << ":\n";
        std::cout << "     Non-Empty Buckets: " << cbf_filters[i].getNonEmptyBucketCount() << "\n";
        std::cout << "     Full Buckets: " << cbf_filters[i].getFullBucketCount() << "\n";

        if (!high_frequency_keys[key_names[i]].empty()) {
            std::cout << "     SUSPICIOUS: " << high_frequency_keys[key_names[i]].size()
                      << " keys exceed threshold\n";
        }
        std::cout << "\n";
    }

    // Demonstrate persistence
    std::cout << "5. Serializing filters to disk\n";
    for (int i = 0; i < KEY_TYPES; ++i) {
        cbf_filters[i].serialize("/tmp/", key_names[i] + "_");
        std::cout << "   Saved: " << key_names[i] << "_CountingBloomFilter.dat\n";
    }
    std::cout << "\n";

    return 0;
}
