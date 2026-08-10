#ifndef KEYMAC_H
#define KEYMAC_H
#include <stdint.h>
#include <stddef.h>

// 64-bit keyed hash to ensure testing data integrity
uint64_t keymac(uint64_t k0, uint64_t k1, const uint8_t *msg, size_t n);

void keymac_secret(uint64_t *k0, uint64_t *k1);

#endif
