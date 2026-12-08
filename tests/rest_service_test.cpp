#include "services/RestApiService.h"

#include <cstdlib>
#include <fstream>
#include <iostream>

static int failures = 0;
#define CHECK(c) do { if (!(c)) { ++failures; std::cerr << "FAIL line " << __LINE__ << ": " #c "\n"; } } while (0)

int main(int argc, char** argv) {
    std::string host = argc > 1 ? argv[1] : "http://127.0.0.1:5699";
    setenv("ALS_AUTH_USER", "admin", 1);
    setenv("ALS_AUTH_PASS", "pw", 1);

    const char* cfgPath = "/tmp/rest_service_test_config.json";
    { std::ofstream f(cfgPath); f << "{\"api_base_url\": \"" << host << "/api\"}"; }
    auto cfg = std::make_shared<SiteConfig>(cfgPath);
    RestApiService svc(cfg);
    IApiService& s = svc;

    // Seating
    SectionDto sec; sec.name = "Window"; sec.sort_order = 1; sec.restaurant_id = 1;
    sec = s.saveSection(sec);
    CHECK(sec.id > 0);
    TableDto t; t.table_number = 4; t.seats = 4; t.shape = ""; t.section_id = sec.id; t.restaurant_id = 1;
    t = s.saveTable(t);
    CHECK(t.id > 0 && t.seats == 4 && t.shape.empty() && t.section_id == sec.id);
    t.seats = 6; t = s.saveTable(t);
    CHECK(s.getTables(1).size() == 1 && s.getTables(1)[0].seats == 6);

    UserDto u; u.username = "srv"; u.role = "Server"; u.restaurant_id = 1;
    u = s.saveUser(u);
    ServerAssignmentDto a; a.shift_date = "2026-12-08"; a.user_id = u.id; a.section_id = sec.id; a.restaurant_id = 1;
    a = s.saveAssignment(a);
    CHECK(a.id > 0 && a.table_id == 0 && a.section_id == sec.id);
    CHECK(s.getAssignments(1, "2026-12-08").size() == 1);
    CHECK(s.getAssignments(1, "2026-12-09").empty());

    // Menu, popularity, favorites
    CategoryDto cat; (void)cat;
    MenuItemDto m1; m1.name = "Pad Thai"; m1.price = 12.5; m1.category_id = 7;
    MenuItemDto m2; m2.name = "Spring Roll"; m2.price = 6; m2.category_id = 7;
    m1 = s.saveMenuItem(m1); m2 = s.saveMenuItem(m2);
    CHECK(m1.id > 0 && m1.image_url.empty() && m1.available);
    m2.image_url = "/img/roll.jpg"; m2 = s.saveMenuItem(m2);
    CHECK(s.getMenuItem(m2.id).image_url == "/img/roll.jpg");
    CHECK(s.getMenuItemsByCategory(7).size() == 2);

    FavoriteDto fav = s.addFavorite(u.id, m1.id);
    CHECK(fav.id > 0 && s.getFavorites(u.id).size() == 1);
    s.removeFavorite(fav.id);
    CHECK(s.getFavorites(u.id).empty());

    // One-call order creation; mock derives total like the ALS rule would
    NewOrderDto n; n.restaurant_id = 1; n.table_id = t.id; n.table_number = 4;
    n.server_id = u.id; n.guest_count = 2;
    n.lines = {{m1.id, 2, 1, "no peanuts"}, {m2.id, 1, 0, ""}};
    OrderDto o = s.createOrder(n);
    CHECK(o.id > 0);
    CHECK(o.order_type == "Dine-In" && o.payment_status == "Unpaid" && o.status == "Pending");
    CHECK(o.table_id == t.id && o.server_id == u.id && o.guest_count == 2);
    CHECK(o.total == 31.0);
    auto lines = s.getOrderItems(o.id);
    CHECK(lines.size() == 2);
    CHECK(lines[0].menu_item_name == "Pad Thai" && lines[0].seat_number == 1);
    CHECK(lines[1].seat_number == 0);

    CHECK(s.getOpenOrderForTable(t.id).id == o.id);
    s.updatePaymentStatus(o.id, "Paid");
    CHECK(s.getOrder(o.id).payment_status == "Paid");
    s.updateOrderStatus(o.id, "Served");
    CHECK(s.getOpenOrderForTable(t.id).id == 0);
    CHECK(s.getOrdersByType(1, "Dine-In", true).empty());
    CHECK(s.getOrdersByType(1, "Dine-In", false).size() == 1);

    // Takeout through the legacy signature
    OrderDto take = s.createOrder(1LL, 0, "Sam", "");
    CHECK(take.order_type == "Takeout" && take.table_id == 0);
    s.addOrderItem(take.id, m1.id, 1, "");
    CHECK(s.getOrder(take.id).total == 12.5);
    s.cancelOrder(take.id);
    CHECK(s.getOrder(take.id).status == "Cancelled");
    CHECK(s.getActiveOrders(1).empty());

    s.deleteAssignment(a.id);
    CHECK(s.getAssignments(1, "2026-12-08").empty());

    std::cout << (failures ? "FAILED\n" : "ALL PASSED\n");
    return failures ? 1 : 0;
}
