"""Three briefs for the same job and two CLAUDE.md files. (Given.)"""

VAGUE = """Please fix the bug in login, and clean up the code as needed.
"""

BETTER = """## Goal
Users who come back after the session times out must be able to log in again without clearing cookies.

## Context
Reported in issue 412. Token refresh lives in src/auth/refresh.ts; the expiry check compares seconds
with milliseconds, I think. Follow the pattern of the existing tests in src/auth/__tests__/.

## Done when
A new test reproduces the timeout case and fails before the fix; `pnpm vitest run src/auth` passes.

## Out of scope
The login page UI. Do not add dependencies.
"""

RAMBLING = """## Goal
Make it better. The session thing is annoying. Also the refresh is weird. We talked about it on Monday.
Maybe rewrite it? Improve the error messages too, etc.

## Context
It's somewhere in the auth code.

## Done when
It works and the code looks good.
"""

CLAUDE_MD_GOOD = """# Commands
- Install: `pnpm install`
- One test file: `pnpm vitest run path/to/file.test.ts`
- Typecheck: `pnpm tsc --noEmit`

# Conventions
- Use the error helpers in src/lib/errors.ts, never throw raw strings
- src/legacy/ is still live but don't copy its patterns into new code

# Gotchas
- Integration tests need DATABASE_URL set, see .env.example
"""

CLAUDE_MD_BAD = """# About
The project is a web shop written in TypeScript.
src/ contains the code and tests/ contains the tests.

# Rules
- IMPORTANT: ALWAYS write tests.
- You MUST NEVER edit src/gen/.
- Be careful with the database.
"""
