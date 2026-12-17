# Run every lab:  make            (your code)
#                 make SOL=1      (reference solutions)
LABS := $(sort $(dir $(wildcard */tests)))

.PHONY: all clean $(LABS)
all: $(LABS)
$(LABS):
	-@$(MAKE) --no-print-directory -C $@ test

clean:
	@for d in $(LABS); do $(MAKE) --no-print-directory -C $$d clean; done
