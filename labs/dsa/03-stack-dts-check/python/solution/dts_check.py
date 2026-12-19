"""Lab 2.1, part 2: check the brackets of a device tree source. Reference solution."""
from dts_errors import DTS_MAX_DEPTH, DtsError, Kind
from fixed_stack import FixedStack

CLOSER = {"(": ")", "[": "]", "{": "}", "<": ">"}


def dts_check(src):
    """None if every bracket in src is closed by the right one, outside strings and
    comments; otherwise the DtsError of the first problem."""
    st = FixedStack(DTS_MAX_DEPTH)  # holds (char, line, col) of each open bracket
    line, col = 1, 0
    sline = scol = 0  # where the current string or comment started
    mode = "code"  # or "str", "line_comment", "block_comment"
    at = lambda i: src[i] if i < len(src) else ""  # noqa: E731
    i = 0
    while i < len(src):
        c = src[i]
        i += 1
        if c == "\n":
            line, col = line + 1, 0
            if mode == "line_comment":
                mode = "code"
            continue
        col += 1

        if mode == "str":
            if c == "\\" and at(i) not in ("", "\n"):
                i, col = i + 1, col + 1  # skip the escaped character
            elif c == '"':
                mode = "code"
            continue
        if mode == "line_comment":
            continue
        if mode == "block_comment":
            if c == "*" and at(i) == "/":
                i, col, mode = i + 1, col + 1, "code"
            continue

        if c == '"':
            mode, sline, scol = "str", line, col
        elif c == "/" and at(i) == "/":
            mode = "line_comment"
        elif c == "/" and at(i) == "*":
            mode, sline, scol = "block_comment", line, col
            i, col = i + 1, col + 1
        elif c in CLOSER:
            if not st.push((c, line, col)):
                return DtsError(Kind.TOO_DEEP, line, col, c)
        elif c in ")]}>":
            top = st.pop()
            if top is None:
                return DtsError(Kind.UNEXPECTED_CLOSE, line, col, c)
            if CLOSER[top[0]] != c:
                return DtsError(Kind.MISMATCH, line, col, c, CLOSER[top[0]])

    if mode in ("str", "block_comment"):
        return DtsError(Kind.UNTERMINATED, sline, scol, '"' if mode == "str" else "/")
    top = st.peek()  # the innermost opener: the most useful hint
    if top is not None:
        ch, oline, ocol = top
        return DtsError(Kind.UNCLOSED, oline, ocol, ch, CLOSER[ch])
    return None
