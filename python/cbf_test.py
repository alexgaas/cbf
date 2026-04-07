#!/usr/bin/env python3
import random
from dataclasses import dataclass
from cbf import CountingBloomFilter

@dataclass
class TrafficEvent:
    UserID: int
    ClientIP: int
    UserAgentHash: int
    URLHash: int

def main():
    # Initialize CBF for each key type
    KEY_TYPES = 4
    key_names = ["UserID", "ClientIP", "UserAgentHash", "URLHash"]
    cbf_filters = [CountingBloomFilter(1024, 8, 3) for _ in range(KEY_TYPES)]

    print(f"1. Initialized {KEY_TYPES} counting bloom filters:")
    for i, name in enumerate(key_names):
        print(f"   [{i}] {name}")
    print()

    # Generate simulated traffic events
    print("2. Generating simulated traffic events")
    random.seed(42)
    events = []
    for i in range(1000):
        event = TrafficEvent(
            UserID=random.randint(0, 1000000) % 50,      # ~50 unique users
            ClientIP=random.randint(0, 65535),           # Various IPs
            UserAgentHash=random.randint(0, 1000000) % 20,  # ~20 user agents
            URLHash=random.randint(0, 1000000) % 100     # ~100 URLs
        )
        events.append(event)
    print(f"   Generated {len(events)} events\n")

    # Process events through CBF filters
    print("3. Processing events through CBF filters")
    high_frequency_keys = {name: [] for name in key_names}

    for event in events:
        counts = [
            cbf_filters[0].insert(event.UserID),
            cbf_filters[1].insert(event.ClientIP),
            cbf_filters[2].insert(event.UserAgentHash),
            cbf_filters[3].insert(event.URLHash)
        ]

        # Flag suspicious activity: count > 50 (potential abuse)
        for i in range(KEY_TYPES):
            if counts[i] > 50:
                high_frequency_keys[key_names[i]].append(counts[i])

    # Display detection results
    print("   Processing complete.\n")
    print("4. Results:")
    print("   (Keys with count > 50 flagged as suspicious)\n")

    for i in range(KEY_TYPES):
        print(f"   {key_names[i]}:")
        print(f"     Non-Empty Buckets: {cbf_filters[i].get_non_empty_bucket_count()}")
        print(f"     Full Buckets: {cbf_filters[i].get_full_bucket_count()}")

        if high_frequency_keys[key_names[i]]:
            print(f"     SUSPICIOUS: {len(high_frequency_keys[key_names[i]])} keys exceed threshold")
        print()

    # Demonstrate persistence
    print("5. Serializing filters to disk")
    for i in range(KEY_TYPES):
        cbf_filters[i].serialize("/tmp/", f"{key_names[i]}_")
        print(f"   Saved: {key_names[i]}_CountingBloomFilter.dat")
    print()

if __name__ == "__main__":
    main()
