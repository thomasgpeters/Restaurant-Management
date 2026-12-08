-- 004_app_user_login.sql
-- Why: operators need real sign-in. Adds a bcrypt password hash, email, and an active flag to app_user.
-- The role vocabulary becomes Admin, Manager, Server, Counter, Kitchen; the legacy value "Front Desk"
-- stays valid until the login screen ships, so existing rows and the current app keep working.
-- password_hash stays NULL until an operator sets a password; a NULL hash cannot sign in.
-- ALS rebuild required after applying.

BEGIN;

ALTER TABLE app_user ADD COLUMN IF NOT EXISTS password_hash VARCHAR(100);
ALTER TABLE app_user ADD COLUMN IF NOT EXISTS email         VARCHAR(200);
ALTER TABLE app_user ADD COLUMN IF NOT EXISTS active        BOOLEAN NOT NULL DEFAULT TRUE;

CREATE INDEX IF NOT EXISTS idx_app_user_role ON app_user(restaurant_id, role);

COMMIT;

-- Rollback
-- BEGIN;
-- DROP INDEX IF EXISTS idx_app_user_role;
-- ALTER TABLE app_user DROP COLUMN IF EXISTS active, DROP COLUMN IF EXISTS email,
--     DROP COLUMN IF EXISTS password_hash;
-- COMMIT;
