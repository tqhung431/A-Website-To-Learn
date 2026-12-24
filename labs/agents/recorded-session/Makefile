# Recorded Claude Code runs (24 December 2026). Nothing here calls a model, except record.sh.
#
#   make report    cost of every run, and the acceptance checks on the code it wrote
#   make test      every result passes its own tests, and the checks still say what the lesson says
PYTHON3 ?= python3

.PHONY: report test
report:
	@$(PYTHON3) report.py
test:
	@for d in results/*/; do (cd $$d && PYTHONDONTWRITEBYTECODE=1 $(PYTHON3) -m unittest discover -s tests -t . 2>/dev/null) \
		|| { echo "$$d: own tests fail"; exit 1; }; done
	@$(PYTHON3) report.py | awk '/ 7\/7/ {right++} /5\/7 wrong: separator, cancelled$$/ {guessed++} \
		END {if (right != 7 || guessed != 6) {print "acceptance table changed"; exit 1}}'
	@echo ok
