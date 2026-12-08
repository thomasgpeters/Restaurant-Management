-- 003_menu_images_favorites.sql
-- Why: the order screen shows large photo tiles with the most-ordered dishes first, and each order
-- taker can pin favorites. Photos start as a plain URL (Imagery-ECM storage can replace it later).
-- times_ordered is a derived counter owned by ALS (sum of order_item.quantity); clients never write it.
-- Order lines also get an optional seat number for later split checks.
-- ALS rebuild required after applying.

BEGIN;

ALTER TABLE menu_item  ADD COLUMN IF NOT EXISTS image_url     VARCHAR(500);
ALTER TABLE menu_item  ADD COLUMN IF NOT EXISTS times_ordered INTEGER NOT NULL DEFAULT 0;
ALTER TABLE order_item ADD COLUMN IF NOT EXISTS seat_number   INTEGER;

DO $$
BEGIN
    IF NOT EXISTS (SELECT 1 FROM pg_constraint WHERE conname = 'chk_order_item_seat') THEN
        ALTER TABLE order_item ADD CONSTRAINT chk_order_item_seat
            CHECK (seat_number IS NULL OR seat_number >= 1);
    END IF;
END $$;

CREATE TABLE IF NOT EXISTS user_favorite (
    id              SERIAL PRIMARY KEY,
    sort_order      INTEGER       NOT NULL DEFAULT 0,
    user_id         INTEGER       NOT NULL REFERENCES app_user(id) ON DELETE CASCADE,
    menu_item_id    INTEGER       NOT NULL REFERENCES menu_item(id) ON DELETE CASCADE
);
CREATE UNIQUE INDEX IF NOT EXISTS uq_user_favorite ON user_favorite(user_id, menu_item_id);

-- Seed the counter from existing order lines (same definition as the ALS rule; safe to re-run).
UPDATE menu_item m
   SET times_ordered = COALESCE((SELECT SUM(oi.quantity) FROM order_item oi WHERE oi.menu_item_id = m.id), 0);

CREATE INDEX IF NOT EXISTS idx_menu_item_popularity ON menu_item(category_id, times_ordered DESC);

COMMIT;

-- Rollback
-- BEGIN;
-- DROP TABLE IF EXISTS user_favorite;
-- DROP INDEX IF EXISTS idx_menu_item_popularity;
-- ALTER TABLE order_item DROP CONSTRAINT IF EXISTS chk_order_item_seat;
-- ALTER TABLE order_item DROP COLUMN IF EXISTS seat_number;
-- ALTER TABLE menu_item DROP COLUMN IF EXISTS times_ordered, DROP COLUMN IF EXISTS image_url;
-- COMMIT;
