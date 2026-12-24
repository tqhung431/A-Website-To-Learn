import unittest

from brief import lint_brief, lint_claude_md, sections
from briefs import BETTER, CLAUDE_MD_BAD, CLAUDE_MD_GOOD, RAMBLING, VAGUE


class TestSections(unittest.TestCase):
    def test_sections(self):
        s = sections("intro\n## Goal\n  one\n\n## Done when\n`make`\n")
        self.assertEqual(s, {"Goal": "one", "Done when": "`make`"})
        self.assertEqual(sections("no headings"), {})


class TestBrief(unittest.TestCase):
    def test_vague_has_no_sections(self):
        self.assertEqual(lint_brief(VAGUE), [("missing", "Goal"), ("missing", "Context"),
                                             ("missing", "Done when"), ("missing", "Out of scope")])

    def test_rambling(self):
        self.assertEqual(lint_brief(RAMBLING), [
            ("missing", "Out of scope"), ("goal-too-long", 6), ("no-check", ""), ("no-path", ""),
            ("vague", "make it better"), ("vague", "improve"), ("vague", "etc")])

    def test_better_is_clean(self):
        self.assertEqual(lint_brief(BETTER), [])

    def test_vague_is_whole_words(self):
        text = BETTER.replace("without clearing cookies.", "without clearing cookies; improvement welcome.")
        self.assertEqual(lint_brief(text), [])
        self.assertEqual(lint_brief(BETTER.replace("cookies.", "cookies, ETC.")), [("vague", "etc")])

    def test_goal_sentences(self):
        brief = BETTER.replace("cookies.", "cookies. Two. Three! Four?")
        self.assertEqual(lint_brief(brief), [("goal-too-long", 4)])
        self.assertEqual(lint_brief(BETTER.replace("cookies.", "cookies")), [])

    def test_too_long(self):
        brief = BETTER + "\n## Constraints\n" + "word " * 400
        self.assertEqual(lint_brief(brief)[-1][0], "too-long")


class TestClaudeMd(unittest.TestCase):
    def test_good(self):
        self.assertEqual(lint_claude_md(CLAUDE_MD_GOOD), [])

    def test_bad(self):
        self.assertEqual(lint_claude_md(CLAUDE_MD_BAD), [
            ("no-commands", ""), ("shouting", 6), ("shouting", 7), ("describes-repo", 2), ("describes-repo", 3)])

    def test_code_block_counts_as_commands(self):
        self.assertEqual(lint_claude_md("# Build\n```\nmake test\n```\n"), [])

    def test_too_long(self):
        self.assertEqual(lint_claude_md(CLAUDE_MD_GOOD + "- note\n" * 200)[0], ("too-long", 211))


if __name__ == "__main__":
    unittest.main()
