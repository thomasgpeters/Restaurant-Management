#include "services/ApiClient.h"

#include <curl/curl.h>

#include <cstdlib>
#include <iostream>

using namespace api;

static int failures = 0;
#define CHECK(c) do { if (!(c)) { ++failures; std::cerr << "FAIL line " << __LINE__ << ": " #c "\n"; } } while (0)

static void poke(const std::string& url, std::string* out = nullptr) {
    CURL* c = curl_easy_init();
    std::string buf;
    curl_easy_setopt(c, CURLOPT_URL, url.c_str());
    curl_easy_setopt(c, CURLOPT_POSTFIELDS, "{}");
    curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, +[](char* p, size_t s, size_t n, void* u) {
        static_cast<std::string*>(u)->append(p, s * n); return s * n; });
    curl_easy_setopt(c, CURLOPT_WRITEDATA, &buf);
    curl_easy_perform(c);
    curl_easy_cleanup(c);
    if (out) *out = buf;
}

int main(int argc, char** argv) {
    std::string host = argc > 1 ? argv[1] : "http://127.0.0.1:5699";

    // Anonymous client against a protected server -> 401 ApiError
    {
        ApiClient anon({host + "/api"});
        try { anon.get("menu_item/"); CHECK(false); }
        catch (const ApiError& e) { CHECK(e.status == 401); }
    }

    // Bad credentials surface as a login error
    {
        ApiConfig bad{host + "/api/", "admin", "nope"};
        ApiClient c(bad);
        try { c.get("menu_item/"); CHECK(false); }
        catch (const ApiError& e) { CHECK(std::string(e.what()).find("login failed") == 0); }
    }

    ApiConfig cfg{host + "/api/", "admin", "pw"};  // trailing slash must be tolerated
    ApiClient c(cfg);

    // Paging follows to the end: 250 items with page size 100
    Json all = c.getAll("menu_item/");
    CHECK(dataOf(all).is_array());
    CHECK(dataOf(all).size() == 250);

    // Null-safe readers
    const Json& first = dataOf(all)[0];
    CHECK(idOf(first) == 1);
    CHECK(str(attrsOf(first), "image_url") == "");
    CHECK(str(attrsOf(first), "image_url", "none") == "none");
    CHECK(dbl(attrsOf(first), "price") == 9.5);                  // numeric string
    CHECK(dbl(attrsOf(dataOf(all)[1]), "price") == 9.5);         // real number
    CHECK(flag(attrsOf(dataOf(all)[2]), "available") == false);
    CHECK(num(attrsOf(first), "missing", 42) == 42);
    CHECK(str(Json(), "x", "d") == "d");

    // Write paths
    Json made = c.create("orders/", "orders", {{"table_number", 5}});
    CHECK(idOf(dataOf(made)) == 77);
    c.update("orders/", "77", "orders", {{"status", "Preparing"}});
    c.remove("orders/", "77");

    // JSON:API error extraction
    try { c.create("orders/", "orders", {{"notes", "x"}}); CHECK(false); }
    catch (const ApiError& e) {
        CHECK(e.status == 400);
        CHECK(std::string(e.what()).find("restaurant_id required") != std::string::npos);
    }

    // Token expiry: server drops tokens, client re-logins once and succeeds
    std::string before, after;
    poke(host + "/__logins", &before);
    poke(host + "/__expire");
    Json again = c.get("menu_item/", {{"page[limit]", "1"}});
    CHECK(dataOf(again).size() == 1);
    poke(host + "/__logins", &after);
    CHECK(before != after);

    // Unreachable server
    ApiClient dead({"http://127.0.0.1:1/api", "", "", 2});
    try { dead.get("x/"); CHECK(false); }
    catch (const ApiError& e) { CHECK(e.status == 0); }

    std::cout << (failures ? "FAILED\n" : "ALL PASSED\n");
    return failures ? 1 : 0;
}
