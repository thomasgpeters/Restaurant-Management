#pragma once

// ─── ALS resource names ──────────────────────────────────────────────────────
// One place that maps each entity to its JSON:API collection path and type.
// Defaults are the class names in model/app_model.yaml. If the rebuilt ALS
// serves other names (check http://localhost:5656/api), change them here only.

namespace als {

struct Resource {
    const char* path;  // collection path under the API base URL
    const char* type;  // JSON:API "type" sent on POST and PATCH
};

inline constexpr Resource Restaurant       {"Restaurant/",       "Restaurant"};
inline constexpr Resource Category         {"Category/",         "Category"};
inline constexpr Resource MenuItem         {"MenuItem/",         "MenuItem"};
inline constexpr Resource Order            {"Order/",            "Order"};
inline constexpr Resource OrderItem        {"OrderItem/",        "OrderItem"};
inline constexpr Resource AppUser          {"AppUser/",          "AppUser"};
inline constexpr Resource DiningSection    {"DiningSection/",    "DiningSection"};
inline constexpr Resource DiningTable      {"DiningTable/",      "DiningTable"};
inline constexpr Resource ServerAssignment {"ServerAssignment/", "ServerAssignment"};
inline constexpr Resource UserFavorite     {"UserFavorite/",     "UserFavorite"};

}  // namespace als
