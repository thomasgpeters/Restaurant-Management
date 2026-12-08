-- ============================================================================
-- Restaurant POS System - PostgreSQL Schema
-- Requires: PostgreSQL 9.5+ (uses ON CONFLICT)
-- ============================================================================
--
-- Fresh installs use this file. Existing installs apply database/patches/NNN_*.sql instead;
-- the two must always produce the same shape.
--
-- Usage with psql:
--   psql -d <dbname> -f schema.sql
--
-- Usage with pgAdmin:
--   Open Query Tool → paste this file → click Execute (F5)
--
-- After schema creation, seed with ONE of:
--   psql -d <dbname> -f seed_thai.sql
--   psql -d <dbname> -f seed_chinese.sql
--   psql -d <dbname> -f seed_sandwich.sql
--
-- Then point ApiLogicServer:
--   als create --project-name=restaurant_pos --db-url=postgresql://user:pw@host/dbname
--
-- ============================================================================

BEGIN;

-- ── Uncomment the block below to DROP and re-create all tables ──────────
-- DROP TABLE IF EXISTS user_favorite CASCADE;
-- DROP TABLE IF EXISTS server_assignment CASCADE;
-- DROP TABLE IF EXISTS order_item CASCADE;
-- DROP TABLE IF EXISTS orders CASCADE;
-- DROP TABLE IF EXISTS dining_table CASCADE;
-- DROP TABLE IF EXISTS dining_section CASCADE;
-- DROP TABLE IF EXISTS menu_item CASCADE;
-- DROP TABLE IF EXISTS category CASCADE;
-- DROP TABLE IF EXISTS app_user CASCADE;
-- DROP TABLE IF EXISTS site_config CASCADE;
-- DROP TABLE IF EXISTS restaurant CASCADE;

-- Restaurant
CREATE TABLE IF NOT EXISTS restaurant (
    id              SERIAL PRIMARY KEY,
    name            VARCHAR(200)  NOT NULL,
    cuisine_type    VARCHAR(100)  NOT NULL,
    description     TEXT          NOT NULL DEFAULT ''
);

-- Users (POS operators). Roles: Admin, Manager, Server, Counter, Kitchen
-- (legacy "Front Desk" stays valid until the login screen ships).
-- password_hash is bcrypt; NULL means the user cannot sign in yet.
CREATE TABLE IF NOT EXISTS app_user (
    id              SERIAL PRIMARY KEY,
    username        VARCHAR(100)  NOT NULL UNIQUE,
    display_name    VARCHAR(200)  NOT NULL DEFAULT '',
    role            VARCHAR(50)   NOT NULL DEFAULT 'Front Desk',
    restaurant_id   INTEGER       NOT NULL REFERENCES restaurant(id) ON DELETE CASCADE,
    password_hash   VARCHAR(100),
    email           VARCHAR(200),
    active          BOOLEAN       NOT NULL DEFAULT TRUE
);
CREATE INDEX IF NOT EXISTS idx_app_user_restaurant ON app_user(restaurant_id);
CREATE INDEX IF NOT EXISTS idx_app_user_role ON app_user(restaurant_id, role);

-- Category (menu sections, ordered per restaurant)
CREATE TABLE IF NOT EXISTS category (
    id              SERIAL PRIMARY KEY,
    name            VARCHAR(200)  NOT NULL,
    sort_order      INTEGER       NOT NULL DEFAULT 0,
    restaurant_id   INTEGER       NOT NULL REFERENCES restaurant(id) ON DELETE CASCADE
);
CREATE INDEX IF NOT EXISTS idx_category_restaurant ON category(restaurant_id, sort_order);

-- MenuItem. times_ordered is derived by ALS (sum of order_item.quantity); clients never write it.
CREATE TABLE IF NOT EXISTS menu_item (
    id              SERIAL PRIMARY KEY,
    name            VARCHAR(200)  NOT NULL,
    description     TEXT          NOT NULL DEFAULT '',
    price           NUMERIC(10,2) NOT NULL DEFAULT 0.00,
    available       BOOLEAN       NOT NULL DEFAULT TRUE,
    category_id     INTEGER       NOT NULL REFERENCES category(id) ON DELETE CASCADE,
    image_url       VARCHAR(500),
    times_ordered   INTEGER       NOT NULL DEFAULT 0
);
CREATE INDEX IF NOT EXISTS idx_menu_item_category ON menu_item(category_id);
CREATE INDEX IF NOT EXISTS idx_menu_item_popularity ON menu_item(category_id, times_ordered DESC);

-- Dining sections (Window, Center, Counter, Patio, ...)
CREATE TABLE IF NOT EXISTS dining_section (
    id              SERIAL PRIMARY KEY,
    name            VARCHAR(100)  NOT NULL,
    sort_order      INTEGER       NOT NULL DEFAULT 0,
    restaurant_id   INTEGER       NOT NULL REFERENCES restaurant(id) ON DELETE CASCADE
);
CREATE UNIQUE INDEX IF NOT EXISTS uq_dining_section_name ON dining_section(restaurant_id, name);

-- Dining tables (the counter is a section whose "tables" are stools)
CREATE TABLE IF NOT EXISTS dining_table (
    id              SERIAL PRIMARY KEY,
    table_number    INTEGER       NOT NULL,
    seats           INTEGER       NOT NULL DEFAULT 2,
    pos_x           INTEGER       NOT NULL DEFAULT 0,
    pos_y           INTEGER       NOT NULL DEFAULT 0,
    shape           VARCHAR(20),
    active          BOOLEAN       NOT NULL DEFAULT TRUE,
    section_id      INTEGER       NOT NULL REFERENCES dining_section(id) ON DELETE RESTRICT,
    restaurant_id   INTEGER       NOT NULL REFERENCES restaurant(id) ON DELETE CASCADE,
    CONSTRAINT chk_dining_table_seats CHECK (seats >= 1)
);
CREATE UNIQUE INDEX IF NOT EXISTS uq_dining_table_number ON dining_table(restaurant_id, table_number);
CREATE INDEX IF NOT EXISTS idx_dining_table_section ON dining_table(section_id);

