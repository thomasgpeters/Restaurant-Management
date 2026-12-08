// Integration test against a running ApiLogicServer.
//   ALS_TEST_URL   API base (default http://localhost:5656/api)
//   ALS_AUTH_USER / ALS_AUTH_PASS  optional JWT login
// Creates its own rows (names start with "zz-test") and deletes them at the end.
// Run against a scratch database, not production.

#include "services/ApiClient.h"
#include "services/RestApiService.h"

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <vector>

static int failures = 0;
#define CHECK(c) do { if (!(c)) { ++failures; std::cerr << "FAIL line " << __LINE__ << ": " #c "\n"; } } while (0)

static std::string env(const char* k, const char* def = "") {
    const char* v = std::getenv(k);
    return v ? v : def;
}

static void readerChecks() {
    using api::Json;
    Json a = Json::parse(R"({"s":"x","n":null,"p":"9.50","q":3,"b":true,"t":"true"})");
    CHECK(api::str(a, "s") == "x");
    CHECK(api::str(a, "n", "d") == "d");
    CHECK(api::str(a, "missing") == "");
    CHECK(api::dbl(a, "p") == 9.5);
    CHECK(api::num(a, "q") == 3);
    CHECK(api::num(a, "n", 7) == 7);
    CHECK(api::flag(a, "b") && api::flag(a, "t"));
    CHECK(api::str(Json(), "x", "d") == "d");
}

// Rows to delete at the end, newest first, even when a step throws.
static std::vector<std::pair<std::string, long long>> created;
static void track(const char* path, long long id) { created.emplace_back(path, id); }

static int run();

int main() {
    int rc = 1;
    std::string url = env("ALS_TEST_URL", "http://localhost:5656/api");
    try {
        rc = run();
    } catch (const std::exception& e) {
        std::cerr << "EXCEPTION: " << e.what() << "\n";
    }
    api::ApiClient raw({url, env("ALS_AUTH_USER"), env("ALS_AUTH_PASS"), 10});
    for (auto it = created.rbegin(); it != created.rend(); ++it) {
        try { raw.remove(it->first, std::to_string(it->second)); } catch (...) {}
    }
    std::cout << (rc == 0 ? "ALL PASSED\n" : "FAILED\n");
    return rc;
}

static int run() {
    readerChecks();

    std::string url = env("ALS_TEST_URL", "http://localhost:5656/api");
    const char* cfgPath = "/tmp/live_als_test_config.json";
    { std::ofstream f(cfgPath); f << "{\"api_base_url\": \"" << url << "\"}"; }
    auto cfg = std::make_shared<SiteConfig>(cfgPath);
    RestApiService svc(cfg);
    IApiService& s = svc;

    auto restaurants = s.getRestaurants();
    if (restaurants.empty()) { std::cerr << "no restaurant in ALS; load a seed first\n"; return 2; }
    long long rid = restaurants[0].id;

    auto cats = s.getCategories(rid);
    CHECK(!cats.empty());
    auto menu = s.getMenuItemsByRestaurant(rid);
    CHECK(!menu.empty());
    api::ApiClient raw({url, env("ALS_AUTH_USER"), env("ALS_AUTH_PASS"), 10});
    auto paged = raw.getAll("MenuItem/", {}, 5);  // walks pages of 5
    CHECK(api::dataOf(paged).is_array() && api::dataOf(paged).size() >= menu.size());

    try { s.getRestaurant(999999); CHECK(false); }
    catch (const api::ApiError& e) { CHECK(e.status == 404); }

    SectionDto sec; sec.name = "zz-test Loft"; sec.sort_order = 99; sec.restaurant_id = rid;
    sec = s.saveSection(sec);
    track("DiningSection/", sec.id);
    CHECK(sec.id > 0);
    TableDto t; t.table_number = 9001; t.seats = 4; t.section_id = sec.id; t.restaurant_id = rid;
    t = s.saveTable(t);
    track("DiningTable/", t.id);
    CHECK(t.id > 0 && t.seats == 4 && t.shape.empty() && t.section_id == sec.id);
    t.seats = 6; s.saveTable(t);
    bool found = false;
    for (auto& x : s.getTables(rid)) if (x.id == t.id) found = (x.seats == 6);
    CHECK(found);

    UserDto u; u.username = "zz-test-server"; u.role = "Server"; u.display_name = "Test Server"; u.restaurant_id = rid;
    u = s.saveUser(u);
    track("AppUser/", u.id);
    CHECK(u.id > 0 && u.active);
    ServerAssignmentDto a; a.shift_date = "2031-01-02"; a.user_id = u.id; a.section_id = sec.id; a.restaurant_id = rid;
    a = s.saveAssignment(a);
    track("ServerAssignment/", a.id);
    CHECK(a.id > 0 && a.table_id == 0 && a.section_id == sec.id);
    CHECK(s.getAssignments(rid, "2031-01-02").size() == 1);
    CHECK(s.getAssignments(rid, "2031-01-03").empty());

    MenuItemDto m; m.name = "zz-test Dish"; m.price = 12.5; m.category_id = cats[0].id;
    m = s.saveMenuItem(m);
    track("MenuItem/", m.id);
    CHECK(m.id > 0 && m.image_url.empty() && m.price == 12.5);
    m.image_url = "/img/zz.jpg"; s.saveMenuItem(m);
    CHECK(s.getMenuItem(m.id).image_url == "/img/zz.jpg");
    FavoriteDto fav = s.addFavorite(u.id, m.id);
    track("UserFavorite/", fav.id);
    CHECK(fav.id > 0 && s.getFavorites(u.id).size() == 1);

    NewOrderDto n; n.restaurant_id = rid; n.table_id = t.id; n.table_number = 9001;
    n.server_id = u.id; n.guest_count = 2; n.notes = "quote \" and \\ slash";
    n.lines = {{m.id, 2, 1, "no peanuts"}, {m.id, 1, 0, ""}};
    OrderDto o = s.createOrder(n);
    track("Order/", o.id);
    CHECK(o.id > 0);
    CHECK(o.order_type == "Dine-In" && o.payment_status == "Unpaid" && o.status == "Pending");
    CHECK(o.table_id == t.id && o.server_id == u.id && o.guest_count == 2);
    CHECK(o.notes == n.notes);
    auto lines = s.getOrderItems(o.id);
    for (auto& l : lines) track("OrderItem/", l.id);  // ALS will not delete an order that still has lines
    CHECK(lines.size() == 2);
    if (lines.size() == 2) {
        CHECK(lines[0].menu_item_name == "zz-test Dish");
        CHECK(lines[0].seat_number == 1 && lines[1].seat_number == 0);
    }
    CHECK(s.getOpenOrderForTable(t.id).id == o.id);
    s.updatePaymentStatus(o.id, "Paid");
    CHECK(s.getOrder(o.id).payment_status == "Paid");
    s.updateOrderStatus(o.id, "Served");
    CHECK(s.getOpenOrderForTable(t.id).id == 0);

    OrderDto take = s.createOrder(rid, 0, "Sam", "");
    track("Order/", take.id);
    CHECK(take.order_type == "Takeout" && take.table_id == 0);
    s.cancelOrder(take.id);
    CHECK(s.getOrder(take.id).status == "Cancelled");

    return failures ? 1 : 0;
}
