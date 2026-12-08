// Authentication tests: bcrypt, roles, and the login flow against a live ALS.
// Environment as for live_als_test.cpp. Creates and removes its own "zz-test" users.

#include "auth/AuthService.h"
#include "auth/BcryptUtil.h"
#include "auth/Roles.h"
#include "services/ApiClient.h"
#include "services/RestApiService.h"

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>

static int failures = 0;
#define CHECK(c) do { if (!(c)) { ++failures; std::cerr << "FAIL line " << __LINE__ << ": " #c "\n"; } } while (0)

static std::string env(const char* k, const char* def = "") {
    const char* v = std::getenv(k);
    return v ? v : def;
}

static void bcryptChecks() {
    // Hashes made by the Python bcrypt package (an independent implementation)
    CHECK(BcryptUtil::checkPassword("demo1234", "$2a$10$IDxywhAAOUZlz6xZyEg4KOy.SwBt246gzX9yNBeJrjlCKZiprJjsm"));      // $2a$
    CHECK(BcryptUtil::checkPassword("p@ss w0rd!", "$2b$08$RXH8YlBHZN.KPIn4jtWOZOTgRXLiQasgksFN6co9jFeWQOBj2SDHy"));                                                        // $2b$
    CHECK(!BcryptUtil::checkPassword("demo12345", "$2a$10$IDxywhAAOUZlz6xZyEg4KOy.SwBt246gzX9yNBeJrjlCKZiprJjsm"));
    CHECK(!BcryptUtil::checkPassword("", "$2a$10$IDxywhAAOUZlz6xZyEg4KOy.SwBt246gzX9yNBeJrjlCKZiprJjsm"));
    CHECK(!BcryptUtil::checkPassword("x", ""));
    CHECK(!BcryptUtil::checkPassword("x", "not-a-hash"));

    std::string h = BcryptUtil::hashPassword("round trip", 6);
    CHECK(h.size() == 60 && h.rfind("$2a$06$", 0) == 0);
    CHECK(BcryptUtil::checkPassword("round trip", h));
    CHECK(!BcryptUtil::checkPassword("Round trip", h));
    CHECK(BcryptUtil::hashPassword("round trip", 6) != h);  // fresh salt each time
}

static void roleChecks() {
    CHECK(roleFromString("Front Desk") == Role::Counter);
    CHECK(roleFromString("Counter") == Role::Counter);
    CHECK(roleFromString("Server") == Role::Server);
    CHECK(roleFromString("Bogus") == Role::None);
    CHECK(roleFromString("") == Role::None);
    CHECK(roleName(Role::Kitchen) == "Kitchen" && roleName(Role::None).empty());

    CHECK(canAccess(Role::Admin, Area::UserAdmin) && canAccess(Role::Manager, Area::UserAdmin));
    CHECK(!canAccess(Role::Server, Area::ManagerTools) && !canAccess(Role::Counter, Area::UserAdmin));
    CHECK(canAccess(Role::Server, Area::OrderEntry) && canAccess(Role::Counter, Area::OrderEntry));
    CHECK(!canAccess(Role::Kitchen, Area::OrderEntry) && canAccess(Role::Kitchen, Area::KitchenBoard));
    CHECK(!canAccess(Role::Server, Area::KitchenBoard));
    CHECK(!canAccess(Role::None, Area::OrderEntry) && !canAccess(Role::None, Area::KitchenBoard));
    CHECK(homeArea(Role::Manager) == Area::ManagerTools && homeArea(Role::Kitchen) == Area::KitchenBoard);
    CHECK(homeArea(Role::Server) == Area::OrderEntry && homeArea(Role::Counter) == Area::OrderEntry);
}

