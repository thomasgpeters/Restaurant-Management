#pragma once

#include <nlohmann/json.hpp>

#include <mutex>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

// ─── JSON:API client for the ApiLogicServer middleware ───────────────────────
// No Wt dependency. One shared instance serves every session: each request
// uses its own curl handle, and only the JWT is shared (guarded by a mutex).

namespace api {

using Json = nlohmann::json;
// Query entries are (name, value). Entries named "filter[field]" are sent as one
// typed ALS filter list (filter=[{"name":..,"op":"eq","val":..}]): ALS casts the
// plain filter[field]=1 form to VARCHAR and Postgres then rejects it on integer
// columns. Pass numbers as numbers and strings as strings.
using Query = std::vector<std::pair<std::string, Json>>;

struct ApiError : std::runtime_error {
    long status;  // HTTP status, 0 when the server could not be reached
    ApiError(long s, const std::string& msg) : std::runtime_error(msg), status(s) {}
};

struct ApiConfig {
    std::string baseUrl = "http://localhost:5656/api";
    std::string username;  // empty: no login, requests are sent anonymously
    std::string password;
    long timeoutSeconds = 10;
};

class ApiClient {
public:
    explicit ApiClient(ApiConfig config);

    // Returns the parsed response body. Throws ApiError on transport failure
    // or any HTTP status >= 400. A 401 triggers one re-login and retry.
    Json get(const std::string& path, const Query& query = {});

    // Collection fetch that follows page[offset]/page[limit] until exhausted.
    Json getAll(const std::string& path, Query query = {}, int pageSize = 100);

    // JSON:API write helpers: wrap attributes as {"data":{type,attributes}}.
    Json create(const std::string& path, const std::string& type, const Json& attributes);
    Json update(const std::string& path, const std::string& id,
                const std::string& type, const Json& attributes);
    void remove(const std::string& path, const std::string& id);

    // Equality filter on one field; combined with the others using AND.
    static std::pair<std::string, Json> filter(const std::string& field, Json value);

    // Explicit login; called lazily when credentials are configured.
    void login();

private:
    Json request(const std::string& method, const std::string& path,
                 const Query& query, const std::string& body, bool retryOn401);
    std::string buildUrl(const std::string& path, const Query& query) const;
    std::string token() const;
    void setToken(std::string t);

    ApiConfig config_;
    mutable std::mutex tokenMutex_;
    std::string token_;
};

// ─── Null-safe JSON:API readers ──────────────────────────────────────────────
// ALS returns null for empty columns and sometimes numbers as strings.
// These never throw and fall back to the given default.

std::string str(const Json& obj, const std::string& key, const std::string& def = "");
long long   num(const Json& obj, const std::string& key, long long def = 0);
double      dbl(const Json& obj, const std::string& key, double def = 0.0);
bool        flag(const Json& obj, const std::string& key, bool def = false);

// Resource-level helpers: id is a string (or number) in JSON:API.
long long   idOf(const Json& resource);
const Json& attrsOf(const Json& resource);  // {} when missing
const Json& dataOf(const Json& document);   // [] / {} / null as returned

}  // namespace api
