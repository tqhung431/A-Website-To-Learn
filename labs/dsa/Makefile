# Run every lab:  make            (your C code)
#                 make SOL=1      (C reference solutions)
#                 make cpp        (your C++ code; make cpp SOL=1 for the C++ solutions)
#                 make rust       (your Rust code; make rust SOL=1 for the Rust solutions)
#                 make python     (your Python code; make python SOL=1 for the Python solutions)
LABS     := $(sort $(dir $(wildcard */tests)))
LABS_CPP := $(sort $(dir $(wildcard */cpp/tests)))
LABS_PY  := $(patsubst %/python/,%/,$(sort $(dir $(wildcard */python/tests))))

.PHONY: all cpp rust python clean $(LABS) $(LABS_CPP)
all: $(LABS)
$(LABS):
	-@$(MAKE) --no-print-directory -C $@ test

cpp: $(LABS_CPP)
$(LABS_CPP):
	-@$(MAKE) --no-print-directory -C $@ test

python:
	-@for d in $(LABS_PY); do echo "== $$d"; $(MAKE) --no-print-directory -C $$d python; done

rust:
	cargo test --workspace --no-fail-fast $(if $(SOL),--features sol,)

clean:
	@for d in $(LABS); do $(MAKE) --no-print-directory -C $$d clean; done
	-cargo clean