int main() {
    bcryptChecks();
    roleChecks();

    std::string url = env("ALS_TEST_URL", "http://localhost:5656/api");
    const char* cfgPath = "/tmp/auth_test_config.json";
    { std::ofstream f(cfgPath); f << "{\"api_base_url\": \"" << url << "\"}"; }
    auto cfg = std::make_shared<SiteConfig>(cfgPath);
    RestApiService svc(cfg);
    AuthService auth(svc);
    api::ApiClient raw({url, env("ALS_AUTH_USER"), env("ALS_AUTH_PASS"), 10});
    std::vector<long long> users;
    int rc = 1;

    try {
        auto restaurants = svc.getRestaurants();
        if (restaurants.empty()) throw std::runtime_error("no restaurant in ALS");
        long long rid = restaurants[0].id;
        CHECK(svc.supportsLogin());

        auto make = [&](const std::string& name, const std::string& role, bool active) {
            UserDto u; u.username = name; u.display_name = name; u.role = role;
            u.restaurant_id = rid; u.active = active;
            u = svc.saveUser(u);
            users.push_back(u.id);
            return u;
        };

        UserDto srv = make("zz-test-server", "Server", true);
        UserDto off = make("zz-test-off", "Manager", false);
        UserDto odd = make("zz-test-odd", "Bogus", true);
        UserDto nopw = make("zz-test-nopw", "Kitchen", true);
        UserDto legacy = make("zz-test-legacy", "Front Desk", true);

        // Password policy
        try { auth.setPassword(srv.id, "short"); CHECK(false); }
        catch (const std::invalid_argument&) {}
        auth.setPassword(srv.id, "correct horse");
        auth.setPassword(off.id, "correct horse");
        auth.setPassword(odd.id, "correct horse");
        auth.setPassword(legacy.id, "correct horse");

        // The stored value is a bcrypt hash, not the password
        auto rec = svc.getLoginRecord(rid, "zz-test-server");
        CHECK(rec && rec->password_hash.size() == 60 && rec->password_hash != "correct horse");
        CHECK(rec && rec->user.id == srv.id && rec->user.role == "Server");

        auto ok = auth.login(rid, "zz-test-server", "correct horse");
        CHECK(ok.ok && ok.user.id == srv.id && ok.user.role == Role::Server && ok.user.restaurant_id == rid);
        CHECK(ok.message.empty());

        // Refusals all give the same message, so a caller learns nothing about which part was wrong
        auto badPw = auth.login(rid, "zz-test-server", "correct horsf");
        auto noUser = auth.login(rid, "zz-test-nobody", "correct horse");
        auto noHash = auth.login(rid, "zz-test-nopw", "anything");
        auto empty1 = auth.login(rid, "", "correct horse");
        auto empty2 = auth.login(rid, "zz-test-server", "");
        CHECK(!badPw.ok && !noUser.ok && !noHash.ok && !empty1.ok && !empty2.ok);
        CHECK(badPw.message == noUser.message && noUser.message == noHash.message && !badPw.message.empty());

        // Username is exact and scoped to the restaurant
        CHECK(!auth.login(rid, "ZZ-TEST-SERVER", "correct horse").ok);
        CHECK(!auth.login(rid + 1000, "zz-test-server", "correct horse").ok);

        // Right password, but the account is off or its role is unknown
        auto inactive = auth.login(rid, "zz-test-off", "correct horse");
        CHECK(!inactive.ok && inactive.message == "This account is turned off");
        auto badRole = auth.login(rid, "zz-test-odd", "correct horse");
        CHECK(!badRole.ok && badRole.message == "This account has no valid role");
        // A wrong password on an off account must not reveal that it is off
        CHECK(auth.login(rid, "zz-test-off", "wrong").message == badPw.message);

        // Legacy role value still signs in, as Counter
        auto leg = auth.login(rid, "zz-test-legacy", "correct horse");
        CHECK(leg.ok && leg.user.role == Role::Counter);

        // Changing the password locks out the old one
        auth.setPassword(srv.id, "brand new pass");
        CHECK(!auth.login(rid, "zz-test-server", "correct horse").ok);
        CHECK(auth.login(rid, "zz-test-server", "brand new pass").ok);

        rc = failures ? 1 : 0;
    } catch (const std::exception& e) {
        std::cerr << "EXCEPTION: " << e.what() << "\n";
    }

    for (auto it = users.rbegin(); it != users.rend(); ++it) {
        try { raw.remove("AppUser/", std::to_string(*it)); } catch (...) {}
    }
    std::cout << (rc == 0 ? "ALL PASSED\n" : "FAILED\n");
    return rc;
}
