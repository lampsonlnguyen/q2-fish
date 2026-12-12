Q2_CC ?= clang
Q2_LD ?= ld.lld
CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra -Werror
Q2_FLAGS = --target=mipsel-linux-gnu -march=mips32r2 -mabi=32 -mfp64 -mnan=2008 -mabs=2008 -mno-abicalls -fno-pic -G0 -ffreestanding -fno-builtin -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables
SOURCES = src/fish.c src/render.c
OBJECTS = build/fish.o build/render.o build/platform_q2.o
CARD = dist/.fish
TITLE = $(if $(wildcard assets/title.jpg),$(CARD)/title.rgb565)
all: dist/q2-fish.zip
build/%.o: src/%.c src/fish.h
	mkdir -p $(@D)
	$(Q2_CC) $(Q2_FLAGS) -Oz -Wall -Wextra -Werror -std=c11 -c $< -o $@
$(CARD)/q2-fish: $(OBJECTS)
	mkdir -p $(@D)
	$(Q2_LD) -m elf32ltsmip -static -e __start -s -z noexecstack -o $@ $^
$(CARD)/q2app: q2app
	mkdir -p $(@D)
	cp $< $@
$(CARD)/LICENSE.txt: LICENSE.txt
	mkdir -p $(@D)
	cp $< $@
$(CARD)/icon.png $(CARD)/icon-40.png $(CARD)/pane.png &: tools/icons.py
	python3 $< $(CARD)
$(CARD)/title.rgb565: assets/title.jpg tools/title.py
	mkdir -p $(@D)
	python3 tools/title.py $< $@
dist/q2-fish.zip: $(TITLE) $(CARD)/q2-fish $(CARD)/q2app $(CARD)/LICENSE.txt $(CARD)/icon.png $(CARD)/icon-40.png $(CARD)/pane.png
	cd dist && rm -f q2-fish.zip && zip -q q2-fish.zip $(patsubst dist/%,%,$^)
build/check: tests/check.c $(SOURCES) src/fish.h
	mkdir -p $(@D)
	$(CC) $(CFLAGS) -std=c11 -Isrc -o $@ tests/check.c $(SOURCES)
check: build/check
	./build/check
clean:
	rm -rf build dist
.PHONY: all check clean
