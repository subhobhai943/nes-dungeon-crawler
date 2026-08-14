CC65 ?= cc65
CA65 ?= ca65
LD65 ?= ld65
CC65_SHARE ?= $(HOME)/.local/share/cc65

CFLAGS = -t nes -Oirs --add-source -I include -I $(CC65_SHARE)/include
AFLAGS = -t nes -I $(CC65_SHARE)/asminc
LDFLAGS = -C nes.cfg -m dungeon_crawler.map

TARGET = dungeon_crawler.nes
CHR = assets/graphics.chr

SOURCES_C = src/main.c src/dungeon.c src/player.c src/enemies.c src/audio.c
OBJS = crt0.o src/main.o src/dungeon.o src/player.o src/enemies.o src/audio.o

.SUFFIXES:

all: $(CHR) $(TARGET)

$(CHR): tools/chr_generator.py
	python3 tools/chr_generator.py $(CHR)

src/%.o: src/%.c include/*.h
	$(CC65) $(CFLAGS) $< -o $(@:.o=.s)
	$(CA65) $(AFLAGS) $(@:.o=.s) -o $@

crt0.o: crt0.s $(CHR)
	$(CA65) $(AFLAGS) $< -o $@

$(TARGET): $(OBJS) nes.cfg
	$(LD65) $(LDFLAGS) $(OBJS) $(CC65_SHARE)/lib/nes.lib -o $(TARGET)
	cp $(TARGET) web/$(TARGET)
	@echo "============================================="
	@echo " Build Success: $(TARGET) created!"
	@echo "============================================="

clean:
	rm -f src/*.s src/*.o crt0.o $(TARGET) web/$(TARGET) dungeon_crawler.map

run: all
	@echo "Starting web emulator server..."
	python3 web/server.py 8080

.PHONY: all clean run
