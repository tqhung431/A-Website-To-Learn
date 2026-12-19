# Shared Makefile for the system design labs (Python 3.11 or later, standard library only).
#
#   make            run the tests on YOUR code (the starter files with the TODOs)
#   make SOL=1      the same tests against the reference solution in solution/
#   make demo       run the lab's demo script on your code (SOL=1: on the solution)
#   make demo ARGS=...  pass arguments to the demo (Lab 1.2: ARGS=--serve)
#
# SOL=1 puts solution/ ahead of the lab folder on the import path, so `import x` picks the
# reference x.py; given modules exist only in the lab folder. (-P keeps the current folder
# off the path, which would otherwise come first.)

PYTHON3 ?= python3
PYPATH  := $(if $(SOL),solution:,).
RUN     := PYTHONDONTWRITEBYTECODE=1 PYTHONPATH=$(PYPATH) $(PYTHON3) -P

.PHONY: test demo clean
test:
	$(RUN) -m unittest discover -s tests

demo:
	$(RUN) demo.py $(ARGS)

clean:
	rm -rf __pycache__ */__pycache__
