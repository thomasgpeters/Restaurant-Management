#pragma once

#include "ApiClient.h"
#include "IApiService.h"
#include "SiteConfig.h"

#include <memory>
#include <mutex>
#include <string>

// ─── REST (ApiLogicServer / JSON:API) implementation of IApiService ──────────
// All HTTP goes through api::ApiClient. The base URL comes from SiteConfig;
// credentials come from ALS_AUTH_USER / ALS_AUTH_PASS (never from the config
// file). Without ALS_AUTH_USER the client talks to ALS anonymously.
//
// Clients send facts only: totals, unit prices, times_ordered and the
// ready/completed timestamps are derived by ALS rules (docs/logic/).

class RestApiService : public IApiService {
public:
    explicit RestApiService(std::shared_ptr<SiteConfig> config);

    using IApiService::createOrder;

    std::vector<RestaurantDto> getRestaurants() override;
    RestaurantDto getRestaurant(long long id) override;

    std::vector<CategoryDto> getCategories(long long restaurantId) override;

    std::vector<MenuItemDto> getMenuItemsByCategory(long long categoryId) override;
    std::vector<MenuItemDto> getMenuItemsByRestaurant(long long restaurantId) override;
    MenuItemDto getMenuItem(long long id) override;
    void updateMenuItemAvailability(long long id, bool available) override;

    std::vector<OrderDto> getOrders(long long restaurantId) override;
    std::vector<OrderDto> getOrdersByStatus(long long restaurantId,
                                             const std::string& status) override;
    std::vector<OrderDto> getActiveOrders(long long restaurantId) override;
    OrderDto getOrder(long long id) override;
    OrderDto createOrder(long long restaurantId, int tableNumber,
                          const std::string& customerName,
                          const std::string& notes) override;
    void addOrderItem(long long orderId, long long menuItemId,
                      int quantity, const std::string& instructions) override;
    void updateOrderStatus(long long orderId, const std::string& status) override;
    void cancelOrder(long long orderId) override;

    std::vector<OrderItemDto> getOrderItems(long long orderId) override;

    int getOrderCount(long long restaurantId) override;
    double getRevenue(long long restaurantId) override;
    int getPendingOrderCount(long long restaurantId) override;
    int getInProgressOrderCount(long long restaurantId) override;

    // ── ALS-only features ──
    OrderDto createOrder(const NewOrderDto& order) override;
    void updatePaymentStatus(long long orderId, const std::string& paymentStatus) override;
    std::vector<OrderDto> getOrdersByType(long long restaurantId, const std::string& orderType,
                                           bool openOnly) override;
    OrderDto getOpenOrderForTable(long long tableId) override;

    std::vector<MenuItemDto> getPopularMenuItems(long long restaurantId, int limit) override;
    MenuItemDto saveMenuItem(const MenuItemDto& item) override;
    void deleteMenuItem(long long id) override;

    std::vector<FavoriteDto> getFavorites(long long userId) override;
    FavoriteDto addFavorite(long long userId, long long menuItemId) override;
    void removeFavorite(long long favoriteId) override;

    std::vector<SectionDto> getSections(long long restaurantId) override;
    SectionDto saveSection(const SectionDto& section) override;
    void deleteSection(long long id) override;

    std::vector<TableDto> getTables(long long restaurantId) override;
    TableDto saveTable(const TableDto& table) override;
    void deleteTable(long long id) override;

    std::vector<ServerAssignmentDto> getAssignments(long long restaurantId,
                                                     const std::string& shiftDate) override;
    ServerAssignmentDto saveAssignment(const ServerAssignmentDto& assignment) override;
    void deleteAssignment(long long id) override;

    bool supportsLogin() const override { return true; }
    std::optional<LoginRecordDto> getLoginRecord(long long restaurantId,
                                                  const std::string& username) override;
    void setPasswordHash(long long userId, const std::string& hash) override;

    std::vector<UserDto> getUsers(long long restaurantId) override;
    UserDto saveUser(const UserDto& user) override;

private:
    // The client is rebuilt when the configured URL changes (Settings page).
    std::shared_ptr<api::ApiClient> client();

    std::shared_ptr<SiteConfig> config_;
    std::shared_ptr<api::ApiClient> client_;
    std::string clientUrl_;
    std::mutex clientMutex_;
};
