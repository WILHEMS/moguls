#include "keymac.h"

// A compact keyed 64-bit hash against casual editing without the embedded secret
uint64_t keymac(uint64_t k0, uint64_t k1, const uint8_t *msg, size_t n) {
    uint64_t h = k0 ^ 0x9E3779B97F4A7C15ULL;
    for (size_t i = 0; i < n; i++) {
        h ^= (uint64_t)msg[i];
        h *= 0x100000001B3ULL;        
        h ^= h >> 29;
        h += k1 + (uint64_t)i;
    }
    h ^= n * 0xff51afd7ed558ccdULL;
    h ^= h >> 33; h *= 0xff51afd7ed558ccdULL;
    h ^= h >> 33; h *= 0xc4ceb9fe1a85ec53ULL;
    h ^= h >> 33;
    return h;
}

// Secret stored XOR-masked so it is not a clean literal in strings
static const uint64_t MASK0 = 0xA5A5A5A5A5A5A5A5ULL;
static const uint64_t MASK1 = 0x5A5A5A5A5A5A5A5AULL;
static const uint64_t OBF0  = 0x3C9D2F7E14B8E0D6ULL; /* k0 ^ MASK0 */
static const uint64_t OBF1  = 0x71E4C0A9B63D2F18ULL; /* k1 ^ MASK1 */

void keymac_secret(uint64_t *k0, uint64_t *k1) {
    *k0 = OBF0 ^ MASK0;
    *k1 = OBF1 ^ MASK1;
}
