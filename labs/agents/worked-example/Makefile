# A worked example, not an exercise: nothing to fill in.
#
#   make replay          apply every attempt, run its tests, read its diff, price the sessions
#   make diff STEP=2c    the diff of one attempt
#   make test            check that the story still plays out as the lesson tells it
#
# It reuses the diff guard of Lab 4.1 and the session pricing of Lab 5.1 (reference solutions).
PYTHON3 ?= python3
RUN := PYTHONDONTWRITEBYTECODE=1 PYTHONPATH=.:../04-diff-guard/solution:../05-session-cost/solution:../05-session-cost $(PYTHON3) -P

.PHONY: replay diff test
replay:
	@$(RUN) replay.py
diff:
	@$(RUN) replay.py diff $(STEP)
test:
	$(RUN) -m unittest discover -s tests
