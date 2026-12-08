# SQL Files -- PostgreSQL for ApiLogicServer

These SQL files set up a PostgreSQL database for use with [ApiLogicServer](https://apilogicserver.github.io/Docs/), which auto-generates a JSON:API REST backend from the schema. The POS application connects to this API in **Enterprise (ALS) mode**.

## Files

| File | Description |
|------|-------------|
| `schema.sql` | Creates all tables, indexes, and default config rows (fresh installs) |
| `../database/patches/NNN_*.sql` | Numbered, idempotent upgrades for existing installs; must produce the same shape as `schema.sql` |
| `seed_thai.sql` | Seed data for **Siam Garden** (Thai restaurant) |
| `seed_chinese.sql` | Seed data for **Golden Dragon** (Chinese restaurant) |
| `seed_sandwich.sql` | Seed data for **The Crafted Bite** (sandwich shop) |

## Schema

```
restaurant
├── category          (menu sections, sorted per restaurant)
│   └── menu_item     (dishes with price and availability)
├── orders            (customer orders with status tracking)
│   └── order_item    (line items referencing menu_item)
├── app_user          (operators: Admin, Manager, Server, Counter, Kitchen)
│   ├── user_favorite     (pinned dishes per user)
│   └── server_assignment (server to a section or one table, per shift date)
├── dining_section    (Window, Center, Counter, Patio)
│   └── dining_table  (table number, seats, floor position)
└── site_config       (key-value store for POS settings)
```

## Quick Start

### 1. Create the database

```bash
createdb restaurant_pos
```

### 2. Run the schema

```bash
psql -d restaurant_pos -f schema.sql
```

### 3. Seed a restaurant

Pick one seed file to populate the database:

```bash
psql -d restaurant_pos -f seed_thai.sql       # Siam Garden
psql -d restaurant_pos -f seed_chinese.sql    # Golden Dragon
psql -d restaurant_pos -f seed_sandwich.sql   # The Crafted Bite
```

Each seed file is safe to re-run -- it uses `TRUNCATE CASCADE` to clear existing data first.

### 4. Generate the ApiLogicServer project

```bash
als create --project-name=restaurant_pos \
    --db-url=postgresql://user:password@localhost/restaurant_pos
```

### 5. Start ApiLogicServer

```bash
cd restaurant_pos
python api_logic_server_run.py
```

The API will be available at `http://localhost:5656/api` by default.

### 6. Point the POS app at the API

```bash
DATA_SOURCE_TYPE=ALS ./restaurant_pos --docroot . --http-listen 0.0.0.0:8080
```

Or set the values in `data/site-config.json`:

```json
{
  "data_source_type": "ALS",
  "api_base_url": "http://localhost:5656/api"
}
```

## pgAdmin Usage

All files are compatible with pgAdmin's Query Tool:

1. Open pgAdmin and connect to your server
2. Select your database
3. Open **Tools > Query Tool**
4. Paste the contents of `schema.sql` and click **Execute (F5)**
5. Paste a seed file and execute

## Tables

| Table | Purpose | Key Columns |
|-------|---------|-------------|
| `restaurant` | Restaurant profiles | `name`, `cuisine_type`, `description` |
| `category` | Menu sections per restaurant | `name`, `sort_order`, FK `restaurant_id` |
| `menu_item` | Individual dishes | `name`, `price`, `available`, `image_url`, `times_ordered` (derived by ALS), FK `category_id` |
| `orders` | Customer orders | `order_type`, `source`, `status`, `payment_status`, `total`, `guest_count`, FK `table_id`, FK `server_id`, FK `restaurant_id` |
| `order_item` | Line items on an order | `quantity`, `unit_price`, `seat_number`, FK `order_id`, FK `menu_item_id` |
| `app_user` | POS operator accounts | `username`, `role`, `password_hash`, `active`, FK `restaurant_id` |
| `dining_section` | Seating sections | `name`, `sort_order`, FK `restaurant_id` |
| `dining_table` | Tables and counter stools | `table_number`, `seats`, `pos_x`, `pos_y`, FK `section_id` |
| `server_assignment` | Who covers what, per shift date | `shift_date`, FK `user_id`, FK `section_id` or `table_id` |
| `user_favorite` | Per-user pinned dishes | FK `user_id`, FK `menu_item_id` |
| `site_config` | Key-value POS settings | `config_key`, `config_value` |

## Seed Data Summary

Each seed file creates one restaurant with:
- 5 menu categories
- 15-20 menu items with prices
- 5 users (Manager, Front Desk, Kitchen, and two Servers)
- 4 dining sections (Window, Center, Counter, Patio) and 20 tables with 58 seats, plus today's server assignments
- 3 sample orders in various statuses (Pending, In Progress, Ready)

| Seed File | Restaurant | Cuisine | Example Items |
|-----------|-----------|---------|---------------|
| `seed_thai.sql` | Siam Garden | Thai | Pad Thai, Green Curry, Tom Yum |
| `seed_chinese.sql` | Golden Dragon | Chinese | Kung Pao Chicken, Dim Sum, Fried Rice |
| `seed_sandwich.sql` | The Crafted Bite | American | Club Sandwich, Caesar Salad, Fries |
