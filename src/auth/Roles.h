// Copyright (c) 2026 Imagery Business Systems, LLC.
// SPDX-License-Identifier: MIT
#pragma once

#include <string>

// Roles are stored in app_user.role. The legacy value "Front Desk" is read as Counter.
enum class Role { None, Admin, Manager, Server, Counter, Kitchen };

// Areas of the application a role may enter.
enum class Area { ManagerTools, OrderEntry, KitchenBoard, UserAdmin };

Role roleFromString(const std::string& s);
std::string roleName(Role role);

bool canAccess(Role role, Area area);

// First screen after login; Role::None has none and returns the order-entry area
// only for callers that already refused the login.
Area homeArea(Role role);
