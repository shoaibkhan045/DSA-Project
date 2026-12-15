// HashUtils.h
#ifndef HASH_UTILS_H
#define HASH_UTILS_H

#include <string>
#include <cstdint>

uint32_t fnv1aHash(const std::string& text);
std::string toHexString(uint32_t value);

#endif