-- Server assignment: a whole section OR one table, per shift date.
-- A table-level row overrides the section-level row for that table.
CREATE TABLE IF NOT EXISTS server_assignment (
    id              SERIAL PRIMARY KEY,
    shift_date      DATE          NOT NULL DEFAULT CURRENT_DATE,
    user_id         INTEGER       NOT NULL REFERENCES app_user(id) ON DELETE CASCADE,
    section_id      INTEGER       REFERENCES dining_section(id) ON DELETE CASCADE,
    table_id        INTEGER       REFERENCES dining_table(id) ON DELETE CASCADE,
    restaurant_id   INTEGER       NOT NULL REFERENCES restaurant(id) ON DELETE CASCADE,
    CONSTRAINT chk_server_assignment_target CHECK ((section_id IS NULL) <> (table_id IS NULL))
);
CREATE INDEX IF NOT EXISTS idx_server_assignment_shift ON server_assignment(restaurant_id, shift_date);
CREATE INDEX IF NOT EXISTS idx_server_assignment_user ON server_assignment(user_id, shift_date);
CREATE UNIQUE INDEX IF NOT EXISTS uq_server_assignment_table
    ON server_assignment(table_id, shift_date) WHERE table_id IS NOT NULL;

-- Orders (table name "orders" avoids the SQL reserved word "order").
-- order_type: Dine-In | Takeout | Online | Partner.  source: POS | Web | Grubhub | ...
-- payment_status (Unpaid | Paid | Refunded) is separate from the fulfillment status.
CREATE TABLE IF NOT EXISTS orders (
    id              SERIAL PRIMARY KEY,
    table_number    INTEGER       NOT NULL DEFAULT 0,
    status          VARCHAR(50)   NOT NULL DEFAULT 'Pending',
    customer_name   VARCHAR(200)  NOT NULL DEFAULT '',
    notes           TEXT          NOT NULL DEFAULT '',
    created_at      TIMESTAMP     NOT NULL DEFAULT NOW(),
    updated_at      TIMESTAMP     NOT NULL DEFAULT NOW(),
    total           NUMERIC(10,2) NOT NULL DEFAULT 0.00,
    restaurant_id   INTEGER       NOT NULL REFERENCES restaurant(id) ON DELETE CASCADE,
    order_type      VARCHAR(20),
    source          VARCHAR(30),
    payment_status  VARCHAR(20),
    guest_count     INTEGER       NOT NULL DEFAULT 0,
    table_id        INTEGER       REFERENCES dining_table(id) ON DELETE SET NULL,
    server_id       INTEGER       REFERENCES app_user(id) ON DELETE SET NULL,
    seated_at       TIMESTAMP,
    ready_at        TIMESTAMP,
    completed_at    TIMESTAMP
);
CREATE INDEX IF NOT EXISTS idx_orders_restaurant_status ON orders(restaurant_id, status);
CREATE INDEX IF NOT EXISTS idx_orders_type_status ON orders(restaurant_id, order_type, status);
CREATE INDEX IF NOT EXISTS idx_orders_open_table ON orders(table_id)
    WHERE table_id IS NOT NULL AND status NOT IN ('Served', 'Completed', 'Cancelled');

-- OrderItem (line items on an order); seat_number supports split checks later
CREATE TABLE IF NOT EXISTS order_item (
    id                    SERIAL PRIMARY KEY,
    quantity              INTEGER       NOT NULL DEFAULT 1,
    unit_price            NUMERIC(10,2) NOT NULL DEFAULT 0.00,
    special_instructions  TEXT          NOT NULL DEFAULT '',
    order_id              INTEGER       NOT NULL REFERENCES orders(id) ON DELETE CASCADE,
    menu_item_id          INTEGER       NOT NULL REFERENCES menu_item(id) ON DELETE RESTRICT,
    seat_number           INTEGER,
    CONSTRAINT chk_order_item_seat CHECK (seat_number IS NULL OR seat_number >= 1)
);
CREATE INDEX IF NOT EXISTS idx_order_item_order ON order_item(order_id);

-- Per-user pinned favorites for the order screen
CREATE TABLE IF NOT EXISTS user_favorite (
    id              SERIAL PRIMARY KEY,
    sort_order      INTEGER       NOT NULL DEFAULT 0,
    user_id         INTEGER       NOT NULL REFERENCES app_user(id) ON DELETE CASCADE,
    menu_item_id    INTEGER       NOT NULL REFERENCES menu_item(id) ON DELETE CASCADE
);
CREATE UNIQUE INDEX IF NOT EXISTS uq_user_favorite ON user_favorite(user_id, menu_item_id);

-- Site configuration (key-value store for POS settings)
CREATE TABLE IF NOT EXISTS site_config (
    id              SERIAL PRIMARY KEY,
    config_key      VARCHAR(100)  NOT NULL UNIQUE,
    config_value    TEXT          NOT NULL DEFAULT ''
);

-- Default site config entries (safe to re-run)
INSERT INTO site_config (config_key, config_value) VALUES
    ('store_name',    ''),
    ('store_logo',    ''),
    ('api_base_url',  'http://localhost:5656/api')
ON CONFLICT (config_key) DO NOTHING;

COMMIT;
