## Counting Bloom Filter

A high-performance counting bloom filter implementation in C++ with Python bindings for frequency-based filtering.

### Features

- Efficient frequency counting with bounded memory
- Multiple hash functions for accuracy
- Overflow protection at maximum count
- Serialize/deserialize to disk
- Python wrapper via ctypes for easy integration

### Building

```bash
cd build
cmake .. && make
```

### Outputs

- `bin/cbf_app` - C++ example
- `python3 python/cbf_test.py` - Python example
- `lib/cbf_shared.dylib` - Shared library (macOS)

Both C++ and Python versions include a detection use case that:
- Tracks 4 key types (UserID, ClientIP, UserAgentHash, URLHash)
- Processes 1000 simulated traffic events
- Flags suspicious activity when count > 50
- Demonstrates persistence across filters
