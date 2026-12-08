-- 002_orders_type_payment_seating.sql
-- Why: orders must say how they arrive (dine-in, takeout, online, partner), where they came from,
-- whether they are paid (separate from the fulfillment status), which table and server they belong to,
-- and when each stage happened. Requires 001_seating.sql.
-- The fulfillment status vocabulary is NOT changed here; the current app still uses Pending / In Progress.
-- ALS rebuild required after applying.

BEGIN;

ALTER TABLE orders ADD COLUMN IF NOT EXISTS order_type     VARCHAR(20);
ALTER TABLE orders ADD COLUMN IF NOT EXISTS source         VARCHAR(30);
ALTER TABLE orders ADD COLUMN IF NOT EXISTS payment_status VARCHAR(20);
ALTER TABLE orders ADD COLUMN IF NOT EXISTS guest_count    INTEGER NOT NULL DEFAULT 0;
ALTER TABLE orders ADD COLUMN IF NOT EXISTS table_id       INTEGER REFERENCES dining_table(id) ON DELETE SET NULL;
ALTER TABLE orders ADD COLUMN IF NOT EXISTS server_id      INTEGER REFERENCES app_user(id) ON DELETE SET NULL;
ALTER TABLE orders ADD COLUMN IF NOT EXISTS seated_at      TIMESTAMP;
ALTER TABLE orders ADD COLUMN IF NOT EXISTS ready_at       TIMESTAMP;
ALTER TABLE orders ADD COLUMN IF NOT EXISTS completed_at   TIMESTAMP;

-- Backfill existing rows (safe to re-run: only touches rows not yet set).
UPDATE orders SET order_type = CASE WHEN table_number > 0 THEN 'Dine-In' ELSE 'Takeout' END
 WHERE order_type IS NULL;
UPDATE orders SET source = 'POS' WHERE source IS NULL;
-- The old app had no payments and counted Served orders as revenue, so Served is treated as paid.
UPDATE orders SET payment_status = CASE WHEN status = 'Served' THEN 'Paid' ELSE 'Unpaid' END
 WHERE payment_status IS NULL;

CREATE INDEX IF NOT EXISTS idx_orders_type_status ON orders(restaurant_id, order_type, status);
CREATE INDEX IF NOT EXISTS idx_orders_open_table ON orders(table_id)
    WHERE table_id IS NOT NULL AND status NOT IN ('Served', 'Completed', 'Cancelled');

COMMIT;

-- Rollback
-- BEGIN;
-- DROP INDEX IF EXISTS idx_orders_open_table;
-- DROP INDEX IF EXISTS idx_orders_type_status;
-- ALTER TABLE orders DROP COLUMN IF EXISTS completed_at, DROP COLUMN IF EXISTS ready_at,
--     DROP COLUMN IF EXISTS seated_at, DROP COLUMN IF EXISTS server_id, DROP COLUMN IF EXISTS table_id,
--     DROP COLUMN IF EXISTS guest_count, DROP COLUMN IF EXISTS payment_status,
--     DROP COLUMN IF EXISTS source, DROP COLUMN IF EXISTS order_type;
-- COMMIT;
