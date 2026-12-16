TOOLS := $(abspath ../tools)
export PATH := $(TOOLS)/deps/usr/bin:$(PATH)
export LD_LIBRARY_PATH := $(TOOLS)/deps/usr/lib/x86_64-linux-gnu
CC68 = m68k-linux-gnu-gcc-13
CFLAGS = -m68000 -Os -std=c11 -ffreestanding -fno-builtin -fno-pie -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables -Wall -Wextra -Werror -Ibuild -Isrc
BIN = build/starbreak.bin
BLAST = $(TOOLS)/blastem64-1.0.0/blastem
FILES = $(BIN) build/starbreak-m27c322-be.bin build/starbreak-m27c322-le.bin
.PHONY: all run debug test nuked boot package
all: $(FILES)
build:
	mkdir -p $@
build/art.h build/art.bin &: art.py | build
	python3 art.py
build/boot.o: src/boot.s build/art.bin
	m68k-linux-gnu-as -m68000 --register-prefix-optional -o $@ $<
build/%.o: src/%.c src/game.h build/art.h
	$(CC68) $(CFLAGS) -c $< -o $@
build/starbreak.elf: build/boot.o build/game.o build/main.o build/audio.o link.ld
	m68k-linux-gnu-ld -T link.ld -Map=build/starbreak.map -o $@ $(filter %.o,$^)
$(FILES) &: build/starbreak.elf pack.py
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
	cc -std=c11 -O2 -Wall -Wextra -Werror -Isrc src/game.c tests/test.c -o $@
test: build/test
	./build/test
.PHONY: playtest
playtest: all
	STARB_TEST_XVFB=1 SDL_AUDIODRIVER=dummy xvfb-run -a -s "-screen 0 800x600x24" python3 tests/play.py
record: all
	STARB_TEST_XVFB=1 SDL_AUDIODRIVER=disk SDL_DISKAUDIOFILE=build/track.raw xvfb-run -a -s "-screen 0 800x600x24" python3 tests/play.py
.PHONY: stress
stress: | build
	cc -std=c11 -Wall -Wextra -Werror -Isrc -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all -no-pie tests/stress.c src/game.c -o build/stress
	ASAN_OPTIONS=detect_leaks=0 ./build/stress
.PHONY: record capture
capture: export STARB_CAPTURE=1
capture: record
.PHONY: chiptest
chiptest: all
	STARB_TEST_XVFB=1 xvfb-run -a -s "-screen 0 1024x768x24" python3 tests/boot.py --play
.PHONY: verify package
verify: all test
	python3 verify.py
package: verify
	python3 package.py
.PHONY: paltest
paltest: export STARB_PAL=1
paltest: playtest
