-- Lab 7.3 reference answers. Each query starts with a "-- Q<n>" line; check.py runs them in order.

-- Q1: paid pre-orders (picked up or not) and cups, per store, for the week.
SELECT store_id, COUNT(*) AS orders, SUM(cups) AS cups
FROM orders
WHERE status IN ('picked_up', 'no_show')
GROUP BY store_id
ORDER BY store_id;

-- Q2: pre-orders as a share of ALL orders picked up 7:00-8:30 (slots starting 07:00 to 08:15), per store.
SELECT o.store_id,
       COUNT(*) AS preorders,
       p.total AS all_orders,
       ROUND(100.0 * COUNT(*) / p.total, 1) AS share_pct
FROM orders o
JOIN (SELECT store_id, SUM(orders_7_830) AS total FROM pos_daily GROUP BY store_id) p
  ON p.store_id = o.store_id
WHERE o.status IN ('picked_up', 'no_show')
  AND o.slot_start BETWEEN '07:00' AND '08:15'
GROUP BY o.store_id
ORDER BY o.store_id;

-- Q3: no-show rate among paid pre-orders, per store.
SELECT store_id,
       SUM(status = 'no_show') AS no_shows,
       COUNT(*) AS paid,
       ROUND(100.0 * SUM(status = 'no_show') / COUNT(*), 1) AS no_show_pct
FROM orders
WHERE status IN ('picked_up', 'no_show')
GROUP BY store_id
ORDER BY store_id;

-- Q4: when do the slots fill up? Earliest and latest time of day a slot became full, and on how many days.
SELECT store_id, start_time,
       COUNT(full_at) AS days_full,
       MIN(substr(full_at, 12, 5)) AS earliest,
       MAX(substr(full_at, 12, 5)) AS latest
FROM slots
WHERE full_at IS NOT NULL
GROUP BY store_id, start_time
ORDER BY store_id, start_time;

-- Q5: seconds from "shown to the barista" to "on the shelf", slots 07:00-08:15, per store.
SELECT store_id,
       COUNT(*) AS orders,
       ROUND(AVG((julianday(shelved_at) - julianday(shown_at)) * 86400)) AS avg_s,
       SUM((julianday(shelved_at) - julianday(shown_at)) * 86400 > 300) AS over_5_min,
       ROUND(100.0 * SUM((julianday(shelved_at) - julianday(shown_at)) * 86400 > 300) / COUNT(*), 1) AS over_pct
FROM orders
WHERE shelved_at IS NOT NULL
  AND slot_start BETWEEN '07:00' AND '08:15'
GROUP BY store_id
ORDER BY store_id;
