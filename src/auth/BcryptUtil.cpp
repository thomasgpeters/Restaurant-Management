// Copyright (c) 2026 Imagery Business Systems, LLC.
// SPDX-License-Identifier: MIT
#include "BcryptUtil.h"

#include "bcrypt/blowfish.h"

#include <cstring>
#include <random>
#include <stdexcept>

std::string BcryptUtil::hashPassword(const std::string& password, int rounds) {
    if (rounds < 4) rounds = 4;
    if (rounds > 31) rounds = 31;

    std::random_device rd;
    uint8_t raw[16];
    for (auto& b : raw) b = static_cast<uint8_t>(rd());

    char salt[30];
    bcrypt_gensalt(salt, sizeof(salt), rounds, raw);

    char hash[64];
    if (bcrypt_hashpass(password.c_str(), salt, hash, sizeof(hash)) != 0)
        throw std::runtime_error("bcrypt hash generation failed");
    return hash;
}

bool BcryptUtil::checkPassword(const std::string& password, const std::string& hash) {
    if (hash.size() < 29) return false;

    char computed[64];
    if (bcrypt_hashpass(password.c_str(), hash.c_str(), computed, sizeof(computed)) != 0)
        return false;
    if (std::strlen(computed) != hash.size()) return false;

    // Constant-time comparison
    volatile int diff = 0;
    for (size_t i = 0; i < hash.size(); ++i) diff |= (computed[i] ^ hash[i]);
    return diff == 0;
}
