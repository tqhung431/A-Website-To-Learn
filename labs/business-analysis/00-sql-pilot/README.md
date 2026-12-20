# Lab 7.3 — SQL on the pilot data (Business analysis)

One week of pre-order data from the two pilot stores of the Cà phê Mây case (week T5, 8–12 March
2027). Answer five questions with SQL; the lab page on the site explains each one.

- `pilot.sql` — schema and data. Load it in any SQLite tool: `sqlite3 pilot.db < pilot.sql`, DB Browser
  for SQLite, or an online SQLite playground. The site serves the same file as `ba/pilot-t5.sql`.
- `queries.sql` — write your queries here, one under each `-- Q<n>` line.
- `make` checks your queries (Python 3.11 or later, no packages); `make SOL=1` checks the reference
  answers in `solution/`.
- `make_data.py` generates `pilot.sql` with a fixed seed; the data is invented but shaped to match the case.
