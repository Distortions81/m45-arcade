TOOLS := $(abspath ../tools)
export PATH := $(TOOLS)/deps/usr/bin:$(PATH)
export LD_LIBRARY_PATH := $(TOOLS)/deps/usr/lib/x86_64-linux-gnu
CC68 = m68k-linux-gnu-gcc-13
CFLAGS = -m68000 -mstrict-align -fno-store-merging -Os -std=c11 -ffreestanding -fno-builtin -fno-pie -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -Wall -Wextra -Werror -Ibuild -Isrc
BIN = build/moonshift.bin
BLAST = $(TOOLS)/blastem64-1.0.0/blastem
FILES = $(BIN) build/moonshift-m27c322-be.bin build/moonshift-m27c322-le.bin
.PHONY: all run debug test nuked boot package
all: $(FILES)
build:
	mkdir -p $@
build/terrain.h build/names.h &: world.py | build
	python3 world.py
build/game.o build/test stress rendercheck: build/terrain.h
build/main.o: build/names.h build/titles.h
build/audio.o: build/score.h
build/score.h build/titles.h &: score.py | build
	python3 score.py
build/art.h build/art.bin &: art.py world.py $(wildcard assets/*.png) | build
	python3 art.py
build/boot.o: src/boot.s build/art.bin
	m68k-linux-gnu-as -m68000 --register-prefix-optional -o $@ $<
build/%.o: src/%.c src/game.h build/art.h Makefile
	$(CC68) $(CFLAGS) -c $< -o $@
build/moonshift.elf: build/boot.o build/game.o build/main.o build/audio.o link.ld
	m68k-linux-gnu-ld -T link.ld -Map=build/moonshift.map -o $@ $(filter %.o,$^)
$(FILES) &: build/moonshift.elf pack.py
	m68k-linux-gnu-objcopy -O binary $< build/cart.raw
	python3 pack.py
run: all
	$(BLAST) $(BIN)
debug: all
	$(BLAST) -d $(BIN)
nuked: all
	$(TOOLS)/nuked -a /dev/null -v /dev/null $(BIN)
boot: all
	python3 tests/boot.py
build/test: tests/test.c src/game.c src/game.h | build
	cc -std=c11 -O2 -Wall -Wextra -Werror -Ibuild -Isrc src/game.c tests/test.c -o $@
test: build/test
	./build/test
.PHONY: playtest idletest
idletest: export MOON_IDLE=1
idletest: playtest
playtest: all
	MOON_TEST_XVFB=1 SDL_AUDIODRIVER=dummy xvfb-run -a -s "-screen 0 800x600x24" python3 tests/play.py
record: all
	MOON_TEST_XVFB=1 SDL_AUDIODRIVER=disk SDL_DISKAUDIOFILE=build/track.raw xvfb-run -a -s "-screen 0 800x600x24" python3 tests/play.py
.PHONY: stress
stress: | build
	cc -std=c11 -Wall -Wextra -Werror -Ibuild -Isrc -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all -no-pie tests/stress.c src/game.c -o build/stress
	ASAN_OPTIONS=detect_leaks=0 ./build/stress
.PHONY: record capture
capture: export MOON_CAPTURE=1
capture: record
.PHONY: chiptest
chiptest: all
	MOON_TEST_XVFB=1 xvfb-run -a -s "-screen 0 1024x768x24" python3 tests/boot.py --play
.PHONY: verify package
verify: all test
	python3 verify.py
package: verify label
	python3 package.py
.PHONY: paltest
paltest: export MOON_PAL=1
paltest: playtest
.PHONY: rendercheck
rendercheck: build/art.h
	cc -O1 -Isrc -Ibuild -g -fsanitize=address,undefined -fno-sanitize-recover=all -no-pie tests/renderer.c src/game.c -o build/rendercheck
	ASAN_OPTIONS=detect_leaks=0 ./build/rendercheck

.PHONY: check manual
check: verify stress rendercheck
	python3 tests/images.py
	python3 tests/geometry.py
	python3 tests/alignment.py
.PHONY: label
label: all
	python3 label.py
PDFPY ?= python3
manual: all label
	$(PDFPY) manual.py

.PHONY: album
build/session.bin: tests/session.c build/boot.o build/audio.o build/game.o build/score.h
	$(CC68) $(CFLAGS) -c $< -o build/session.o
	m68k-linux-gnu-ld -T link.ld -o build/session.elf build/boot.o build/game.o build/session.o build/audio.o
	m68k-linux-gnu-objcopy -O binary build/session.elf $@
	python3 tests/album.py --header
album: build/session.bin
	MOON_TEST_XVFB=1 SDL_AUDIODRIVER=disk SDL_DISKAUDIOFILE=build/session.raw xvfb-run -a -s "-screen 0 800x600x24" python3 tests/album.py

.PHONY: leadsheets
leadsheets: all
	$(PDFPY) scorebook.py

# Quick iterations leave the release ROMs, chip images and media alone.
.PHONY: playrom
playrom: build/moonshift-playtest.bin
build/moonshift-playtest.bin: build/moonshift.elf pack.py
	m68k-linux-gnu-objcopy -O binary $< build/playtest.raw
	python3 pack.py --playtest
