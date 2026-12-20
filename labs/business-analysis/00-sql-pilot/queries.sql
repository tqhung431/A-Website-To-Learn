-- Lab 7.3: write one query under each "-- Q<n>" line, then run `make` to check them.
-- The columns must come out in the order given, and rows sorted as asked.
-- Paid pre-orders are the ones with status 'picked_up' or 'no_show'.

-- Q1: per store_id: orders, cups — paid pre-orders for the whole week. Sort by store_id.
SELECT 'TODO';

-- Q2: per store_id: preorders, all_orders, share_pct — paid pre-orders for slots 07:00-08:15
--     as a percentage (1 decimal) of all orders 7:00-8:30 in pos_daily. Sort by store_id.
SELECT 'TODO';

-- Q3: per store_id: no_shows, paid, no_show_pct (1 decimal). Sort by store_id.
SELECT 'TODO';

-- Q4: per store_id, start_time of slots that became full: days_full, earliest, latest
--     (earliest/latest = time of day as 'HH:MM' from full_at). Sort by store_id, start_time.
SELECT 'TODO';

-- Q5: per store_id, slots 07:00-08:15, orders that reached the shelf: orders, avg_s (seconds from
--     shown_at to shelved_at, rounded), over_5_min (count > 300 s), over_pct (1 decimal). Sort by store_id.
SELECT 'TODO';
