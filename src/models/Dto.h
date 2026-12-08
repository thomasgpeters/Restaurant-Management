#pragma once

#include <string>
#include <vector>

// ─── Plain Data Transfer Objects ─────────────────────────────────────────────
// Decoupled from Wt::Dbo ORM.  Both LocalApiService (SQLite) and
// RestApiService (ApiLogicServer JSON:API) return these same types.

struct RestaurantDto {
    long long id = 0;
    std::string name;
    std::string cuisine_type;
    std::string description;
};

struct CategoryDto {
    long long id = 0;
    std::string name;
    int sort_order = 0;
    long long restaurant_id = 0;
};

struct MenuItemDto {
    long long id = 0;
    std::string name;
    std::string description;
    double price = 0.0;
    bool available = true;
    long long category_id = 0;
    std::string image_url;      // plain URL or path; empty shows a placeholder tile
    int times_ordered = 0;      // derived by ALS, never written by a client
};

struct OrderDto {
    long long id = 0;
    int table_number = 0;
    std::string status;
    std::string customer_name;
    std::string notes;
    double total = 0.0;
    long long restaurant_id = 0;
    std::string created_at;
    std::string order_type;      // Dine-In, Takeout, Online, Partner
    std::string source;          // POS, Web, Grubhub, ...
    std::string payment_status;  // Unpaid, Paid, Refunded
    int guest_count = 0;
    long long table_id = 0;      // 0 = none
    long long server_id = 0;     // 0 = none
    std::string seated_at;
    std::string ready_at;
    std::string completed_at;
};

struct OrderItemDto {
    long long id = 0;
    int quantity = 0;
    double unit_price = 0.0;
    std::string special_instructions;
    long long order_id = 0;
    long long menu_item_id = 0;
    std::string menu_item_name;  // denormalized for display
    int seat_number = 0;         // 0 = whole table
};

struct UserDto {
    long long id = 0;
    std::string username;
    std::string display_name;
    std::string role;
    long long restaurant_id = 0;
    std::string email;
    bool active = true;
};

// Only returned by IApiService::getLoginRecord; kept apart from UserDto so lists of
// users never carry password hashes.
struct LoginRecordDto {
    UserDto user;
    std::string password_hash;
};

// ─── Seating ─────────────────────────────────────────────────────────────────

struct SectionDto {
    long long id = 0;
    std::string name;
    int sort_order = 0;
    long long restaurant_id = 0;
};

struct TableDto {
    long long id = 0;
    int table_number = 0;
    int seats = 2;
    int pos_x = 0;
    int pos_y = 0;
    std::string shape;
    bool active = true;
    long long section_id = 0;
    long long restaurant_id = 0;
};

// A server covers a whole section or one table (exactly one of the two ids is set)
// for a shift date (YYYY-MM-DD). A table row overrides the section row.
struct ServerAssignmentDto {
    long long id = 0;
    std::string shift_date;
    long long user_id = 0;
    long long section_id = 0;
    long long table_id = 0;
    long long restaurant_id = 0;
};

struct FavoriteDto {
    long long id = 0;
    int sort_order = 0;
    long long user_id = 0;
    long long menu_item_id = 0;
};

// ─── Order entry ─────────────────────────────────────────────────────────────

struct NewOrderLineDto {
    long long menu_item_id = 0;
    int quantity = 1;
    int seat_number = 0;         // 0 = whole table
    std::string special_instructions;
};

struct NewOrderDto {
    long long restaurant_id = 0;
    std::string order_type = "Dine-In";
    std::string source = "POS";
    long long table_id = 0;      // dine-in only
    int table_number = 0;        // dine-in only, copied from the table
    long long server_id = 0;
    int guest_count = 0;
    std::string customer_name;
    std::string notes;
    std::vector<NewOrderLineDto> lines;
};
