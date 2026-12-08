// Copyright (c) 2026 Imagery Business Systems, LLC.
// SPDX-License-Identifier: MIT
#include "Roles.h"

Role roleFromString(const std::string& s) {
    if (s == "Admin") return Role::Admin;
    if (s == "Manager") return Role::Manager;
    if (s == "Server") return Role::Server;
    if (s == "Counter" || s == "Front Desk") return Role::Counter;
    if (s == "Kitchen") return Role::Kitchen;
    return Role::None;
}

std::string roleName(Role role) {
    switch (role) {
        case Role::Admin: return "Admin";
        case Role::Manager: return "Manager";
        case Role::Server: return "Server";
        case Role::Counter: return "Counter";
        case Role::Kitchen: return "Kitchen";
        case Role::None: break;
    }
    return "";
}

bool canAccess(Role role, Area area) {
    switch (area) {
        case Area::ManagerTools:
        case Area::UserAdmin:
            return role == Role::Admin || role == Role::Manager;
        case Area::OrderEntry:
            return role == Role::Admin || role == Role::Manager ||
                   role == Role::Server || role == Role::Counter;
        case Area::KitchenBoard:
            return role == Role::Admin || role == Role::Manager || role == Role::Kitchen;
    }
    return false;
}

Area homeArea(Role role) {
    switch (role) {
        case Role::Admin:
        case Role::Manager: return Area::ManagerTools;
        case Role::Kitchen: return Area::KitchenBoard;
        default: return Area::OrderEntry;
    }
}
