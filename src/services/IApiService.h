#pragma once

#include "../models/Dto.h"
#include <vector>
#include <string>
#include <memory>
#include <optional>
#include <stdexcept>

// ─── Abstract API Service Interface ──────────────────────────────────────────
// All widgets program against this interface.  Concrete implementations:
//   LocalApiService  – Wt::Dbo / SQLite  (offline / local dev)
//   RestApiService   – HTTP JSON:API      (ApiLogicServer)

class IApiService {
public:
    virtual ~IApiService() = default;

    // ── Restaurant ──
    virtual std::vector<RestaurantDto> getRestaurants() = 0;
    virtual RestaurantDto getRestaurant(long long id) = 0;

    // ── Category ──
    virtual std::vector<CategoryDto> getCategories(long long restaurantId) = 0;

    // ── MenuItem ──
    virtual std::vector<MenuItemDto> getMenuItemsByCategory(long long categoryId) = 0;
    virtual std::vector<MenuItemDto> getMenuItemsByRestaurant(long long restaurantId) = 0;
    virtual MenuItemDto getMenuItem(long long id) = 0;
    virtual void updateMenuItemAvailability(long long id, bool available) = 0;

    // ── Order ──
    virtual std::vector<OrderDto> getOrders(long long restaurantId) = 0;
    virtual std::vector<OrderDto> getOrdersByStatus(long long restaurantId,
                                                     const std::string& status) = 0;
    virtual std::vector<OrderDto> getActiveOrders(long long restaurantId) = 0;
    virtual OrderDto getOrder(long long id) = 0;
    virtual OrderDto createOrder(long long restaurantId, int tableNumber,
                                  const std::string& customerName,
                                  const std::string& notes) = 0;
    virtual void addOrderItem(long long orderId, long long menuItemId,
                              int quantity, const std::string& instructions) = 0;
    virtual void updateOrderStatus(long long orderId, const std::string& status) = 0;
    virtual void cancelOrder(long long orderId) = 0;

    // ── OrderItem ──
    virtual std::vector<OrderItemDto> getOrderItems(long long orderId) = 0;

    // ── Dashboard / reporting ──
    virtual int getOrderCount(long long restaurantId) = 0;
    virtual double getRevenue(long long restaurantId) = 0;
    virtual int getPendingOrderCount(long long restaurantId) = 0;
    virtual int getInProgressOrderCount(long long restaurantId) = 0;

    // ── Features that need the ALS backend ──
    // Defaults throw so LocalApiService (SQLite) keeps compiling unchanged.

    // Order entry: one call creates the order and its lines. The server derives
    // totals, unit prices and table state.
    virtual OrderDto createOrder(const NewOrderDto&) { unsupported("createOrder"); return {}; }
    virtual void updatePaymentStatus(long long, const std::string&) { unsupported("updatePaymentStatus"); }

    // Order lists filtered on the server
    virtual std::vector<OrderDto> getOrdersByType(long long, const std::string&, bool = true) {
        unsupported("getOrdersByType"); return {}; }
    virtual OrderDto getOpenOrderForTable(long long) { unsupported("getOpenOrderForTable"); return {}; }

    // Menu management and popularity
    virtual std::vector<MenuItemDto> getPopularMenuItems(long long, int) {
        unsupported("getPopularMenuItems"); return {}; }
    virtual MenuItemDto saveMenuItem(const MenuItemDto&) { unsupported("saveMenuItem"); return {}; }
    virtual void deleteMenuItem(long long) { unsupported("deleteMenuItem"); }

    // Favorites (per user)
    virtual std::vector<FavoriteDto> getFavorites(long long) { unsupported("getFavorites"); return {}; }
    virtual FavoriteDto addFavorite(long long, long long) { unsupported("addFavorite"); return {}; }
    virtual void removeFavorite(long long) { unsupported("removeFavorite"); }

    // Seating
    virtual std::vector<SectionDto> getSections(long long) { unsupported("getSections"); return {}; }
    virtual SectionDto saveSection(const SectionDto&) { unsupported("saveSection"); return {}; }
    virtual void deleteSection(long long) { unsupported("deleteSection"); }

    virtual std::vector<TableDto> getTables(long long) { unsupported("getTables"); return {}; }
    virtual TableDto saveTable(const TableDto&) { unsupported("saveTable"); return {}; }
    virtual void deleteTable(long long) { unsupported("deleteTable"); }

    virtual std::vector<ServerAssignmentDto> getAssignments(long long, const std::string&) {
        unsupported("getAssignments"); return {}; }
    virtual ServerAssignmentDto saveAssignment(const ServerAssignmentDto&) {
        unsupported("saveAssignment"); return {}; }
    virtual void deleteAssignment(long long) { unsupported("deleteAssignment"); }

    // Password login. supportsLogin() is false for data sources without app_user passwords
    // (local SQLite), where the app keeps the old role picker for development.
    virtual bool supportsLogin() const { return false; }
    virtual std::optional<LoginRecordDto> getLoginRecord(long long, const std::string&) {
        unsupported("getLoginRecord"); return std::nullopt; }
    virtual void setPasswordHash(long long, const std::string&) { unsupported("setPasswordHash"); }

    // Users
    virtual std::vector<UserDto> getUsers(long long) { unsupported("getUsers"); return {}; }
    virtual UserDto saveUser(const UserDto&) { unsupported("saveUser"); return {}; }

protected:
    [[noreturn]] static void failUnsupported(const char* what) {
        throw std::runtime_error(std::string(what) + " needs the ALS data source");
    }
    static void unsupported(const char* what) { failUnsupported(what); }
};
