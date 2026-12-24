# Export orders for accounting

## Goal

Once a week, accounting downloads all orders that are not cancelled as a CSV file, opens it in Excel
(Vietnamese regional settings) and checks payments by hand.

`GET /orders.csv`, for any logged-in user, returns a file like this:

```
id;customer;status;total
1;Lan;paid;450000
```

- Separator `;`, lines ending in CRLF, UTF-8 with a BOM so Excel shows Vietnamese names correctly.
- Orders sorted by id. Totals are plain digits, in dong, so Excel can sum them.
- Customer names starting with `=`, `+`, `-`, `@`, tab or carriage return get a leading `'`, so Excel
  does not run them as formulas. The `'` is visible in the cell.

## Scope

Touch only `orders/` and `tests/`, apart from ticking the steps in this file.

- New: `orders/export.py` with `orders_csv(orders)`, which returns the file as a string; `tests/test_export.py`.
- Changed: `orders/web.py` (route and link), `tests/test_web.py`.
- Not included: dates or period filters, VAT, a totals row, `.xlsx`, roles, new dependencies, changes to
  `Order` or to the columns of the orders page.

## Check

```
python3 -m unittest discover -s tests -t .
```

For each step: write the test, see it fail, write the code, run the check. Tick the step only when every
test passes.

## Steps

- [x] 1. `orders_csv([])` returns the BOM and the header line.
  - Test: `test_export.py`, `test_header`: the result is exactly `"\ufeffid;customer;status;total\r\n"`.
- [x] 2. One line per order, written with the standard `csv` module.
  - Test: `test_export.py`, `test_rows`: a paid and a shipped order give the expected lines in the order
    given, with `450000` as plain digits. A customer named `Nguyễn Ánh; "Hoa"` comes back unchanged when
    the result is read with `csv.reader(..., delimiter=";")`.
- [x] 3. Cancelled orders are left out.
  - Test: `test_export.py`, `test_cancelled_left_out`: of a paid, a shipped and a cancelled order, only
    the first two are in the result.
- [x] 4. Customer names cannot run as formulas.
  - Test: `test_export.py`, `test_formula_names`: for each of the six starting characters, the name comes
    back with a leading `'`; `Lan` is unchanged.
- [x] 5. `GET /orders.csv` serves the file.
  - Test: `test_web.py`, `test_csv_download`: a logged-in user gets 200, `Content-Type: text/csv; charset=utf-8`,
    `Content-Disposition: attachment; filename="orders.csv"`, and the orders sorted by id even when the
    store holds them unsorted. Without a user the answer is 401.
- [x] 6. The orders page has an "Export to Excel" link to `/orders.csv`.
  - Test: `test_web.py`, `test_export_link`: the page contains `<a href="/orders.csv">Export to Excel</a>`.

## After the steps

The tests cannot open Excel. Before announcing the export, someone in accounting opens one downloaded file
and confirms that there are four columns, Vietnamese names are readable, and the totals can be summed.
