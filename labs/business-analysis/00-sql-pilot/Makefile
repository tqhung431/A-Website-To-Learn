# Lab 7.3 (Business analysis): SQL on the pilot data. Python 3.11 or later, standard library only.
#
#   make          check YOUR queries in queries.sql
#   make SOL=1    check the reference answers in solution/queries.sql

PYTHON3 ?= python3

.PHONY: test clean
test:
	PYTHONDONTWRITEBYTECODE=1 $(PYTHON3) check.py $(if $(SOL),solution/queries.sql,queries.sql)

clean:
	rm -rf __pycache__
