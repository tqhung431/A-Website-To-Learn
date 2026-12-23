# Run every concurrency lab:  make          (your C code, under ThreadSanitizer)
#                             make SOL=1    (C reference solutions)
#                             make cpp      (your C++ code; make cpp SOL=1 for the solutions)
#                             make rust     (your Rust code; make rust SOL=1 for the solutions)
LABS     := $(sort $(dir $(wildcard */tests)))
LABS_CPP := $(sort $(dir $(wildcard */cpp/tests)))

.PHONY: all cpp rust clean $(LABS) $(LABS_CPP)
all: $(LABS)
$(LABS):
	-@$(MAKE) --no-print-directory -C $@ test

cpp: $(LABS_CPP)
$(LABS_CPP):
	-@$(MAKE) --no-print-directory -C $@ test

rust:
	cargo test --workspace --no-fail-fast $(if $(SOL),--features sol,)

clean:
	@for d in $(LABS); do $(MAKE) --no-print-directory -C $$d clean; done
	-cargo clean
