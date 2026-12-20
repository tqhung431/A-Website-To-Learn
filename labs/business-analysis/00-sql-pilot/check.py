"""Run the Lab 7.3 queries against pilot.sql and compare each result with the expected rows.

    python3 check.py queries.sql            your answers
    python3 check.py solution/queries.sql   the reference answers

Also checks that pilot.sql (and the copy the website serves) is exactly what make_data.py produces.
Exit status 0 only if everything matches.
"""
import pathlib
import re
import sqlite3
import subprocess
import sys

HERE = pathlib.Path(__file__).resolve().parent
SITE_COPY = HERE.parents[2] / 'public' / 'ba' / 'pilot-t5.sql'

EXPECTED = {
    'Q1': [('LH', 344, 529), ('TDH', 178, 265)],
    'Q2': [('LH', 236, 750, 31.5), ('TDH', 143, 753, 19.0)],
    'Q3': [('LH', 13, 344, 3.8), ('TDH', 6, 178, 3.4)],
    'Q4': [('LH', '07:00', 2, '06:39', '06:39'), ('LH', '07:15', 5, '06:38', '06:42'),
           ('LH', '07:30', 5, '06:54', '07:05'), ('LH', '07:45', 5, '06:40', '07:04'),
           ('LH', '08:00', 5, '06:50', '07:05'), ('TDH', '07:15', 5, '06:37', '06:45'),
           ('TDH', '07:30', 5, '06:42', '07:05'), ('TDH', '07:45', 5, '06:23', '07:02'),
           ('TDH', '08:00', 5, '06:58', '07:04')],
    'Q5': [('LH', 236, 258, 9, 3.8), ('TDH', 143, 214, 0, 0.0)],
}


def same(got, want):
    if len(got) != len(want):
        return False
    for g, w in zip(got, want):
        if len(g) != len(w):
            return False
        for a, b in zip(g, w):
            if isinstance(b, float) or isinstance(a, float):
                if not isinstance(a, (int, float)) or abs(a - b) > 0.05:
                    return False
            elif a != b:
                return False
    return True


def main():
    ok = True
    data = (HERE / 'pilot.sql').read_text(encoding='utf-8')
    fresh = subprocess.run([sys.executable, str(HERE / 'make_data.py')], capture_output=True, text=True, check=True).stdout
    if fresh != data:
        print('pilot.sql differs from make_data.py output: run  python3 make_data.py > pilot.sql')
        ok = False
    if SITE_COPY.exists() and SITE_COPY.read_text(encoding='utf-8') != data:
        print(f'{SITE_COPY} differs from pilot.sql: copy it again')
        ok = False

    db = sqlite3.connect(':memory:')
    db.executescript(data)
    text = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else 'queries.sql').read_text(encoding='utf-8')
    parts = re.split(r'^-- (Q\d+):.*$', text, flags=re.M)
    queries = {parts[i]: parts[i + 1] for i in range(1, len(parts), 2)}
    for q, want in EXPECTED.items():
        sql = re.sub(r'^\s*--.*$', '', queries.get(q, ''), flags=re.M).strip()
        try:
            got = db.execute(sql).fetchall() if sql else []
        except sqlite3.Error as e:
            print(f'{q}: SQL error: {e}')
            ok = False
            continue
        if same(got, want):
            print(f'{q}: ok')
        else:
            ok = False
            print(f'{q}: wrong result')
            print(f'    got:      {got[:4]}{" ..." if len(got) > 4 else ""}')
            print(f'    expected: {len(want)} row(s), first {want[0]}')
    print('all queries ok' if ok else 'not yet')
    return 0 if ok else 1


if __name__ == '__main__':
    sys.exit(main())
