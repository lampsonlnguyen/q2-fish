Q2_CC ?= clang
Q2_LD ?= ld.lld
CC ?= cc
PYTHON ?= python3
CFLAGS ?= -O2 -Wall -Wextra -Werror
Q2_FLAGS = --target=mipsel-linux-gnu -march=mips32r2 -mabi=32 -mfp64 -mnan=2008 -mabs=2008 -mno-abicalls -fno-pic -G0 -ffreestanding -fno-builtin -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables
HEADERS = src/fish.h src/assets.h
SOURCES = src/game.c src/render.c build/assets.c
OBJECTS = build/q2/game.o build/q2/render.o build/q2/assets.o build/q2/platform_q2.o
ART = art/title.png $(wildcard art/title-menu.png) $(wildcard art/scene_*.png) $(wildcard art/fish/*.png)
CARD = dist/.fish

all: dist/q2-fish.zip

build/assets.c: tools/gen_assets.py tools/paint_scene.py tools/fishart.py data/species.py $(ART)
	$(PYTHON) tools/gen_assets.py $@

build/q2/%.o: src/%.c $(HEADERS)
	mkdir -p $(@D)
	$(Q2_CC) $(Q2_FLAGS) -O2 -Wall -Wextra -Werror -std=c11 -Isrc -c $< -o $@
build/q2/assets.o: build/assets.c src/assets.h
	mkdir -p $(@D)
	$(Q2_CC) $(Q2_FLAGS) -O2 -std=c11 -Isrc -c $< -o $@

$(CARD)/q2-fish: $(OBJECTS)
	mkdir -p $(@D)
	$(Q2_LD) -m elf32ltsmip -static -e __start -s -z noexecstack -o $@ $^
$(CARD)/q2app: q2app
	mkdir -p $(@D)
	tr -d '\r' < $< > $@
$(CARD)/LICENSE.txt: LICENSE.txt
	mkdir -p $(@D)
	cp $< $@
$(CARD)/icon.png $(CARD)/icon-40.png $(CARD)/pane.png &: tools/icons.py art/fish/bass.png
	$(PYTHON) tools/icons.py $(CARD)
dist/q2-fish.zip: $(CARD)/q2-fish $(CARD)/q2app $(CARD)/LICENSE.txt $(CARD)/icon.png $(CARD)/icon-40.png $(CARD)/pane.png
	cd dist && rm -f q2-fish.zip && zip -q q2-fish.zip $(patsubst dist/%,%,$^)

build/check: tests/check.c $(SOURCES) $(HEADERS)
	mkdir -p $(@D)
	$(CC) $(CFLAGS) -std=c11 -Isrc -o $@ tests/check.c $(SOURCES)
check: build/check
	./build/check

# Screenshots of each screen into docs/screenshots (host build).
build/shots: tests/shots.c $(SOURCES) $(HEADERS)
	mkdir -p $(@D)
	$(CC) $(CFLAGS) -std=c11 -Isrc -o $@ tests/shots.c $(SOURCES)
screenshots: build/shots
	rm -rf build/ppm docs/screenshots/*.png
	mkdir -p build/ppm docs/screenshots
	./build/shots build/ppm
	$(PYTHON) tools/ppm2png.py build/ppm docs/screenshots

# README picture sheets (docs/*.png) from the screenshots and art.
docs: screenshots sprites
	$(PYTHON) tools/docs.py build/ppm

# Repaint art from the generators. Hand-edited fish PNGs are kept unless sprites-force.
sprites:
	$(PYTHON) tools/fishart.py art/fish --sheet docs/fish-sheet.png
sprites-force:
	$(PYTHON) tools/fishart.py art/fish --force --sheet docs/fish-sheet.png
scenes:
	$(PYTHON) tools/paint_scene.py art

clean:
	rm -rf build dist
.PHONY: all check clean screenshots docs sprites sprites-force scenes
