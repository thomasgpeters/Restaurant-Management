-- ============================================================================
-- Seed Data: Golden Dragon (Chinese Restaurant)
-- Requires: schema.sql must be run first
-- ============================================================================
--
-- Usage with psql:
--   psql -d <dbname> -f seed_chinese.sql
--
-- Usage with pgAdmin:
--   Open Query Tool → paste this file → click Execute (F5)
--
-- Safe to re-run: uses TRUNCATE CASCADE to clear existing data first.
-- ============================================================================

BEGIN;

-- ── Clear any existing data (safe re-run) ───────────────────────────────
TRUNCATE TABLE user_favorite, server_assignment, order_item, orders, dining_table, dining_section,
               menu_item, category, app_user, restaurant RESTART IDENTITY CASCADE;

-- ── Restaurant ──────────────────────────────────────────────────────────
INSERT INTO restaurant (id, name, cuisine_type, description)
VALUES (1, 'Golden Dragon', 'Chinese', 'Traditional Chinese dishes from multiple regions');

-- ── Categories ──────────────────────────────────────────────────────────
INSERT INTO category (id, name, sort_order, restaurant_id) VALUES
    (1, 'Appetizers',        0, 1),
    (2, 'Main Courses',      1, 1),
    (3, 'Noodles & Rice',    2, 1),
    (4, 'Drinks',            3, 1),
    (5, 'Espresso & Coffee', 4, 1);

-- ── Menu Items: Appetizers ──────────────────────────────────────────────
INSERT INTO menu_item (name, description, price, available, category_id) VALUES
    ('Wonton Soup',       'Pork and shrimp wontons in clear broth',                    6.99, TRUE, 1),
    ('Egg Rolls',         'Crispy pork and vegetable egg rolls',                        5.99, TRUE, 1),
    ('Potstickers',       'Pan-fried pork dumplings with soy dipping sauce',           7.99, TRUE, 1),
    ('Hot & Sour Soup',   'Classic spicy and tangy soup with tofu and mushrooms',      6.49, TRUE, 1),
    ('Crab Rangoon',      'Fried wonton with cream cheese and crab filling',           7.49, TRUE, 1);

-- ── Menu Items: Main Courses ────────────────────────────────────────────
INSERT INTO menu_item (name, description, price, available, category_id) VALUES
    ('Kung Pao Chicken',   'Spicy diced chicken with peanuts and dried chilies',      13.99, TRUE, 2),
    ('Sweet & Sour Pork',  'Crispy pork in tangy sweet and sour sauce',               12.99, TRUE, 2),
    ('Beef & Broccoli',    'Tender beef and broccoli in savory brown sauce',           14.49, TRUE, 2),
    ('Mapo Tofu',          'Soft tofu in spicy Sichuan chili bean sauce',              11.99, TRUE, 2),
    ('General Tso Chicken','Crispy chicken in a sweet and mildly spicy sauce',         13.49, TRUE, 2),
    ('Mongolian Beef',     'Sliced beef with scallions in sweet soy sauce',            14.99, TRUE, 2);

-- ── Menu Items: Noodles & Rice ──────────────────────────────────────────
INSERT INTO menu_item (name, description, price, available, category_id) VALUES
    ('Lo Mein',            'Soft egg noodles with vegetables and choice of protein',   11.99, TRUE, 3),
    ('Chow Fun',           'Wide rice noodles stir-fried with beef and bean sprouts',  12.49, TRUE, 3),
    ('Yang Chow Fried Rice','Fried rice with shrimp, pork, and egg',                   10.99, TRUE, 3),
    ('Dan Dan Noodles',    'Spicy Sichuan noodles with ground pork and peanuts',       11.49, TRUE, 3);

