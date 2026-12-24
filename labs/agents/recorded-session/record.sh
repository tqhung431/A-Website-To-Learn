#!/bin/sh
# Record one headless Claude Code run, the way these were recorded. Needs a signed-in `claude` and
# costs money or plan usage; --max-budget-usd stops it early. Run it in a throwaway git repo.
#   record.sh OUT.jsonl MODEL EFFORT PROMPT.txt [more claude arguments, e.g. --resume ID]
out=$1 model=$2 effort=$3 prompt=$4
shift 4
exec claude -p --model "$model" --effort "$effort" --output-format stream-json --verbose \
	--setting-sources project --strict-mcp-config --tools "Read,Edit,Write,Bash,Glob,Grep" \
	--permission-mode acceptEdits \
	--allowedTools "Bash(python3 -m unittest *)" "Bash(git log *)" "Bash(git diff *)" \
	"Bash(git show *)" "Bash(git status *)" "Bash(ls *)" \
	--max-budget-usd 1.50 "$@" <"$prompt" >"$out"
