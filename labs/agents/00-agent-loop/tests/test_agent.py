import unittest

from agent import MAX_RESULT_CHARS, call_tool, request_cost, run_agent
from fake import Reply, ScriptedModel, repo_tools
from scripts import BUGGY, fix_the_bug, stuck, wanders

PRICE = (2.0, 10.0)


def tools():
    return repo_tools(dict(BUGGY))


class TestCallTool(unittest.TestCase):
    def test_result_and_errors(self):
        t, _ = tools()
        self.assertEqual(call_tool(t, "run_tests", {}), "FAILED test_add: assert add(2, 3) == 5 (got -1)")
        self.assertEqual(call_tool(t, "rm_rf", {}), "error: unknown tool rm_rf")
        self.assertEqual(call_tool(t, "read_file", {"path": "x.py"}), "error: KeyError: 'x.py'")
        self.assertTrue(call_tool(t, "edit_file", {"path": "calc.py", "old": "zzz", "new": "y"})
                        .startswith("error: ValueError: 'zzz' must occur exactly once"))

    def test_long_result_is_cut(self):
        out = call_tool({"log": lambda: "x" * 5000}, "log", {})
        self.assertEqual(out, "x" * MAX_RESULT_CHARS + "\n[... cut 3000 characters]")
        self.assertEqual(call_tool({"log": lambda: "x" * MAX_RESULT_CHARS}, "log", {}), "x" * MAX_RESULT_CHARS)


class TestLoop(unittest.TestCase):
    def test_cost(self):
        self.assertAlmostEqual(request_cost(Reply(input_tokens=1_000_000, output_tokens=100_000), PRICE), 3.0)

    def test_fix_the_bug(self):
        t, files = tools()
        res = run_agent("fix", ScriptedModel(fix_the_bug()), t, price=PRICE)
        self.assertEqual((res.status, res.turns), ("done", 5))
        self.assertIn("1 passed", res.answer)
        self.assertIn("a + b", files["calc.py"])
        self.assertAlmostEqual(res.cost, (7450 * 2 + 300 * 10) / 1e6)
        roles = [m["role"] for m in res.messages]
        self.assertEqual(roles, ["user"] + ["assistant", "tool"] * 4 + ["assistant"])
        self.assertEqual(res.messages[4]["content"], "FAILED test_add: assert add(2, 3) == 5 (got -1)")

    def test_model_sees_the_tool_results(self):
        t, _ = tools()
        model = ScriptedModel(fix_the_bug())
        run_agent("fix", model, t, price=PRICE)
        self.assertEqual(len(model.seen), 5)
        self.assertEqual(model.seen[1][-1], {"role": "tool", "name": "read_file", "content": BUGGY["calc.py"]})

    def test_stuck(self):
        t, _ = tools()
        res = run_agent("fix", ScriptedModel(stuck()), t, price=PRICE)
        self.assertEqual((res.status, res.turns), ("stuck", 3))

    def test_different_args_are_not_a_repeat(self):
        script = [Reply("", "read_file", {"path": p}) for p in ("calc.py", "test_calc.py", "calc.py")]
        res = run_agent("x", ScriptedModel(script + [Reply("ok")]), tools()[0], price=PRICE)
        self.assertEqual((res.status, res.turns), ("done", 4))

    def test_max_turns(self):
        model = ScriptedModel(wanders())
        res = run_agent("fix", model, tools()[0], price=PRICE, max_turns=6)
        self.assertEqual((res.status, res.turns, len(model.seen)), ("max_turns", 6, 6))
        self.assertEqual(res.messages[-1]["content"], "error: KeyError: 'nope.py'")

    def test_budget(self):
        res = run_agent("fix", ScriptedModel(wanders()), tools()[0], price=PRICE, budget=0.02)
        self.assertEqual((res.status, res.turns), ("budget", 3))
        self.assertGreater(res.cost, 0.02)
        self.assertEqual(res.messages[-1]["role"], "assistant")


if __name__ == "__main__":
    unittest.main()
