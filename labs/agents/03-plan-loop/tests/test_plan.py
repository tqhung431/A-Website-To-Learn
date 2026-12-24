import unittest

from fake import BASE_TOKENS, PER_MESSAGE, ScriptedAgent
from plan import run_plan


class TestPlan(unittest.TestCase):
    def test_all_green(self):
        agent = ScriptedAgent({"a": [True], "b": [True]})
        rep = run_plan("brief", ["a", "b"], agent)
        self.assertEqual((rep.status, rep.commits, rep.attempts), ("done", ["a", "b"], 2))
        self.assertEqual(rep.log, ["a: ok -> commit", "b: ok -> commit"])
        self.assertEqual(agent.calls, [("a", 1), ("b", 2)])
        self.assertEqual(rep.tokens, 2 * BASE_TOKENS + 3 * PER_MESSAGE)

    def test_corrections_then_ok(self):
        agent = ScriptedAgent({"a": [False, False, True]})
        rep = run_plan("brief", ["a"], agent)
        self.assertEqual(rep.log, ["a: FAIL -> correction 1", "a: FAIL -> correction 2", "a: ok -> commit"])
        self.assertEqual(agent.calls, [("a", 1), ("a", 2), ("a", 3)])

    def test_clear_after_max_fixes(self):
        agent = ScriptedAgent({"a": [True], "b": [False, False, False, True], "c": [True]})
        rep = run_plan("brief", ["a", "b", "c"], agent)
        self.assertEqual(rep.log, ["a: ok -> commit", "b: FAIL -> correction 1", "b: FAIL -> correction 2",
                                   "b: FAIL -> clear", "b: ok -> commit", "c: ok -> commit"])
        # after the clear: brief, progress, lesson; then c runs in that short context
        self.assertEqual(agent.calls[4:], [("b", 3), ("c", 4)])
        self.assertEqual(rep.commits, ["a", "b", "c"])

    def test_escalate_stops_the_plan(self):
        agent = ScriptedAgent({"a": [False] * 4, "b": [True]})
        rep = run_plan("brief", ["a", "b"], agent)
        self.assertEqual((rep.status, rep.stuck_on, rep.commits, rep.attempts), ("escalate", "a", [], 4))
        self.assertEqual(rep.log[-2:], ["a: FAIL -> clear", "a: FAIL -> escalate"])
        self.assertEqual([s for s, _ in agent.calls], ["a"] * 4)

    def test_max_fixes_zero(self):
        rep = run_plan("brief", ["a"], ScriptedAgent({"a": [False, True]}), max_fixes=0)
        self.assertEqual(rep.log, ["a: FAIL -> clear", "a: ok -> commit"])

    def test_fresh_per_step(self):
        agent = ScriptedAgent({"a": [False, True], "b": [True], "c": [True]})
        rep = run_plan("brief", ["a", "b", "c"], agent, fresh_per_step=True)
        self.assertEqual(agent.calls, [("a", 2), ("a", 3), ("b", 2), ("c", 2)])
        self.assertEqual(rep.commits, ["a", "b", "c"])

    def test_context_contents(self):
        class Spy(ScriptedAgent):
            def attempt(self, step, context):
                self.seen = list(context)
                return super().attempt(step, context)

        agent = Spy({"a": [True], "b": [False, False, False, True]})
        run_plan("brief", ["a", "b"], agent)
        self.assertEqual(agent.seen, ["brief", "done: a", "lesson: check for 'b' failed"])
        agent = Spy({"a": [True], "b": [True]})
        run_plan("brief", ["a", "b"], agent, fresh_per_step=True)
        self.assertEqual(agent.seen, ["brief", "done: a"])


if __name__ == "__main__":
    unittest.main()
