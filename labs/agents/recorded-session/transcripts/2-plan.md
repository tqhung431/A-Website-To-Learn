# 2-plan

claude-opus-5-6, effort high. Prompt: `prompts/2-plan.txt`. Local paths and ids are replaced; long tool results are cut.

~~~~text
[Write]
file_path: /work/app/PLAN.md
content:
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

- [ ] 1. `orders_csv([])` returns the BOM and the header line.
  - Test: `test_export.py`, `test_header`: the result is exactly `"\ufeffid;customer;status;total\r\n"`.
- [ ] 2. One line per order, written with the standard `csv` module.
  - Test: `test_export.py`, `test_rows`: a paid and a shipped order give the expected lines in the order
    given, with `450000` as plain digits. A customer named `Nguyễn Ánh; "Hoa"` comes back unchanged when
    the result is read with `csv.reader(..., delimiter=";")`.
- [ ] 3. Cancelled orders are left out.
  - Test: `test_export.py`, `test_cancelled_left_out`: of a paid, a shipped and a cancelled order, only
    the first two are in the result.
- [ ] 4. Customer names cannot run as formulas.
  - Test: `test_export.py`, `test_formula_names`: for each of the six starting characters, the name comes
    back with a leading `'`; `Lan` is unchanged.
- [ ] 5. `GET /orders.csv` serves the file.
  - Test: `test_web.py`, `test_csv_download`: a logged-in user gets 200, `Content-Type: text/csv; charset=utf-8`,
    `Content-Disposition: attachment; filename="orders.csv"`, and the orders sorted by id even when the
    store holds them unsorted. Without a user the answer is 401.
- [ ] 6. The orders page has an "Export to Excel" link to `/orders.csv`.
  - Test: `test_web.py`, `test_export_link`: the page contains `<a href="/orders.csv">Export to Excel</a>`.

## After the steps

The tests cannot open Excel. Before announcing the export, someone in accounting opens one downloaded file
and confirms that there are four columns, Vietnamese names are readable, and the totals can be summed.

~~~~

~~~~text
[result]
File created successfully at: /work/app/PLAN.md (file state is current in your context — no need to Read it back)
~~~~

~~~~text
[Bash]
command: python3 -B -m unittest discover -s tests -t .
~~~~

~~~~text
[result]
This command requires approval
~~~~

I've written `PLAN.md`, and no code yet. It has the goal, the scope, your check command and six unchecked steps, each with the test that proves it. I tried to run the existing tests for a baseline, but the command needed approval, so **I haven't confirmed that they pass today**.

A few choices in the plan to look at before I start:

- **URL:** the file is served at `GET /orders.csv` and downloads as `orders.csv`. The name has no date, so weekly downloads will look alike in accounting's folder.
- **New file:** the CSV code goes in `orders/export.py`, and `web.py` only gets the route and the link.
- **Formula protection:** a customer name starting with `=`, `+`, `-` or `@` (or a tab or carriage return) gets a leading `'`. Accounting will see that character in the cell.
- **Cancelled orders:** they are left out of the export but still appear on the orders page. The page's count and sum can therefore differ from the file's.

The tests can't open Excel, so the plan ends with a manual check: someone in accounting opens one real file before you announce the export.

If the plan looks right, tell me to go ahead and I'll start with step 1.