-- ── Menu Items: Drinks ──────────────────────────────────────────────────
INSERT INTO menu_item (name, description, price, available, category_id) VALUES
    ('Jasmine Tea',       'Fragrant hot jasmine green tea',                             2.49, TRUE, 4),
    ('Chinese Iced Tea',  'Chilled chrysanthemum tea',                                  2.99, TRUE, 4),
    ('Lychee Juice',      'Sweet lychee fruit juice',                                   3.49, TRUE, 4),
    ('Plum Juice',        'Traditional sour plum drink',                                3.49, TRUE, 4);

-- ── Menu Items: Espresso & Coffee ───────────────────────────────────────
INSERT INTO menu_item (name, description, price, available, category_id) VALUES
    ('Yuan Yang',         'Hong Kong-style coffee and tea blend',                        3.99, TRUE, 5),
    ('Espresso',          'Double shot of espresso',                                     2.99, TRUE, 5),
    ('Mocha',             'Espresso with chocolate and steamed milk',                    4.99, TRUE, 5),
    ('Iced Americano',    'Espresso with cold water over ice',                           3.49, TRUE, 5);

-- ── Default Users ───────────────────────────────────────────────────────
-- Demo users all share the password demo1234 (bcrypt hash below). Demo data only: change before real use.
INSERT INTO app_user (username, display_name, role, restaurant_id, password_hash) VALUES
    ('gol_admin',     'Golden Dragon Admin',    'Admin',      1, '$2a$10$IDxywhAAOUZlz6xZyEg4KOy.SwBt246gzX9yNBeJrjlCKZiprJjsm'),
    ('gol_manager',   'Golden Dragon Manager',    'Manager',    1, '$2a$10$IDxywhAAOUZlz6xZyEg4KOy.SwBt246gzX9yNBeJrjlCKZiprJjsm'),
    ('gol_frontdesk', 'Golden Dragon Front Desk', 'Front Desk', 1, '$2a$10$IDxywhAAOUZlz6xZyEg4KOy.SwBt246gzX9yNBeJrjlCKZiprJjsm'),
    ('gol_kitchen',   'Golden Dragon Kitchen',    'Kitchen',    1, '$2a$10$IDxywhAAOUZlz6xZyEg4KOy.SwBt246gzX9yNBeJrjlCKZiprJjsm');

-- ── Seating: sections, tables (number, seats), and today's server assignment ──
INSERT INTO app_user (username, display_name, role, restaurant_id, password_hash) VALUES
    ('gol_server',  'Golden Dragon Server',   'Server', (SELECT MIN(id) FROM restaurant), '$2a$10$IDxywhAAOUZlz6xZyEg4KOy.SwBt246gzX9yNBeJrjlCKZiprJjsm'),
    ('gol_server2', 'Golden Dragon Server 2', 'Server', (SELECT MIN(id) FROM restaurant), '$2a$10$IDxywhAAOUZlz6xZyEg4KOy.SwBt246gzX9yNBeJrjlCKZiprJjsm');

INSERT INTO dining_section (name, sort_order, restaurant_id) VALUES
    ('Window', 1, (SELECT MIN(id) FROM restaurant)),
    ('Center', 2, (SELECT MIN(id) FROM restaurant)),
    ('Counter', 3, (SELECT MIN(id) FROM restaurant)),
    ('Patio', 4, (SELECT MIN(id) FROM restaurant));

-- Window 1-4 (2 seats), Center 5-10 (4 seats; 9-10 seat 6), Counter 11-16 (1-seat stools), Patio 17-20 (4 seats)
INSERT INTO dining_table (table_number, seats, pos_x, pos_y, section_id, restaurant_id)
SELECT t.n, t.seats, t.x, t.y, s.id, s.restaurant_id
FROM (VALUES
    (1, 2, 0, 0, 'Window'), (2, 2, 1, 0, 'Window'), (3, 2, 2, 0, 'Window'), (4, 2, 3, 0, 'Window'),
    (5, 4, 0, 2, 'Center'), (6, 4, 1, 2, 'Center'), (7, 4, 2, 2, 'Center'), (8, 4, 3, 2, 'Center'),
    (9, 6, 0, 3, 'Center'), (10, 6, 2, 3, 'Center'),
    (11, 1, 0, 5, 'Counter'), (12, 1, 1, 5, 'Counter'), (13, 1, 2, 5, 'Counter'),
    (14, 1, 3, 5, 'Counter'), (15, 1, 4, 5, 'Counter'), (16, 1, 5, 5, 'Counter'),
    (17, 4, 5, 0, 'Patio'), (18, 4, 6, 0, 'Patio'), (19, 4, 5, 2, 'Patio'), (20, 4, 6, 2, 'Patio')
) AS t(n, seats, x, y, section)
JOIN dining_section s ON s.name = t.section;

