# TODO — Restaurant Management

Working plan for the current feature. Long-lived rules live in `CLAUDE.md`.
Legend: `[ ]` not started · `[~]` in progress · `[x]` done · `[-]` dropped

Owner decisions so far (2026-12-08):
- Paid is a payment state, separate from the fulfillment status.
- Dish photos start as a plain `image_url` column (Imagery-ECM storage later).
- Floor plan is arranged by form first; drag-and-drop comes after the basics.
- Seat numbers are stored on order lines now; split checks come later.

---

## Phase 1 — Foundation: roles, seating, order model, menu images  (IN PROGRESS)

Branch `claude/seating-orders-foundation-01SFTD4G`.

- [x] Plan written here; `CLAUDE.md` refreshed (real stack, conventions, schema workflow)
- [x] Schema patches 001-004 (+ `sql/schema.sql` in sync, seating seed in all three seed files)
  - [x] 001 seating: dining_section, dining_table (seats, floor position), server_assignment (section or table, per shift date)
  - [x] 002 orders: order_type, source, payment_status, table_id, server_id, guest_count, ready/completed timestamps
  - [x] 003 menu: image_url, times_ordered, user_favorite; order_item.seat_number
  - [x] 004 app_user: password_hash, email, active
  - [x] Verified on PostgreSQL 16: patches re-run cleanly on a legacy install, fresh and upgraded shapes match, seeds load twice, constraints reject bad rows
- [x] ALS rule specs in `docs/logic/` (one open order per table, status transitions, times_ordered, order total, server covers table, derived fields)
- [ ] Operator: apply patches 001-004, rebuild ALS, implement the rule specs (LogicBank) and a status-vocabulary patch with the kitchen board
- [x] DTOs and `IApiService` for sections, tables, assignments, favorites, users, one-call order entry (new methods default to "needs the ALS data source" so local SQLite mode builds unchanged)
- [x] `ApiClient` with JWT auth and null-safe JSON reads; `RestApiService` rebuilt on it (`tests/live_als_test.cpp` passes against a real ALS generated from `sql/schema.sql`, with and without JWT; see CLAUDE.md)
  - [x] ALS resource names confirmed on a live ALS: class names (`/api/MenuItem/`); the old code's `/api/menu_item/` was wrong
  - [ ] Operator: if your ALS runs on psycopg 3 (Python 3.13 default), switch `SQLALCHEMY_DATABASE_URI` in `config/config.py` to `postgresql+psycopg2://`; psycopg 3 rejects date filters
  - Note: clients no longer send `total` or `unit_price`; until the ALS rules from `docs/logic/` exist, new order lines have unit price 0 and totals stay 0
- [x] Login with password (bcrypt) and role privileges; roles: Admin, Manager, Server, Counter, Kitchen
  - [x] `src/auth/` (Roles, AuthService, BcryptUtil), login screen, role routing, per-session lockout; demo users in all seeds
  - [x] Tested: bcrypt both ways against Python's bcrypt, login flow against a live ALS, every role in Chromium
  - [ ] Manager screen to add users and set or reset passwords (`AuthService::setPassword` is ready)
  - [ ] ALS exposes `password_hash` to any signed-in API user. Hide that column for non-admin roles in ALS security (or serve login from an ALS endpoint) before real use
- [ ] Manager setup screens: sections, tables, shift assignments, menu CRUD with photos

## Phase 2 — Order-taker experience (fast)

- [ ] Large photo tile grid; top sellers first from `times_ordered`; one tap adds a dish
- [ ] Per-user pinned favorites (`user_favorite`)
- [ ] Press-and-hold for size and notes
- [ ] Floor plan: table tiles by section, seats, elapsed time, "My tables" filter, seat a party
- [ ] Order type picker: dine-in (table), takeout; one create call with all items
- [ ] Menu cached per session; dashboard counts via server-side filters

## Phase 3 — Kitchen board and live updates

- [ ] Kitchen ticket board: oldest first, wait-time colors, table/section/server/guest count, dine-in vs takeout
- [ ] Server-wide order event hub using Wt server push (Smitty's DataBus is per-session)
- [ ] Toast and sound on new order; assigned server notified when a ticket is Ready

## Phase 4 — Online queue

- [ ] Public storefront (separate Wt entry point) using the payment gateway registry
- [ ] Online orders enter the queue as Queued with a source badge and notification
- [ ] Statuses visible end to end: Queued, Preparing, Ready, Picked Up / Served, Completed; Paid is separate

## Phase 5 — Imagery CRM, payments, delivery partners

- [ ] `payment` table (one order, many payments: split tender, tips, refunds); `orders.payment_status` becomes derived from it
- [ ] Customer and payment provider seam (embedded default, Imagery CRM by configuration), after reading Imagery-CRM
- [ ] Payment gateway registry (cash first, then Stripe)
- [ ] Partner adapter interface with a mock, then Grubhub

## Open questions

- Remove local SQLite mode, or keep it isolated? (default: keep until ALS mode covers everything)
- Imagery-CRM attached read-only to confirm its customer and payment API?
- Trailing popularity window (30 days) instead of a lifetime counter?

## Review

(filled in when a phase completes)
