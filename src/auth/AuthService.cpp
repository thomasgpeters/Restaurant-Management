// Copyright (c) 2026 Imagery Business Systems, LLC.
// SPDX-License-Identifier: MIT
#include "AuthService.h"

#include "BcryptUtil.h"

#include <stdexcept>

namespace {
const char* kRefused = "Wrong username or password";

// A real bcrypt hash of a throwaway string. Checked when the user is unknown so
// that a missing user and a wrong password take the same time.
const char* kDummyHash = "$2a$10$N9qo8uLOickgx2ZMRZoMyeIjZAgcfl7p92ldGxad68LJZdL17lhWy";
}  // namespace

LoginResult AuthService::login(long long restaurantId, const std::string& username,
                               const std::string& password) {
    LoginResult r;
    r.message = kRefused;
    if (username.empty() || password.empty()) return r;

    auto record = api_.getLoginRecord(restaurantId, username);
    if (!record || record->password_hash.empty()) {
        BcryptUtil::checkPassword(password, kDummyHash);
        return r;
    }
    if (!BcryptUtil::checkPassword(password, record->password_hash)) return r;
    if (!record->user.active) {
        r.message = "This account is turned off";
        return r;
    }
    Role role = roleFromString(record->user.role);
    if (role == Role::None) {
        r.message = "This account has no valid role";
        return r;
    }

    r.ok = true;
    r.message.clear();
    r.user = {record->user.id, record->user.username, record->user.display_name, role,
              record->user.restaurant_id};
    return r;
}

void AuthService::setPassword(long long userId, const std::string& newPassword) {
    if (newPassword.size() < kMinPasswordLength)
        throw std::invalid_argument("Password must be at least " +
                                    std::to_string(kMinPasswordLength) + " characters");
    api_.setPasswordHash(userId, BcryptUtil::hashPassword(newPassword));
}
