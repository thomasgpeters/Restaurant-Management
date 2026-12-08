#include "RestApiService.h"

#include "AlsResources.h"

#include <algorithm>
#include <cstdlib>
#include <map>

using api::Json;
using api::Query;

namespace {

// ─── Resource → DTO ──────────────────────────────────────────────────────────

RestaurantDto toRestaurant(const Json& r) {
    const Json& a = api::attrsOf(r);
    RestaurantDto d;
    d.id = api::idOf(r);
    d.name = api::str(a, "name");
    d.cuisine_type = api::str(a, "cuisine_type");
    d.description = api::str(a, "description");
    return d;
}

CategoryDto toCategory(const Json& r) {
    const Json& a = api::attrsOf(r);
    CategoryDto d;
    d.id = api::idOf(r);
    d.name = api::str(a, "name");
    d.sort_order = static_cast<int>(api::num(a, "sort_order"));
    d.restaurant_id = api::num(a, "restaurant_id");
    return d;
}

MenuItemDto toMenuItem(const Json& r) {
    const Json& a = api::attrsOf(r);
    MenuItemDto d;
    d.id = api::idOf(r);
    d.name = api::str(a, "name");
    d.description = api::str(a, "description");
    d.price = api::dbl(a, "price");
    d.available = api::flag(a, "available", true);
    d.category_id = api::num(a, "category_id");
    d.image_url = api::str(a, "image_url");
    d.times_ordered = static_cast<int>(api::num(a, "times_ordered"));
    return d;
}

OrderDto toOrder(const Json& r) {
    const Json& a = api::attrsOf(r);
    OrderDto d;
    d.id = api::idOf(r);
    d.table_number = static_cast<int>(api::num(a, "table_number"));
    d.status = api::str(a, "status");
    d.customer_name = api::str(a, "customer_name");
    d.notes = api::str(a, "notes");
    d.total = api::dbl(a, "total");
    d.restaurant_id = api::num(a, "restaurant_id");
    d.created_at = api::str(a, "created_at");
    d.order_type = api::str(a, "order_type");
    d.source = api::str(a, "source");
    d.payment_status = api::str(a, "payment_status");
    d.guest_count = static_cast<int>(api::num(a, "guest_count"));
    d.table_id = api::num(a, "table_id");
    d.server_id = api::num(a, "server_id");
    d.seated_at = api::str(a, "seated_at");
    d.ready_at = api::str(a, "ready_at");
    d.completed_at = api::str(a, "completed_at");
    return d;
}

OrderItemDto toOrderItem(const Json& r) {
    const Json& a = api::attrsOf(r);
    OrderItemDto d;
    d.id = api::idOf(r);
    d.quantity = static_cast<int>(api::num(a, "quantity"));
    d.unit_price = api::dbl(a, "unit_price");
    d.special_instructions = api::str(a, "special_instructions");
    d.order_id = api::num(a, "order_id");
    d.menu_item_id = api::num(a, "menu_item_id");
    d.seat_number = static_cast<int>(api::num(a, "seat_number"));
    return d;
}

UserDto toUser(const Json& r) {
    const Json& a = api::attrsOf(r);
    UserDto d;
    d.id = api::idOf(r);
    d.username = api::str(a, "username");
    d.display_name = api::str(a, "display_name");
    d.role = api::str(a, "role");
    d.restaurant_id = api::num(a, "restaurant_id");
    d.email = api::str(a, "email");
    d.active = api::flag(a, "active", true);
    return d;
}

SectionDto toSection(const Json& r) {
    const Json& a = api::attrsOf(r);
    SectionDto d;
    d.id = api::idOf(r);
    d.name = api::str(a, "name");
    d.sort_order = static_cast<int>(api::num(a, "sort_order"));
    d.restaurant_id = api::num(a, "restaurant_id");
    return d;
}

TableDto toTable(const Json& r) {
    const Json& a = api::attrsOf(r);
    TableDto d;
    d.id = api::idOf(r);
    d.table_number = static_cast<int>(api::num(a, "table_number"));
    d.seats = static_cast<int>(api::num(a, "seats", 2));
    d.pos_x = static_cast<int>(api::num(a, "pos_x"));
    d.pos_y = static_cast<int>(api::num(a, "pos_y"));
    d.shape = api::str(a, "shape");
    d.active = api::flag(a, "active", true);
    d.section_id = api::num(a, "section_id");
    d.restaurant_id = api::num(a, "restaurant_id");
    return d;
}

ServerAssignmentDto toAssignment(const Json& r) {
    const Json& a = api::attrsOf(r);
    ServerAssignmentDto d;
    d.id = api::idOf(r);
    d.shift_date = api::str(a, "shift_date");
    d.user_id = api::num(a, "user_id");
    d.section_id = api::num(a, "section_id");
    d.table_id = api::num(a, "table_id");
    d.restaurant_id = api::num(a, "restaurant_id");
    return d;
}

FavoriteDto toFavorite(const Json& r) {
    const Json& a = api::attrsOf(r);
    FavoriteDto d;
    d.id = api::idOf(r);
    d.sort_order = static_cast<int>(api::num(a, "sort_order"));
    d.user_id = api::num(a, "user_id");
    d.menu_item_id = api::num(a, "menu_item_id");
    return d;
}

template <class T>
std::vector<T> mapData(const Json& doc, T (*fn)(const Json&)) {
    std::vector<T> out;
    const Json& d = api::dataOf(doc);
    if (d.is_array())
        for (const auto& r : d) out.push_back(fn(r));
    return out;
}

template <class T>
T mapOne(const Json& doc, T (*fn)(const Json&)) {
    const Json& d = api::dataOf(doc);
    return d.is_object() ? fn(d) : T{};
}

std::pair<std::string, Json> eq(const std::string& field, long long v) {
    return api::ApiClient::filter(field, v);
}

// Statuses after which an order no longer occupies the kitchen or a table.
bool isOpen(const std::string& status) {
    return status != "Served" && status != "Completed" && status != "Cancelled" &&
           status != "Picked Up";
}

// Only set a foreign key when there is one; 0 means "none" in the DTOs.
Json fk(long long id) { return id > 0 ? Json(id) : Json(nullptr); }

}  // namespace

