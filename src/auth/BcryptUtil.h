// Copyright (c) 2026 Imagery Business Systems, LLC.
// SPDX-License-Identifier: MIT
#pragma once

#include <string>

// Portable bcrypt ($2a$, 60 characters), no libcrypt needed. Hashes interoperate
// with the Python `bcrypt` package and bcryptjs.
class BcryptUtil {
public:
    static std::string hashPassword(const std::string& password, int rounds = 10);
    static bool checkPassword(const std::string& password, const std::string& hash);
};
