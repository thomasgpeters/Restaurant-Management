# CLAUDE.md — Restaurant Management

Guidance for Claude when working in this repository. Read at session start.
Conventions follow `thomasgpeters/Smitty-Services` (the reference app for C++/Wt design here).

## 1. Project snapshot

A restaurant POS and management web app: order entry, kitchen board, table seating, and manager tools.
Planned: online ordering, Imagery CRM / payments, and delivery-partner (Grubhub) integration.

- **Language:** C++17
- **UI framework:** Wt 4.x (libwt + libwthttp), server-side widgets, Bootstrap-style theming through CSS custom properties
- **Build:** CMake 3.16+, libcurl, Boost (filesystem, thread), SQLite3 (local mode only)
- **Backend:** ApiLogicServer (JSON:API), default `http://localhost:5656/api`
- **Database:** PostgreSQL behind ALS
- **Active plan:** `tasks/TODO.md`

## 2. Build / run

```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release && make -j$(nproc)
DATA_SOURCE_TYPE=ALS ./restaurant_pos --docroot . --http-listen 0.0.0.0:8080
```

ALS credentials come from the environment only: `ALS_AUTH_USER` and `ALS_AUTH_PASS` (unset means anonymous).
Tests run against a live ALS, never a mock. Generate one from the schema in a scratch database:
`psql scratch -f sql/schema.sql -f sql/seed_thai.sql`, then
`ApiLogicServer create --project_name=als_test --db_url=postgresql://...` and run it on port 5656
(add `--auth-provider-type=sql` and `SECURITY_ENABLED=true SECURITY_PROVIDER=sql` for JWT; login is admin / p).
Then `cmake .. -DBUILD_TESTS=ON && make && ctest`; set `ALS_TEST_URL`, `ALS_AUTH_USER`, `ALS_AUTH_PASS` as needed.
The test creates and removes its own `zz-test` rows.

`DATA_SOURCE_TYPE=LOCAL` (default) uses embedded SQLite for development. Data source can also be set in
`data/site-config.json`. See `README.md` for the ALS setup steps.

## 3. Layout

```
src/main.cpp            entry point, data source selection
src/models/             Dto.h (plain DTOs), Models.h (Wt::Dbo, local mode only)
src/services/           IApiService, RestApiService (ALS), LocalApiService (SQLite), SiteConfig,
                        ApiClient (JSON:API + JWT, no Wt), AlsResources.h (resource names, one place)
src/auth/               Roles (role -> screens), AuthService (login, set password), BcryptUtil; no Wt.
                        Wt-free code lives in the pos_core library that the app and tests share
tests/                  live_als_test.cpp, auth_test.cpp (integration tests against a real ALS)
src/ui/                 RestaurantApp shell, routing, header, theme
src/widgets/            ManagerView, FrontDeskView, MobileFrontDeskView, KitchenView
resources/style.css     themes via CSS custom properties (data-theme)
sql/                    schema.sql + seed_*.sql  (fresh install)
database/patches/       numbered, idempotent upgrade patches
docs/logic/             ALS business-rule specs (one .prompt per rule)
model/app_model.yaml    ALS-generated; do not hand-edit
```

## 4. Architecture rules

- Views program against `IApiService` and plain DTOs; they never touch ORM or HTTP.
- Business rules (totals, status transitions, table state, popularity counters) belong in ALS, not in C++.
  The client sends facts; the server derives totals and state. Do not read-modify-write totals from the client.
- Pages are modular: one widget per role view; shared pieces (tile grid, ticket, floor plan) are their own classes.
- Theming: all colors come from CSS custom properties so light, dark, colorful and base themes can be switched
  by `data-theme`. No colors in C++.
- Prefer server-side filters over loading a full list and filtering in C++.

## 5. Roles

`Admin`, `Manager`, `Server` (dine-in, assigned tables), `Counter` (takeout, online queue), `Kitchen`.
The role is stored in `app_user.role`; the old value `Front Desk` is read as `Counter`.
Password login is on whenever the data source supports it (ALS): users sign in with username and password
(bcrypt in `app_user.password_hash`, checked in `AuthService`), land on the screen for their role
(`Roles.h`: Admin and Manager to manager tools, Server and Counter to order entry, Kitchen to the kitchen board),
and a session locks the form for 30 seconds after 5 failures. Local SQLite mode keeps the old role picker for
development only; it is not security. The seeds create demo users (`sia_`, `gol_`, `the_` + admin, manager,
frontdesk, kitchen, server, server2) that share the password `demo1234`; change them before real use.
Passwords travel through the Wt session, so run the app behind TLS.

## 6. Order model

- `order_type`: Dine-In, Takeout, Online, Partner. `source`: POS, Web, Grubhub, and so on.
- Fulfillment `status` (target): Queued, Preparing, Ready, Served or Picked Up, Completed, Cancelled.
  The current code still stores Pending and In Progress; they mean Queued and Preparing until the kitchen-board phase migrates them.
- `payment_status` is separate: Unpaid, Paid, Refunded. Payments will be their own table (one order, many payments), not part of orders.
- A table has at most one open dine-in order; table state is derived from its orders.

## 7. Schema change workflow (mandatory)

1. Add `database/patches/NNN_<short_description>.sql`: idempotent (`IF NOT EXISTS`, guarded `DO $$` blocks for
   constraints), wrapped in `BEGIN; ... COMMIT;`, a header comment saying why, and a commented `-- Rollback` section.
2. No string-literal `DEFAULT`s on new columns (they break ALS reflection). Use numeric, boolean, or function
   defaults, or no default and let an ALS rule set the value.
3. Update `sql/schema.sql` to match what the patches produce, and the seed files if they are affected.
4. Note in the commit message that an ALS rebuild is required. Never run psql or the ALS rebuild for the operator.
5. A new derived rule gets a spec in `docs/logic/<rule_name>.prompt`.

## 8. ALS and JSON:API pitfalls

- JSON:API attribute values can be null. Read them with a null-safe helper, never a bare typed accessor.
- ALS may require a parent as a `relationships` entry ("Missing Parent") or reject it (`'fk': 'fk'`).
  Try plain attributes first and add a relationship only when ALS demands it.
- Do not write derived fields (totals, `times_ordered`, table state) from the client.
- Send filters as the typed list `filter=[{"name":..,"op":"eq","val":..}]` (ApiClient does this). The plain
  `filter[col]=1` form is cast to VARCHAR on the psycopg 3 driver and fails on integer columns.
- An ALS database error can leave its session aborted ("current transaction is aborted") so every later request fails
  until ALS restarts. If everything suddenly returns 500, find the first error in the ALS log.
- ALS refuses to delete an order that still has lines: delete the `OrderItem` rows first.
- Error bodies come in three shapes (JSON:API `errors`, `{"msg"}`, a bare string); ApiClient handles all three.

## 9. Workflow

- Plan first for anything with 3+ steps: write it in `tasks/TODO.md` and get confirmation before coding.
- Feature branches: `claude/<topic>-<id>`. Only open a PR when asked. No force-push, no `--no-verify`.
- Commit messages: imperative, explain why. Keep changes to the smallest surface that does the job.
- Build after C++ changes; for UI changes test in a browser, or say plainly that it was not tested.
- After any correction from the owner, record a rule in `tasks/LESSONS.md` (create it on the first correction).
- No new Markdown docs unless asked; update `README.md`, `CLAUDE.md` and `tasks/TODO.md` instead.
