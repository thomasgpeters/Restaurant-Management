-- ============================================================================
-- Seed Data: Siam Garden (Thai Restaurant)
-- Requires: schema.sql must be run first
-- ============================================================================
--
-- Usage with psql:
--   psql -d <dbname> -f seed_thai.sql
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
VALUES (1, 'Siam Garden', 'Thai', 'Authentic Thai cuisine with bold flavors');

-- ── Categories ──────────────────────────────────────────────────────────
INSERT INTO category (id, name, sort_order, restaurant_id) VALUES
    (1, 'Appetizers',         0, 1),
    (2, 'Curries',            1, 1),
    (3, 'Stir Fry & Noodles', 2, 1),
    (4, 'Drinks',             3, 1),
    (5, 'Espresso & Coffee',  4, 1);

-- ── Menu Items: Appetizers ──────────────────────────────────────────────
INSERT INTO menu_item (name, description, price, available, category_id) VALUES
    ('Spring Rolls',      'Crispy vegetable spring rolls with sweet chili sauce',      6.99, TRUE, 1),
    ('Satay Chicken',     'Grilled chicken skewers with peanut dipping sauce',         8.99, TRUE, 1),
    ('Tom Yum Soup',      'Spicy and sour soup with shrimp and mushrooms',             7.99, TRUE, 1),
    ('Fresh Rolls',       'Rice paper rolls with shrimp, herbs, and peanut sauce',     7.49, TRUE, 1),
    ('Fried Tofu',        'Golden crispy tofu with sweet chili dip',                   5.99, TRUE, 1);

-- ── Menu Items: Curries ─────────────────────────────────────────────────
INSERT INTO menu_item (name, description, price, available, category_id) VALUES
    ('Green Curry',       'Coconut green curry with bamboo shoots and basil',         13.99, TRUE, 2),
    ('Red Curry',         'Spicy red curry with bell peppers and Thai eggplant',      13.99, TRUE, 2),
    ('Massaman Curry',    'Rich peanut curry with potatoes and onions',               14.99, TRUE, 2),
    ('Panang Curry',      'Creamy panang curry with kaffir lime leaves',              14.49, TRUE, 2),
    ('Yellow Curry',      'Mild coconut curry with potatoes and carrots',             12.99, TRUE, 2);

-- ── Menu Items: Stir Fry & Noodles ──────────────────────────────────────
INSERT INTO menu_item (name, description, price, available, category_id) VALUES
    ('Pad Thai',           'Classic stir-fried rice noodles with shrimp and peanuts', 12.99, TRUE, 3),
    ('Pad See Ew',         'Wide rice noodles with Chinese broccoli and egg',         11.99, TRUE, 3),
    ('Drunken Noodles',    'Spicy wide noodles with basil and vegetables',            12.49, TRUE, 3),
    ('Pineapple Fried Rice','Fried rice with pineapple, cashews, and raisins',        11.99, TRUE, 3),
    ('Thai Basil Chicken', 'Stir-fried chicken with holy basil and chilies',          12.49, TRUE, 3);

-- ── Menu Items: Drinks ──────────────────────────────────────────────────
INSERT INTO menu_item (name, description, price, available, category_id) VALUES
    ('Thai Iced Tea',     'Sweetened black tea with condensed milk',                   3.99, TRUE, 4),
    ('Coconut Water',     'Fresh young coconut water',                                 3.49, TRUE, 4),
    ('Lemongrass Tea',    'Hot lemongrass and ginger tea',                             2.99, TRUE, 4),
    ('Mango Smoothie',    'Fresh mango blended with ice',                              4.99, TRUE, 4);

-- ── Menu Items: Espresso & Coffee ───────────────────────────────────────
INSERT INTO menu_item (name, description, price, available, category_id) VALUES
    ('Thai Coffee',       'Strong brewed coffee with sweetened condensed milk',         3.99, TRUE, 5),
    ('Espresso',          'Double shot of espresso',                                   2.99, TRUE, 5),
    ('Cappuccino',        'Espresso with steamed milk foam',                           4.49, TRUE, 5),
    ('Iced Latte',        'Espresso with cold milk over ice',                          4.49, TRUE, 5);

-- ── Default Users ───────────────────────────────────────────────────────
-- Demo users all share the password demo1234 (bcrypt hash below). Demo data only: change before real use.
INSERT INTO app_user (username, display_name, role, restaurant_id, password_hash) VALUES
    ('sia_admin',     'Siam Garden Admin',    'Admin',      1, '$2a$10$IDxywhAAOUZlz6xZyEg4KOy.SwBt246gzX9yNBeJrjlCKZiprJjsm'),
    ('sia_manager',   'Siam Garden Manager',    'Manager',    1, '$2a$10$IDxywhAAOUZlz6xZyEg4KOy.SwBt246gzX9yNBeJrjlCKZiprJjsm'),
    ('sia_frontdesk', 'Siam Garden Front Desk', 'Front Desk', 1, '$2a$10$IDxywhAAOUZlz6xZyEg4KOy.SwBt246gzX9yNBeJrjlCKZiprJjsm'),
    ('sia_kitchen',   'Siam Garden Kitchen',    'Kitchen',    1, '$2a$10$IDxywhAAOUZlz6xZyEg4KOy.SwBt246gzX9yNBeJrjlCKZiprJjsm');

-- ── Seating: sections, tables (number, seats), and today's server assignment ──
INSERT INTO app_user (username, display_name, role, restaurant_id, password_hash) VALUES
    ('sia_server',  'Siam Garden Server',   'Server', (SELECT MIN(id) FROM restaurant), '$2a$10$IDxywhAAOUZlz6xZyEg4KOy.SwBt246gzX9yNBeJrjlCKZiprJjsm'),
    ('sia_server2', 'Siam Garden Server 2', 'Server', (SELECT MIN(id) FROM restaurant), '$2a$10$IDxywhAAOUZlz6xZyEg4KOy.SwBt246gzX9yNBeJrjlCKZiprJjsm');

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
FROM dining_section s JOIN app_user u ON u.username = 'sia_server'
WHERE s.name IN ('Window', 'Center');

INSERT INTO server_assignment (shift_date, user_id, table_id, restaurant_id)
SELECT CURRENT_DATE, u.id, t.id, t.restaurant_id
FROM dining_table t JOIN app_user u ON u.username = 'sia_server2'
WHERE t.table_number = 4;

-- ── Sample Orders ───────────────────────────────────────────────────────
INSERT INTO orders (table_number, status, customer_name, notes, created_at, updated_at, total, restaurant_id) VALUES
    (1, 'Pending',     'Walk-In Guest', '',         NOW(), NOW(), 24.97, 1),
    (3, 'In Progress', 'Table 3',       'No spicy', NOW(), NOW(), 0.00,  1);

-- Order items for first order (1x Spring Rolls + 2x Satay Chicken)
INSERT INTO order_item (quantity, unit_price, special_instructions, order_id, menu_item_id)
SELECT 1, mi.price, '', o.id, mi.id
FROM orders o
INNER JOIN menu_item mi ON mi.name = 'Spring Rolls' AND mi.category_id = 1
WHERE o.table_number = 1 AND o.restaurant_id = 1
LIMIT 1;

INSERT INTO order_item (quantity, unit_price, special_instructions, order_id, menu_item_id)
SELECT 2, mi.price, '', o.id, mi.id
FROM orders o
INNER JOIN menu_item mi ON mi.name = 'Satay Chicken' AND mi.category_id = 1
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