// ─── Construction ────────────────────────────────────────────────────────────

RestApiService::RestApiService(std::shared_ptr<SiteConfig> config)
    : config_(std::move(config)) {}

std::shared_ptr<api::ApiClient> RestApiService::client() {
    std::lock_guard<std::mutex> lock(clientMutex_);
    std::string url = config_->apiBaseUrl();
    if (!client_ || url != clientUrl_) {
        api::ApiConfig cfg;
        cfg.baseUrl = url;
        if (const char* u = std::getenv("ALS_AUTH_USER")) cfg.username = u;
        if (const char* p = std::getenv("ALS_AUTH_PASS")) cfg.password = p;
        client_ = std::make_shared<api::ApiClient>(cfg);
        clientUrl_ = url;
    }
    return client_;
}

// ─── Restaurant / category / menu ────────────────────────────────────────────

std::vector<RestaurantDto> RestApiService::getRestaurants() {
    return mapData(client()->getAll(als::Restaurant.path), toRestaurant);
}

RestaurantDto RestApiService::getRestaurant(long long id) {
    return mapOne(client()->get(std::string(als::Restaurant.path) + std::to_string(id) + "/"),
                  toRestaurant);
}

std::vector<CategoryDto> RestApiService::getCategories(long long restaurantId) {
    return mapData(client()->getAll(als::Category.path,
                                    {eq("restaurant_id", restaurantId), {"sort", "sort_order"}}),
                   toCategory);
}

std::vector<MenuItemDto> RestApiService::getMenuItemsByCategory(long long categoryId) {
    return mapData(client()->getAll(als::MenuItem.path, {eq("category_id", categoryId)}),
                   toMenuItem);
}

std::vector<MenuItemDto> RestApiService::getMenuItemsByRestaurant(long long restaurantId) {
    // menu_item has no restaurant_id; go through the restaurant's categories.
    std::vector<MenuItemDto> all;
    for (const auto& cat : getCategories(restaurantId)) {
        auto items = getMenuItemsByCategory(cat.id);
        all.insert(all.end(), items.begin(), items.end());
    }
    return all;
}

MenuItemDto RestApiService::getMenuItem(long long id) {
    return mapOne(client()->get(std::string(als::MenuItem.path) + std::to_string(id) + "/"),
                  toMenuItem);
}

void RestApiService::updateMenuItemAvailability(long long id, bool available) {
    client()->update(als::MenuItem.path, std::to_string(id), als::MenuItem.type,
                     {{"available", available}});
}

