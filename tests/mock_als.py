#!/usr/bin/env python3
"""Minimal ApiLogicServer stand-in for ApiClient tests (JWT login, paging, writes)."""
import json, sys
from http.server import BaseHTTPRequestHandler, HTTPServer

TOKENS = {"tok-1"}
ITEMS = [{"type": "MenuItem", "id": str(i),
          "attributes": {"name": f"Dish {i}", "price": "9.50" if i % 2 else 9.5,
                         "image_url": None, "available": i != 3}} for i in range(1, 251)]
STATE = {"logins": 0, "expire_next": False}
# Generic in-memory store for the CamelCase resources RestApiService uses.
STORE = {}
NEXT = {}
FK_PARENT = {"menu_item": ("MenuItem", "menu_item_id")}



class H(BaseHTTPRequestHandler):
    def log_message(self, *a):
        pass

    def send(self, code, obj=None):
        body = json.dumps(obj if obj is not None else {}).encode()
        self.send_response(code)
        self.send_header("Content-Type", "application/vnd.api+json")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def body(self):
        n = int(self.headers.get("Content-Length") or 0)
        return json.loads(self.rfile.read(n) or b"{}")

    def authed(self):
        if STATE["expire_next"]:
            STATE["expire_next"] = False
            TOKENS.clear()
        tok = (self.headers.get("Authorization") or "").replace("Bearer ", "")
        return tok in TOKENS

    def do_POST(self):
        if self.path == "/api/auth/login":
            b = self.body()
            if b.get("username") == "admin" and b.get("password") == "pw":
                STATE["logins"] += 1
                tok = f"tok-{STATE['logins']}"
                TOKENS.add(tok)
                return self.send(200, {"access_token": tok})
            return self.send(401, {"message": "bad credentials"})
        if self.path == "/__expire":
            STATE["expire_next"] = True
            return self.send(200)
        if self.path == "/__logins":
            return self.send(200, {"logins": STATE["logins"]})
        if not self.authed():
            return self.send(401, {"message": "unauthorized"})
        if self.path.startswith("/api/orders/"):
            d = self.body()["data"]
            if "table_number" not in d["attributes"]:
                return self.send(400, {"errors": [{"title": "Missing Parent", "detail": "restaurant_id required"}]})
            return self.send(201, {"data": {"type": "orders", "id": "77", "attributes": d["attributes"]}})
        r = self.generic()
        if r:
            coll, _ = r
            d = self.body()["data"]
            NEXT[coll] = NEXT.get(coll, 0) + 1
            attrs = dict(d["attributes"])
            if coll == "Order":
                attrs.setdefault("total", 0)
            if coll == "OrderItem":
                mi = next((x for x in STORE.get("MenuItem", []) if x["id"] == str(attrs["menu_item_id"])), None)
                attrs["unit_price"] = mi["attributes"]["price"] if mi else 0
                order = next(x for x in STORE["Order"] if x["id"] == str(attrs["order_id"]))
                order["attributes"]["total"] = float(order["attributes"].get("total") or 0) + float(attrs["unit_price"]) * attrs["quantity"]
            res = {"type": d["type"], "id": str(NEXT[coll]), "attributes": attrs}
            STORE.setdefault(coll, []).append(res)
            return self.send(201, {"data": res})
        self.send(404)

    def generic(self):
        parts = [p for p in self.path.split("?")[0].split("/") if p]
        if len(parts) >= 2 and parts[0] == "api" and parts[1][0].isupper():
            return parts[1], parts[2] if len(parts) > 2 else None
        return None

    def do_GET(self):
        if not self.authed():
            return self.send(401, {"message": "unauthorized"})
        from urllib.parse import urlparse, parse_qs
        u = urlparse(self.path)
        q = parse_qs(u.query)
        if u.path == "/api/menu_item/":
            off = int(q.get("page[offset]", ["0"])[0])
            lim = int(q.get("page[limit]", ["10"])[0])
            return self.send(200, {"data": ITEMS[off:off + lim]})
        r = self.generic()
        if r:
            coll, rid = r
            rows = STORE.get(coll, [])
            if rid:
                row = next((x for x in rows if x["id"] == rid), None)
                return self.send(200 if row else 404, {"data": row} if row else {})
            for k, v in q.items():
                if k.startswith("filter["):
                    f = k[7:-1]
                    rows = [x for x in rows if str(x["attributes"].get(f)) == v[0]]
            if "sort" in q:
                key = q["sort"][0]
                rev = key.startswith("-")
                key = key.lstrip("-")
                rows = sorted(rows, key=lambda x: int(x["id"]) if key == "id" else (x["attributes"].get(key) is None, x["attributes"].get(key)), reverse=rev)
            off = int(q.get("page[offset]", ["0"])[0])
            lim = int(q.get("page[limit]", ["1000"])[0])
            doc = {"data": rows[off:off + lim]}
            inc = q.get("include", [""])[0]
            if inc == "menu_item":
                doc["included"] = [x for x in STORE.get("MenuItem", [])]
            return self.send(200, doc)
        self.send(404)

    def do_PATCH(self):
        if not self.authed():
            return self.send(401, {"message": "unauthorized"})
        d = self.body()["data"]
        r = self.generic()
        if r:
            coll, rid = r
            row = next((x for x in STORE.get(coll, []) if x["id"] == rid), None)
            if not row:
                return self.send(404)
            row["attributes"].update(d["attributes"])
            return self.send(200, {"data": row})
        self.send(200, {"data": d})

    def do_DELETE(self):
        if not self.authed():
            return self.send(401, {"message": "unauthorized"})
        r = self.generic()
        if r:
            coll, rid = r
            STORE[coll] = [x for x in STORE.get(coll, []) if x["id"] != rid]
        self.send(204)


HTTPServer(("127.0.0.1", int(sys.argv[1])), H).serve_forever()
