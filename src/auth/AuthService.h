// Copyright (c) 2026 Imagery Business Systems, LLC.
// SPDX-License-Identifier: MIT
#pragma once

#include "Roles.h"
#include "services/IApiService.h"

#include <string>

struct SessionUser {
    long long id = 0;
    std::string username;
    std::string display_name;
    Role role = Role::None;
    long long restaurant_id = 0;
};

struct LoginResult {
    bool ok = false;
    std::string message;  // shown to the person; never says which part was wrong
    SessionUser user;
};

// Password login against app_user through IApiService. Passwords are bcrypt hashes
// in app_user.password_hash, checked here in the client.
class AuthService {
public:
    static constexpr size_t kMinPasswordLength = 8;

    explicit AuthService(IApiService& api) : api_(api) {}

    LoginResult login(long long restaurantId, const std::string& username,
                      const std::string& password);

    // Stores a new bcrypt hash. Throws std::invalid_argument when the password is too short.
    void setPassword(long long userId, const std::string& newPassword);

private:
    IApiService& api_;
};
