"""The agent loop: model -> tool call -> tool result -> model ... until the model stops or a limit hits."""
from dataclasses import dataclass, field

MAX_RESULT_CHARS = 2000      # a tool result longer than this is cut before it goes back to the model
REPEAT_LIMIT = 3             # the same call this many times in a row means the agent is stuck


@dataclass
class Result:
    status: str                         # "done", "max_turns", "budget" or "stuck"
    answer: str = ""                    # the model's final text (status "done")
    turns: int = 0                      # how many times the model was called
    cost: float = 0.0                   # dollars, from the token counts and the price
    messages: list = field(default_factory=list)


def request_cost(reply, price):
    """Dollars for one model call. price = (input $ per 1M tokens, output $ per 1M tokens)."""
    return (reply.input_tokens * price[0] + reply.output_tokens * price[1]) / 1_000_000


def call_tool(tools, name, args):
    """Run one tool call and return the text that goes back to the model.

    - unknown tool: "error: unknown tool NAME" (the model can recover; the loop must not crash)
    - the tool raises: "error: ExceptionType: message"
    - otherwise str(result); if that is longer than MAX_RESULT_CHARS, keep the first
      MAX_RESULT_CHARS characters and append "\\n[... cut N characters]" (N = how many were dropped)
    """
        # TODO: write this (see the docstring and the lab page).
    raise NotImplementedError("call_tool")


def run_agent(task, model, tools, *, price, max_turns=10, budget=None):
    """Run the loop and return a Result.

    messages starts as [{"role": "user", "content": task}]. Each turn:
      1. If `max_turns` model calls have been made already: stop with status "max_turns".
      2. reply = model.step(messages); count the turn; add request_cost(reply, price) to the cost;
         append {"role": "assistant", "content": reply.text, "tool": reply.tool, "args": reply.args}.
      3. If budget is not None and the cost is now above it: stop with status "budget".
      4. If reply.tool is None: stop with status "done" and answer reply.text.
      5. If this call (tool and args) is the REPEAT_LIMIT-th identical call in a row: stop, "stuck".
      6. Otherwise append {"role": "tool", "name": reply.tool, "content": call_tool(...)} and loop.
    """
        # TODO: write this (see the docstring and the lab page).
    raise NotImplementedError("run_agent")