std::vector<MenuItemDto> RestApiService::getPopularMenuItems(long long restaurantId, int limit) {
    auto items = getMenuItemsByRestaurant(restaurantId);
    items.erase(std::remove_if(items.begin(), items.end(),
                               [](const MenuItemDto& m) { return !m.available; }),
                items.end());
    std::stable_sort(items.begin(), items.end(), [](const MenuItemDto& a, const MenuItemDto& b) {
        return a.times_ordered > b.times_ordered;
    });
    if (limit > 0 && static_cast<int>(items.size()) > limit) items.resize(limit);
    return items;
}

MenuItemDto RestApiService::saveMenuItem(const MenuItemDto& m) {
    // times_ordered is derived by ALS and is never sent.
    Json attrs = {{"name", m.name},
                  {"description", m.description},
                  {"price", m.price},
                  {"available", m.available},
                  {"category_id", m.category_id},
                  {"image_url", m.image_url.empty() ? Json(nullptr) : Json(m.image_url)}};
    Json doc = m.id > 0 ? client()->update(als::MenuItem.path, std::to_string(m.id),
                                           als::MenuItem.type, attrs)
                        : client()->create(als::MenuItem.path, als::MenuItem.type, attrs);
    MenuItemDto saved = mapOne(doc, toMenuItem);
    return saved.id ? saved : getMenuItem(m.id);
}

void RestApiService::deleteMenuItem(long long id) {
    client()->remove(als::MenuItem.path, std::to_string(id));
}

// ─── Orders ──────────────────────────────────────────────────────────────────

std::vector<OrderDto> RestApiService::getOrders(long long restaurantId) {
    return mapData(client()->getAll(als::Order.path,
                                    {eq("restaurant_id", restaurantId), {"sort", "-id"}}),
                   toOrder);
}

std::vector<OrderDto> RestApiService::getOrdersByStatus(long long restaurantId,
                                                         const std::string& status) {
    return mapData(client()->getAll(als::Order.path,
                                    {eq("restaurant_id", restaurantId),
                                     api::ApiClient::filter("status", status), {"sort", "id"}}),
                   toOrder);
}

std::vector<OrderDto> RestApiService::getActiveOrders(long long restaurantId) {
    auto all = getOrders(restaurantId);
    std::vector<OrderDto> out;
    for (auto& o : all)
        if (isOpen(o.status)) out.push_back(o);
    std::sort(out.begin(), out.end(),
              [](const OrderDto& a, const OrderDto& b) { return a.id < b.id; });
    return out;
}

std::vector<OrderDto> RestApiService::getOrdersByType(long long restaurantId,
                                                       const std::string& orderType,
                                                       bool openOnly) {
    auto orders = mapData(client()->getAll(als::Order.path,
                                           {eq("restaurant_id", restaurantId),
                                            api::ApiClient::filter("order_type", orderType),
                                            {"sort", "id"}}),
                          toOrder);
    if (openOnly)
        orders.erase(std::remove_if(orders.begin(), orders.end(),
                                    [](const OrderDto& o) { return !isOpen(o.status); }),
                     orders.end());
    return orders;
}

OrderDto RestApiService::getOpenOrderForTable(long long tableId) {
    auto orders = mapData(client()->getAll(als::Order.path,
                                           {eq("table_id", tableId),
                                            api::ApiClient::filter("order_type", "Dine-In"),
                                            {"sort", "-id"}}),
                          toOrder);
    for (auto& o : orders)
        if (isOpen(o.status)) return o;
    return {};
}

OrderDto RestApiService::getOrder(long long id) {
    return mapOne(client()->get(std::string(als::Order.path) + std::to_string(id) + "/"),
                  toOrder);
}

OrderDto RestApiService::createOrder(long long restaurantId, int tableNumber,
                                      const std::string& customerName,
                                      const std::string& notes) {
    NewOrderDto n;
    n.restaurant_id = restaurantId;
    n.order_type = tableNumber > 0 ? "Dine-In" : "Takeout";
    n.table_number = tableNumber;
    n.customer_name = customerName;
    n.notes = notes;
    return createOrder(n);
}