-- Server 1 covers the Window and Center sections today; table 4 is a one-table override for Server 2.
INSERT INTO server_assignment (shift_date, user_id, section_id, restaurant_id)
SELECT CURRENT_DATE, u.id, s.id, s.restaurant_id
FROM dining_section s JOIN app_user u ON u.username = 'gol_server'
WHERE s.name IN ('Window', 'Center');

INSERT INTO server_assignment (shift_date, user_id, table_id, restaurant_id)
SELECT CURRENT_DATE, u.id, t.id, t.restaurant_id
FROM dining_table t JOIN app_user u ON u.username = 'gol_server2'
WHERE t.table_number = 4;

-- ── Sample Orders ───────────────────────────────────────────────────────
INSERT INTO orders (table_number, status, customer_name, notes, created_at, updated_at, total, restaurant_id) VALUES
    (1, 'Pending',     'Walk-In Guest', '',         NOW(), NOW(), 18.97, 1),
    (3, 'In Progress', 'Table 3',       'No spicy', NOW(), NOW(), 0.00,  1);

-- Order items for first order (1x Wonton Soup + 2x Egg Rolls)
INSERT INTO order_item (quantity, unit_price, special_instructions, order_id, menu_item_id)
SELECT 1, mi.price, '', o.id, mi.id
FROM orders o
INNER JOIN menu_item mi ON mi.name = 'Wonton Soup' AND mi.category_id = 1
WHERE o.table_number = 1 AND o.restaurant_id = 1
LIMIT 1;

INSERT INTO order_item (quantity, unit_price, special_instructions, order_id, menu_item_id)
SELECT 2, mi.price, '', o.id, mi.id
FROM orders o
INNER JOIN menu_item mi ON mi.name = 'Egg Rolls' AND mi.category_id = 1
WHERE o.table_number = 1 AND o.restaurant_id = 1
LIMIT 1;

-- ── Sync sequences after explicit-id inserts ────────────────────────────
-- Uses pg_get_serial_sequence() for portability across PostgreSQL versions
SELECT setval(pg_get_serial_sequence('restaurant', 'id'), COALESCE((SELECT MAX(id) FROM restaurant), 1));
SELECT setval(pg_get_serial_sequence('category',   'id'), COALESCE((SELECT MAX(id) FROM category),   1));
SELECT setval(pg_get_serial_sequence('menu_item',  'id'), COALESCE((SELECT MAX(id) FROM menu_item),  1));
SELECT setval(pg_get_serial_sequence('orders',     'id'), COALESCE((SELECT MAX(id) FROM orders),     1));
SELECT setval(pg_get_serial_sequence('order_item', 'id'), COALESCE((SELECT MAX(id) FROM order_item), 1));
SELECT setval(pg_get_serial_sequence('app_user',   'id'), COALESCE((SELECT MAX(id) FROM app_user),   1));
SELECT setval(pg_get_serial_sequence('dining_section',    'id'), COALESCE((SELECT MAX(id) FROM dining_section),    1));
SELECT setval(pg_get_serial_sequence('dining_table',      'id'), COALESCE((SELECT MAX(id) FROM dining_table),      1));
SELECT setval(pg_get_serial_sequence('server_assignment', 'id'), COALESCE((SELECT MAX(id) FROM server_assignment), 1));

COMMIT;
