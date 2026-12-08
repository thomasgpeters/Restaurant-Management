-- 001_seating.sql
-- Why: the app only knows a bare table number. Dine-in service needs sections (Window, Center,
-- Counter, Patio), tables with seat counts and a floor position, and server assignments per shift.
-- ALS rebuild required after applying.

BEGIN;

CREATE TABLE IF NOT EXISTS dining_section (
    id              SERIAL PRIMARY KEY,
    name            VARCHAR(100)  NOT NULL,
    sort_order      INTEGER       NOT NULL DEFAULT 0,
    restaurant_id   INTEGER       NOT NULL REFERENCES restaurant(id) ON DELETE CASCADE
);
CREATE UNIQUE INDEX IF NOT EXISTS uq_dining_section_name ON dining_section(restaurant_id, name);

-- The counter is a section whose "tables" are stools.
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

-- A row assigns a server to a whole section OR to one table for a shift date.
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
-- One server per table per day; a section may have several servers.
CREATE UNIQUE INDEX IF NOT EXISTS uq_server_assignment_table
    ON server_assignment(table_id, shift_date) WHERE table_id IS NOT NULL;

COMMIT;

-- Rollback
-- BEGIN;
-- DROP TABLE IF EXISTS server_assignment;
-- DROP TABLE IF EXISTS dining_table;
-- DROP TABLE IF EXISTS dining_section;
-- COMMIT;
