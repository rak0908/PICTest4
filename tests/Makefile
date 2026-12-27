CFLAGS = -std=c99 -Wall -Wextra -Werror -O2
# MCC が常に警告する旧 API の別名は使わない
CPPFLAGS = -DTMR0_DEPRECATED_H -DTMR2_DEPRECATED_H -I. -I../firmware
SOURCES = test_firmware.c ../firmware/game.c ../firmware/oled_driver.c \
          ../firmware/screen_title.c ../firmware/screen_gameover.c

.PHONY: test
test: build/test_firmware
	./build/test_firmware

build/test_firmware: $(SOURCES) xc.h ../firmware/main.c ../firmware/screen_game.c $(wildcard ../firmware/*.h ../firmware/mcc_generated_files/*/*.h)
	mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) -o $@