OrderDto RestApiService::createOrder(const NewOrderDto& n) {
    Json attrs = {{"restaurant_id", n.restaurant_id},
                  {"order_type", n.order_type},
                  {"source", n.source},
                  {"status", "Pending"},
                  {"payment_status", "Unpaid"},
                  {"table_number", n.table_number},
                  {"table_id", fk(n.table_id)},
                  {"server_id", fk(n.server_id)},
                  {"guest_count", n.guest_count},
                  {"customer_name", n.customer_name},
                  {"notes", n.notes}};
    auto c = client();
    OrderDto order = mapOne(c->create(als::Order.path, als::Order.type, attrs), toOrder);
    if (order.id == 0) throw api::ApiError(0, "ALS did not return the new order");

    for (const auto& line : n.lines) {
        Json la = {{"order_id", order.id},
                   {"menu_item_id", line.menu_item_id},
                   {"quantity", line.quantity},
                   {"special_instructions", line.special_instructions},
                   {"seat_number", line.seat_number > 0 ? Json(line.seat_number) : Json(nullptr)}};
        c->create(als::OrderItem.path, als::OrderItem.type, la);
    }
    // Re-read so the caller sees the totals ALS derived.
    return n.lines.empty() ? order : getOrder(order.id);
}

void RestApiService::addOrderItem(long long orderId, long long menuItemId, int quantity,
                                   const std::string& instructions) {
    // unit_price and the order total are derived by ALS rules.
    client()->create(als::OrderItem.path, als::OrderItem.type,
                     {{"order_id", orderId},
                      {"menu_item_id", menuItemId},
                      {"quantity", quantity},
                      {"special_instructions", instructions}});
}

void RestApiService::updateOrderStatus(long long orderId, const std::string& status) {
    client()->update(als::Order.path, std::to_string(orderId), als::Order.type,
                     {{"status", status}});
}

void RestApiService::updatePaymentStatus(long long orderId, const std::string& paymentStatus) {
    client()->update(als::Order.path, std::to_string(orderId), als::Order.type,
                     {{"payment_status", paymentStatus}});
}

void RestApiService::cancelOrder(long long orderId) { updateOrderStatus(orderId, "Cancelled"); }

std::vector<OrderItemDto> RestApiService::getOrderItems(long long orderId) {
    Json doc = client()->getAll(als::OrderItem.path, {eq("order_id", orderId), {"include", "menu_item"}});

    std::map<long long, std::string> names;
    if (doc.contains("included") && doc["included"].is_array())
        for (const auto& inc : doc["included"])
            names[api::idOf(inc)] = api::str(api::attrsOf(inc), "name");

    auto items = mapData(doc, toOrderItem);
    for (auto& it : items) {
        auto n = names.find(it.menu_item_id);
        if (n != names.end()) it.menu_item_name = n->second;
    }
    return items;
}

// ─── Dashboard ───────────────────────────────────────────────────────────────
// Client-side aggregation is kept until Phase 2 moves these to server filters.

int RestApiService::getOrderCount(long long restaurantId) {
    return static_cast<int>(getOrders(restaurantId).size());
}

double RestApiService::getRevenue(long long restaurantId) {
    double total = 0.0;
    for (const auto& o : getOrders(restaurantId))
        if (o.status == "Served" || o.status == "Completed") total += o.total;
    return total;
}

int RestApiService::getPendingOrderCount(long long restaurantId) {
    return static_cast<int>(getOrdersByStatus(restaurantId, "Pending").size());
}

int RestApiService::getInProgressOrderCount(long long restaurantId) {
    return static_cast<int>(getOrdersByStatus(restaurantId, "In Progress").size());
}

// ─── Favorites ───────────────────────────────────────────────────────────────

std::vector<FavoriteDto> RestApiService::getFavorites(long long userId) {
    return mapData(client()->getAll(als::UserFavorite.path,
                                    {eq("user_id", userId), {"sort", "sort_order"}}),
                   toFavorite);
}

FavoriteDto RestApiService::addFavorite(long long userId, long long menuItemId) {
    return mapOne(client()->create(als::UserFavorite.path, als::UserFavorite.type,
                                   {{"user_id", userId}, {"menu_item_id", menuItemId}}),
                  toFavorite);
}

void RestApiService::removeFavorite(long long favoriteId) {
    client()->remove(als::UserFavorite.path, std::to_string(favoriteId));
}

// ─── Seating ─────────────────────────────────────────────────────────────────

std::vector<SectionDto> RestApiService::getSections(long long restaurantId) {
    return mapData(client()->getAll(als::DiningSection.path,
                                    {eq("restaurant_id", restaurantId), {"sort", "sort_order"}}),
                   toSection);
}

