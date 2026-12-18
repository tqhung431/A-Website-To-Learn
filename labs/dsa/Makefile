# Run every lab:  make            (your C code)
#                 make SOL=1      (C reference solutions)
#                 make cpp        (your C++ code; make cpp SOL=1 for the C++ solutions)
LABS     := $(sort $(dir $(wildcard */tests)))
LABS_CPP := $(sort $(dir $(wildcard */cpp/tests)))

.PHONY: all cpp clean $(LABS) $(LABS_CPP)
all: $(LABS)
$(LABS):
	-@$(MAKE) --no-print-directory -C $@ test

cpp: $(LABS_CPP)
$(LABS_CPP):
	-@$(MAKE) --no-print-directory -C $@ test

clean:
	@for d in $(LABS); do $(MAKE) --no-print-directory -C $$d clean; done
