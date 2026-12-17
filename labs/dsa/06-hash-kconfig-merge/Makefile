NAME  := symtab
SRCS  := hlist.c symtab.c
GIVEN := kconfig.c
include ../common/lab.mk

.PHONY: run
# make run FILES="base.config frag1.cfg ..."  (try a real arch/arm64/configs/defconfig)
FILES ?= samples/base.config samples/frag.cfg
run: tools/kcfgmerge.c $(addprefix $(SRC_DIR)/,$(SRCS)) $(GIVEN) $(DEPS)
	@mkdir -p build
	$(CC) $(CSTD) $(CFLAGS) $(SAN) $(CPPFLAGS) -o build/kcfgmerge$(TAG) tools/kcfgmerge.c $(addprefix $(SRC_DIR)/,$(SRCS)) $(GIVEN)
	./build/kcfgmerge$(TAG) --stats $(FILES)