SectionDto RestApiService::saveSection(const SectionDto& s) {
    Json attrs = {{"name", s.name}, {"sort_order", s.sort_order}, {"restaurant_id", s.restaurant_id}};
    Json doc = s.id > 0 ? client()->update(als::DiningSection.path, std::to_string(s.id),
                                           als::DiningSection.type, attrs)
                        : client()->create(als::DiningSection.path, als::DiningSection.type, attrs);
    return mapOne(doc, toSection);
}

void RestApiService::deleteSection(long long id) {
    client()->remove(als::DiningSection.path, std::to_string(id));
}

std::vector<TableDto> RestApiService::getTables(long long restaurantId) {
    return mapData(client()->getAll(als::DiningTable.path,
                                    {eq("restaurant_id", restaurantId), {"sort", "table_number"}}),
                   toTable);
}

TableDto RestApiService::saveTable(const TableDto& t) {
    Json attrs = {{"table_number", t.table_number},
                  {"seats", t.seats},
                  {"pos_x", t.pos_x},
                  {"pos_y", t.pos_y},
                  {"shape", t.shape.empty() ? Json(nullptr) : Json(t.shape)},
                  {"active", t.active},
                  {"section_id", t.section_id},
                  {"restaurant_id", t.restaurant_id}};
    Json doc = t.id > 0 ? client()->update(als::DiningTable.path, std::to_string(t.id),
                                           als::DiningTable.type, attrs)
                        : client()->create(als::DiningTable.path, als::DiningTable.type, attrs);
    return mapOne(doc, toTable);
}

void RestApiService::deleteTable(long long id) {
    client()->remove(als::DiningTable.path, std::to_string(id));
}

std::vector<ServerAssignmentDto> RestApiService::getAssignments(long long restaurantId,
                                                                 const std::string& shiftDate) {
    return mapData(client()->getAll(als::ServerAssignment.path,
                                    {eq("restaurant_id", restaurantId),
                                     api::ApiClient::filter("shift_date", shiftDate)}),
                   toAssignment);
}

ServerAssignmentDto RestApiService::saveAssignment(const ServerAssignmentDto& a) {
    // Exactly one of section_id / table_id is set; the database enforces it.
    Json attrs = {{"shift_date", a.shift_date},
                  {"user_id", a.user_id},
                  {"section_id", fk(a.section_id)},
                  {"table_id", fk(a.table_id)},
                  {"restaurant_id", a.restaurant_id}};
    Json doc = a.id > 0 ? client()->update(als::ServerAssignment.path, std::to_string(a.id),
                                           als::ServerAssignment.type, attrs)
                        : client()->create(als::ServerAssignment.path, als::ServerAssignment.type, attrs);
    return mapOne(doc, toAssignment);
}

void RestApiService::deleteAssignment(long long id) {
    client()->remove(als::ServerAssignment.path, std::to_string(id));
}

// ─── Users ───────────────────────────────────────────────────────────────────

std::vector<UserDto> RestApiService::getUsers(long long restaurantId) {
    return mapData(client()->getAll(als::AppUser.path,
                                    {eq("restaurant_id", restaurantId), {"sort", "username"}}),
                   toUser);
}

UserDto RestApiService::saveUser(const UserDto& u) {
    // password_hash is handled by the login step, not here.
    Json attrs = {{"username", u.username},
                  {"display_name", u.display_name},
                  {"role", u.role},
                  {"restaurant_id", u.restaurant_id},
                  {"email", u.email.empty() ? Json(nullptr) : Json(u.email)},
                  {"active", u.active}};
    Json doc = u.id > 0 ? client()->update(als::AppUser.path, std::to_string(u.id),
                                           als::AppUser.type, attrs)
                        : client()->create(als::AppUser.path, als::AppUser.type, attrs);
    return mapOne(doc, toUser);
}

std::optional<LoginRecordDto> RestApiService::getLoginRecord(long long restaurantId,
                                                              const std::string& username) {
    Json doc = client()->get(als::AppUser.path,
                             {eq("restaurant_id", restaurantId),
                              api::ApiClient::filter("username", username),
                              {"page[limit]", "1"}});
    const Json& d = api::dataOf(doc);
    if (!d.is_array() || d.empty()) return std::nullopt;
    LoginRecordDto rec;
    rec.user = toUser(d[0]);
    rec.password_hash = api::str(api::attrsOf(d[0]), "password_hash");
    return rec;
}

void RestApiService::setPasswordHash(long long userId, const std::string& hash) {
    client()->update(als::AppUser.path, std::to_string(userId), als::AppUser.type,
                     {{"password_hash", hash}});
}
