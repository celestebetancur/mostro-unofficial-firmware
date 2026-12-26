# Object files are shared, so each program only compiles its own source.
OBJ = build/synth.o build/va.o build/fx.o build/perf.o build/grain.o
CFLAGS = -MMD -O3 -ffast-math -Wall -Wextra -std=gnu11
CFLAGS += -DBUILD_MARK='"build $(shell cat src/*.c src/*.h | md5sum | cut -c1-12)"'
ifeq ($(shell uname -m),armv7l)
CFLAGS += -mcpu=cortex-a8 -mfpu=neon -mfloat-abi=hard
endif
ALSA = -l:libasound.so.2
all: test play_test mostro MOSTRO-AUDIO-00A0.dtbo
-include $(wildcard build/*.d)
build/%.o: src/%.c
	@mkdir -p build
	$(CC) $(CFLAGS) -c -o $@ $<
test: build/test.o $(OBJ)
	$(CC) -o $@ $^ -lm
play_test: build/play_test.o $(OBJ)
	$(CC) -o $@ $^ $(ALSA) -lm
mostro: build/mostro.o $(OBJ)
	$(CC) -pthread -o $@ $^ $(ALSA) -lm
MOSTRO-AUDIO-00A0.dtbo: devicetree/MOSTRO-AUDIO-00A0.dts
	dtc -@ -I dts -O dtb -o $@ $<
clean:
	rm -rf build test play_test mostro MOSTRO-AUDIO-00A0.dtbo
