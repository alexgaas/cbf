import ctypes
from pathlib import Path

class CountingBloomFilter:
    def __init__(self, bucket_count=2**27, bucket_size=4, hash_func_count=3):
        self._lib = self._load_library()
        self._filter = self._lib.cbf_create(bucket_count, bucket_size, hash_func_count)

    @staticmethod
    def _load_library():
        lib_name = "cbf_shared"

        # Try to find the library in common locations
        paths = [
            Path(__file__).parent.parent / "build" / "lib" / f"{lib_name}.dylib",
            Path(__file__).parent.parent / "build" / "lib" / f"lib{lib_name}.dylib",
            Path(__file__).parent.parent / "build" / "lib" / f"{lib_name}.so",
            Path(__file__).parent.parent / "build" / "lib" / f"{lib_name}.dll",
            Path(__file__).parent.parent / "lib" / f"{lib_name}.dylib",
            Path("/usr/local/lib") / f"lib{lib_name}.dylib",
            Path("/usr/local/lib") / f"{lib_name}.so",
            Path("/opt/homebrew/lib") / f"lib{lib_name}.dylib",
        ]

        for lib_path in paths:
            if lib_path.exists():
                lib = ctypes.CDLL(str(lib_path))
                # Set return types for functions
                lib.cbf_create.argtypes = [ctypes.c_size_t, ctypes.c_uint8, ctypes.c_uint32]
                lib.cbf_create.restype = ctypes.c_void_p
                lib.cbf_destroy.argtypes = [ctypes.c_void_p]
                lib.cbf_insert.argtypes = [ctypes.c_void_p, ctypes.c_uint64]
                lib.cbf_insert.restype = ctypes.c_uint64
                lib.cbf_clear.argtypes = [ctypes.c_void_p]
                lib.cbf_shift_bucket_value_right.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_uint8]
                lib.cbf_is_full_bucket.argtypes = [ctypes.c_void_p, ctypes.c_size_t]
                lib.cbf_is_full_bucket.restype = ctypes.c_bool
                lib.cbf_get_max_count.argtypes = [ctypes.c_void_p]
                lib.cbf_get_max_count.restype = ctypes.c_uint64
                lib.cbf_get_full_bucket_count.argtypes = [ctypes.c_void_p]
                lib.cbf_get_full_bucket_count.restype = ctypes.c_size_t
                lib.cbf_get_non_empty_bucket_count.argtypes = [ctypes.c_void_p]
                lib.cbf_get_non_empty_bucket_count.restype = ctypes.c_size_t
                lib.cbf_get_bucket_count.argtypes = [ctypes.c_void_p]
                lib.cbf_get_bucket_count.restype = ctypes.c_size_t
                lib.cbf_get_bucket_size.argtypes = [ctypes.c_void_p]
                lib.cbf_get_bucket_size.restype = ctypes.c_uint8
                lib.cbf_get_hash_func_count.argtypes = [ctypes.c_void_p]
                lib.cbf_get_hash_func_count.restype = ctypes.c_uint32
                lib.cbf_serialize.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_char_p]
                lib.cbf_unserialize.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_char_p]
                return lib

        raise RuntimeError(f"Could not find {lib_name} library. Build the project first with: cd build && cmake .. && make")

    def insert(self, key):
        """Insert a key and return its count"""
        return self._lib.cbf_insert(self._filter, ctypes.c_uint64(key))

    def clear(self):
        """Clear all buckets"""
        self._lib.cbf_clear(self._filter)

    def shift_bucket_value_right(self, bucket_id, shift):
        """Shift bucket value right by specified bits"""
        self._lib.cbf_shift_bucket_value_right(self._filter, ctypes.c_size_t(bucket_id), ctypes.c_uint8(shift))

    def is_full_bucket(self, bucket_id):
        """Check if bucket is at maximum count"""
        return self._lib.cbf_is_full_bucket(self._filter, ctypes.c_size_t(bucket_id))

    def get_max_count(self):
        """Get maximum count value for buckets"""
        return self._lib.cbf_get_max_count(self._filter)

    def get_full_bucket_count(self):
        """Get number of full buckets"""
        return self._lib.cbf_get_full_bucket_count(self._filter)

    def get_non_empty_bucket_count(self):
        """Get number of non-empty buckets"""
        return self._lib.cbf_get_non_empty_bucket_count(self._filter)

    def get_bucket_count(self):
        """Get total bucket count"""
        return self._lib.cbf_get_bucket_count(self._filter)

    def get_bucket_size(self):
        """Get bucket size in bits"""
        return self._lib.cbf_get_bucket_size(self._filter)

    def get_hash_func_count(self):
        """Get number of hash functions"""
        return self._lib.cbf_get_hash_func_count(self._filter)

    def serialize(self, path, name_prefix):
        """Save filter to disk"""
        path_bytes = path.encode('utf-8')
        prefix_bytes = name_prefix.encode('utf-8')
        self._lib.cbf_serialize(self._filter, ctypes.c_char_p(path_bytes), ctypes.c_char_p(prefix_bytes))

    def unserialize(self, path, name_prefix):
        """Load filter from disk"""
        path_bytes = path.encode('utf-8')
        prefix_bytes = name_prefix.encode('utf-8')
        self._lib.cbf_unserialize(self._filter, ctypes.c_char_p(path_bytes), ctypes.c_char_p(prefix_bytes))

    def __del__(self):
        """Cleanup when object is destroyed"""
        if hasattr(self, '_lib') and hasattr(self, '_filter'):
            self._lib.cbf_destroy(self._filter)

    def __repr__(self):
        return (f"CountingBloomFilter(buckets={self.get_bucket_count()}, "
                f"bucket_size={self.get_bucket_size()}, "
                f"hash_funcs={self.get_hash_func_count()})")
