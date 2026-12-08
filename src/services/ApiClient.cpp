#include "ApiClient.h"

#include <curl/curl.h>

#include <cmath>
#include <mutex>

namespace api {

namespace {

const Json kEmptyObject = Json::object();

size_t writeCb(char* p, size_t size, size_t n, void* user) {
    static_cast<std::string*>(user)->append(p, size * n);
    return size * n;
}

void ensureCurlInit() {
    static std::once_flag once;
    std::call_once(once, [] { curl_global_init(CURL_GLOBAL_DEFAULT); });
}

std::string escape(CURL* curl, const std::string& s) {
    char* e = curl_easy_escape(curl, s.c_str(), static_cast<int>(s.size()));
    std::string out = e ? e : s;
    curl_free(e);
    return out;
}

struct RawResponse {
    long status = 0;
    std::string body;
};

RawResponse perform(const std::string& method, const std::string& url,
                    const std::string& body, const std::string& bearer, long timeout) {
    CURL* curl = curl_easy_init();
    if (!curl) throw ApiError(0, "curl init failed");

    RawResponse r;
    curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, "Accept: application/vnd.api+json");
    headers = curl_slist_append(headers, "Content-Type: application/vnd.api+json");
    if (!bearer.empty())
        headers = curl_slist_append(headers, ("Authorization: Bearer " + bearer).c_str());

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeCb);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &r.body);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, timeout);
    curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, method.c_str());
    if (!body.empty()) {
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.c_str());
        curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, static_cast<long>(body.size()));
    }

    CURLcode rc = curl_easy_perform(curl);
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &r.status);
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);

    if (rc != CURLE_OK)
        throw ApiError(0, std::string("ALS unreachable: ") + curl_easy_strerror(rc));
    return r;
}

Json parseBody(const std::string& raw) {
    if (raw.empty()) return Json::object();
    Json j = Json::parse(raw, nullptr, /*allow_exceptions*/ false);
    return j.is_discarded() ? Json::object() : j;
}

// ALS error bodies seen in practice: {"errors":[{"title","detail"}]} (JSON:API),
// {"msg":"Missing Authorization Header"} (JWT layer) and a bare string
// ("Wrong username or password" from /auth/login).
std::string errorText(const Json& body, long status) {
    std::string msg;
    if (body.is_string()) msg = body.get<std::string>();
    if (body.is_object()) {
        if (body.contains("errors") && body["errors"].is_array() && !body["errors"].empty()) {
            const Json& e = body["errors"][0];
            msg = str(e, "detail");
            if (msg.empty()) msg = str(e, "title");
        }
        if (msg.empty()) msg = str(body, "msg");
        if (msg.empty()) msg = str(body, "message");
    }
    if (msg.empty()) msg = "request failed";
    return "HTTP " + std::to_string(status) + ": " + msg;
}

}  // namespace

ApiClient::ApiClient(ApiConfig config) : config_(std::move(config)) {
    while (!config_.baseUrl.empty() && config_.baseUrl.back() == '/') config_.baseUrl.pop_back();
    ensureCurlInit();
}

std::string ApiClient::token() const {
    std::lock_guard<std::mutex> lock(tokenMutex_);
    return token_;
}

void ApiClient::setToken(std::string t) {
    std::lock_guard<std::mutex> lock(tokenMutex_);
    token_ = std::move(t);
}

void ApiClient::login() {
    if (config_.username.empty()) return;
    Json creds = {{"username", config_.username}, {"password", config_.password}};
    RawResponse r = perform("POST", config_.baseUrl + "/auth/login", creds.dump(), "",
                            config_.timeoutSeconds);
    Json body = parseBody(r.body);
    if (r.status >= 400) throw ApiError(r.status, "login failed - " + errorText(body, r.status));
    std::string t = str(body, "access_token");
    if (t.empty()) throw ApiError(r.status, "login failed - no access_token in response");
    setToken(t);
}

std::string ApiClient::buildUrl(const std::string& path, const Query& query) const {
    std::string url = config_.baseUrl;
    if (path.empty() || path.front() != '/') url += '/';
    url += path;
    if (query.empty()) return url;

    CURL* curl = curl_easy_init();
    url += url.find('?') == std::string::npos ? '?' : '&';
    Json filters = Json::array();
    bool first = true;
    auto add = [&](const std::string& k, const std::string& v) {
        if (!first) url += '&';
        first = false;
        url += escape(curl, k) + "=" + escape(curl, v);
    };
    for (const auto& kv : query) {
        if (kv.first.rfind("filter[", 0) == 0 && kv.first.back() == ']') {
            filters.push_back({{"name", kv.first.substr(7, kv.first.size() - 8)},
                               {"op", "eq"},
                               {"val", kv.second}});
        } else {
            add(kv.first, kv.second.is_string() ? kv.second.get<std::string>() : kv.second.dump());
        }
    }
    if (!filters.empty()) add("filter", filters.dump());
    curl_easy_cleanup(curl);
    return url;
}

