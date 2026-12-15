Q2_CC ?= clang
Q2_LD ?= ld.lld
CC ?= cc
PYTHON ?= python3
CFLAGS ?= -O2 -Wall -Wextra -Werror
Q2_FLAGS = --target=mipsel-linux-gnu -march=mips32r2 -mabi=32 -mfp64 -mnan=2008 -mabs=2008 -mno-abicalls -fno-pic -G0 -ffreestanding -fno-builtin -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables
HEADERS = src/fish.h src/assets.h src/clock.h src/sfx.h src/mixer.h src/wav.h build/version.h
SOURCES = src/game.c src/fx.c src/daily.c src/dexreward.c src/clock.c src/render.c build/assets.c
SOUND_SOURCES = src/mixer.c src/wav.c src/sfx_names.c
OBJECTS = build/q2/game.o build/q2/fx.o build/q2/daily.o build/q2/dexreward.o build/q2/clock.o build/q2/render.o build/q2/assets.o build/q2/platform_q2.o
ART = art/title.png $(wildcard art/title-menu.png) $(wildcard art/scene_*.png) $(wildcard art/fish/*.png)
CARD = dist/.fish

# The sound worker links the Q2's glibc and alsa-lib, from a sysroot made of
# the firmware's rootfs (CI builds one; see .github/workflows/build.yml).
# Without a sysroot it is left out and the game keeps the music.
SYSROOT ?= $(HOME)/.cache/q2/sysroot
SFX ?= $(if $(wildcard $(SYSROOT)/lib/libasound.so.2),1,0)
SFX_CC = $(Q2_CC) --target=mipsel-linux-gnu --sysroot=$(SYSROOT) -march=mips32r2 -mabi=32 -mfp64 -mnan=2008 -mabs=2008 -fno-strict-aliasing
SFX_OBJECTS = build/sfx/sfx_worker.o build/sfx/mixer.o build/sfx/wav.o build/sfx/sfx_names.o build/sfx/sfx_crt.o
# Every effect and music track is a WAV in sound/ (tools/sound.py makes them;
# swap in your own of the same name), copied to .fish/sound/ with the worker.
SOUNDS = $(wildcard sound/sfx/*.wav) $(wildcard sound/music/*.wav)
SFX_FILES = $(if $(filter 1,$(SFX)),$(CARD)/q2-fish-sfx $(patsubst sound/%,$(CARD)/sound/%,$(SOUNDS)))

all: dist/q2-fish.zip

# The release version (VERSION, e.g. 0.9.0-beta.1), shown on the title screen
# and in Options; CI publishes a release when it changes on main.
VERSION_STRING := $(shell tr -d ' \r\n' < VERSION)
build/version.h: VERSION
	mkdir -p $(@D)
	printf '#define FISH_VERSION "%s"\n' '$(VERSION_STRING)' > $@

build/assets.c: tools/gen_assets.py tools/paint_scene.py data/species.py $(ART)
	$(PYTHON) tools/gen_assets.py $@

build/q2/%.o: src/%.c $(HEADERS)
	mkdir -p $(@D)
	$(Q2_CC) $(Q2_FLAGS) -O2 -Wall -Wextra -Werror -std=c11 -Isrc -Ibuild -c $< -o $@
build/q2/assets.o: build/assets.c src/assets.h
	mkdir -p $(@D)
	$(Q2_CC) $(Q2_FLAGS) -O2 -std=c11 -Isrc -c $< -o $@

$(CARD)/q2-fish: $(OBJECTS)
	mkdir -p $(@D)
	$(Q2_LD) -m elf32ltsmip -static -e __start -s -z noexecstack -o $@ $^
build/sfx/%.o: src/%.c src/sfx.h src/mixer.h src/wav.h
	mkdir -p $(@D)
	$(SFX_CC) -O2 -Wall -Wextra -Werror -std=gnu11 -Isrc -c $< -o $@
$(CARD)/q2-fish-sfx: $(SFX_OBJECTS)
	mkdir -p $(@D)
	$(Q2_LD) -m elf32ltsmip -e __start --dynamic-linker /lib/ld-linux-mipsn8.so.1 --image-base=0x400000 -z noexecstack \
	    --hash-style=sysv --build-id=none -s -o $@ $^ \
	    $(SYSROOT)/lib/libc.so.6 $(SYSROOT)/lib/libpthread.so.0 $(SYSROOT)/lib/libasound.so.2 $(SYSROOT)/lib/libgcc_s.so.1 $(SYSROOT)/lib/ld-linux-mipsn8.so.1
$(CARD)/sound/%.wav: sound/%.wav
	mkdir -p $(@D)
	cp $< $@
$(CARD)/q2app: q2app
	mkdir -p $(@D)
	tr -d '\r' < $< > $@
$(CARD)/LICENSE.txt: LICENSE.txt
	mkdir -p $(@D)
	cp $< $@
$(CARD)/icon.png $(CARD)/icon-40.png $(CARD)/pane.png &: tools/icons.py art/fish/bass.png
	$(PYTHON) tools/icons.py $(CARD)
dist/q2-fish.zip: $(CARD)/q2-fish $(SFX_FILES) $(CARD)/q2app $(CARD)/LICENSE.txt $(CARD)/icon.png $(CARD)/icon-40.png $(CARD)/pane.png
	cd dist && rm -f q2-fish.zip && zip -q q2-fish.zip $(patsubst dist/%,%,$^)

# Remake sound/sfx and sound/music from tools/sound.py (overwrites them all;
# `python3 tools/sound.py NAME...` remakes only those).
sounds:
	$(PYTHON) tools/sound.py

build/check: tests/check.c $(SOURCES) $(SOUND_SOURCES) $(HEADERS)
	mkdir -p $(@D)
	$(CC) $(CFLAGS) -std=c11 -Isrc -Ibuild -o $@ tests/check.c $(SOURCES) $(SOUND_SOURCES) -lm
check: build/check
	./build/check

# Screenshots of each screen into docs/screenshots (host build).
build/shots: tests/shots.c $(SOURCES) $(HEADERS)
	mkdir -p $(@D)
	$(CC) $(CFLAGS) -std=c11 -Isrc -Ibuild -o $@ tests/shots.c $(SOURCES)
screenshots: build/shots
	rm -rf build/ppm   # only our own frames; files others put in docs/screenshots stay
	mkdir -p build/ppm docs/screenshots
	./build/shots build/ppm
	$(PYTHON) tools/ppm2png.py build/ppm docs/screenshots

# README picture sheets (docs/*.png) from the screenshots and art.
docs: screenshots sprites
	$(PYTHON) tools/docs.py build/ppm

# Refresh the labelled reference sheet from the committed PNGs; never repaint source art.
sprites:
	$(PYTHON) tools/sprite_sheet.py
scenes:
	$(PYTHON) tools/paint_scene.py art
# Redraw the 16-bit fish from tools/fish16_specs.py (+ fish16_critters.py) into art/fish.
fish16:
	$(PYTHON) tools/fish16.py

clean:
	rm -rf build dist
.PHONY: sounds fish16 all check clean screenshots docs sprites scenes
