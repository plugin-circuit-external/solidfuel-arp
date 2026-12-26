/****
 * solidArp - Stable Random Arpeggiator Plugin 
 * Copyright (C) 2023 Solid Fuel
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the 
 * Free Software Foundation, either version 3 of the License, or (at your 
 * option) any later version. This program is distributed in the hope that it 
 * will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty
 * of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the LICENSE file
 * in the root directory.
 ****/

#include "HashRandom.hpp"

#include "TinySHA1.hpp"

#include <cstdio>

void HashRandom::initialize(const std::uint8_t digest[20]) {
    long long seed = digest[0] |
        ((long long)digest[1] << 8) |
        ((long long)digest[2] << 16) |
        ((long long)digest[3] << 24) |
        ((long long)digest[4] << 32) |
        ((long long)digest[5] << 40) |
        ((long long)digest[6] << 48) |
        ((long long)digest[7] << 56);

    rng_.setSeed(seed);

}


HashRandom::HashRandom(const std::uint8_t digest[20]) {
    initialize(digest);
}
HashRandom::HashRandom(const char *category, long long key, double slot) {
        // The same text a stream would give, without allocating.
        char buf[128];
        auto length = std::snprintf(buf, sizeof(buf), "%s:%llx:%g", category, (unsigned long long)key, slot);

        sha1::SHA1 hash;
        hash.processBytes(buf, size_t(length));

        uint8_t digest[20];
        hash.getDigestBytes(digest);
        initialize(digest);

}
int HashRandom::nextInt(int min, int max) {
    return rng_.nextInt({min, max});
}

float HashRandom::nextFloat(float min, float max) {
    float range = max-min;
    float val= rng_.nextFloat();

    return val*range + min;

}