Json ApiClient::request(const std::string& method, const std::string& path,
                        const Query& query, const std::string& body, bool retryOn401) {
    if (!config_.username.empty() && token().empty()) login();

    RawResponse r = perform(method, buildUrl(path, query), body, token(), config_.timeoutSeconds);

    if (r.status == 401 && retryOn401 && !config_.username.empty()) {
        login();
        return request(method, path, query, body, false);
    }
    Json parsed = parseBody(r.body);
    if (r.status >= 400) throw ApiError(r.status, errorText(parsed, r.status));
    return parsed;
}

Json ApiClient::get(const std::string& path, const Query& query) {
    return request("GET", path, query, "", true);
}

Json ApiClient::getAll(const std::string& path, Query query, int pageSize) {
    Json all = Json::array();
    Json lastDoc = Json::object();
    for (int offset = 0;; offset += pageSize) {
        Query q = query;
        q.emplace_back("page[offset]", std::to_string(offset));
        q.emplace_back("page[limit]", std::to_string(pageSize));
        lastDoc = get(path, q);
        const Json& d = lastDoc.contains("data") ? lastDoc["data"] : kEmptyObject;
        if (!d.is_array()) break;
        for (const auto& item : d) all.push_back(item);
        if (static_cast<int>(d.size()) < pageSize) break;
    }
    lastDoc["data"] = all;
    return lastDoc;
}

Json ApiClient::create(const std::string& path, const std::string& type, const Json& attributes) {
    Json doc = {{"data", {{"type", type}, {"attributes", attributes}}}};
    return request("POST", path, {}, doc.dump(), true);
}

Json ApiClient::update(const std::string& path, const std::string& id,
                       const std::string& type, const Json& attributes) {
    Json doc = {{"data", {{"type", type}, {"id", id}, {"attributes", attributes}}}};
    std::string p = path;
    if (p.empty() || p.back() != '/') p += '/';
    return request("PATCH", p + id + "/", {}, doc.dump(), true);
}

void ApiClient::remove(const std::string& path, const std::string& id) {
    std::string p = path;
    if (p.empty() || p.back() != '/') p += '/';
    request("DELETE", p + id + "/", {}, "", true);
}

std::pair<std::string, Json> ApiClient::filter(const std::string& field, Json value) {
    return {"filter[" + field + "]", std::move(value)};
}

// ─── Null-safe readers ───────────────────────────────────────────────────────

namespace {
const Json* field(const Json& obj, const std::string& key) {
    if (!obj.is_object()) return nullptr;
    auto it = obj.find(key);
    if (it == obj.end() || it->is_null()) return nullptr;
    return &*it;
}
}  // namespace

std::string str(const Json& obj, const std::string& key, const std::string& def) {
    const Json* v = field(obj, key);
    if (!v) return def;
    if (v->is_string()) return v->get<std::string>();
    if (v->is_number() || v->is_boolean()) return v->dump();
    return def;
}

double dbl(const Json& obj, const std::string& key, double def) {
    const Json* v = field(obj, key);
    if (!v) return def;
    if (v->is_number()) return v->get<double>();
    if (v->is_string()) {
        try { return std::stod(v->get<std::string>()); } catch (...) { return def; }
    }
    return def;
}

long long num(const Json& obj, const std::string& key, long long def) {
    const Json* v = field(obj, key);
    if (!v) return def;
    if (v->is_number_integer()) return v->get<long long>();
    if (v->is_number() || v->is_string()) return static_cast<long long>(std::llround(dbl(obj, key, static_cast<double>(def))));
    return def;
}

bool flag(const Json& obj, const std::string& key, bool def) {
    const Json* v = field(obj, key);
    if (!v) return def;
    if (v->is_boolean()) return v->get<bool>();
    if (v->is_number()) return v->get<double>() != 0.0;
    if (v->is_string()) {
        std::string s = v->get<std::string>();
        return s == "true" || s == "1" || s == "t";
    }
    return def;
}

long long idOf(const Json& resource) { return num(resource, "id", 0); }

const Json& attrsOf(const Json& resource) {
    const Json* a = field(resource, "attributes");
    return a ? *a : kEmptyObject;
}

const Json& dataOf(const Json& document) {
    static const Json none = Json();
    const Json* d = field(document, "data");
    return d ? *d : none;
}

}  // namespace api
