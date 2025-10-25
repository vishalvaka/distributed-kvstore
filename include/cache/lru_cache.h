// Forwarding header for LRU cache in cache namespace
#pragma once

#include "storage/lru_cache.h"

namespace kvstore {
namespace cache {
    using LRUCache = storage::LRUCache;
}
}

