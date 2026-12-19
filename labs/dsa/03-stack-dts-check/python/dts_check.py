"""Lab 2.1, part 2: check the brackets of a device tree source."""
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
            # TODO (Lab 2.1): push (c, line, col); a full stack -> TOO_DEEP at this char.
            raise NotImplementedError("opening bracket")
        elif c in ")]}>":
            # TODO (Lab 2.1): pop the opener. Nothing to pop -> UNEXPECTED_CLOSE;
            # the wrong closer -> MISMATCH with expected = the closer it needed.
            raise NotImplementedError("closing bracket")

    if mode in ("str", "block_comment"):
        return DtsError(Kind.UNTERMINATED, sline, scol, '"' if mode == "str" else "/")
    # TODO (Lab 2.1): an opener still on the stack -> UNCLOSED, reported at the
    # innermost one (the top), with expected = its closer. Otherwise None.
    raise NotImplementedError("end of input")
