# Збирає bootloader, таблицю розділів і застосунок в один образ
# .pio/build/<env>/firmware.merged.bin — його завантажує симулятор Wokwi.
Import("env")

APP_BIN = "$BUILD_DIR/${PROGNAME}.bin"
MERGED_BIN = "$BUILD_DIR/${PROGNAME}.merged.bin"
board = env.BoardConfig()


def merge_bin(source, target, env):
    images = env.Flatten(env.get("FLASH_EXTRA_IMAGES", [])) + ["$ESP32_APP_OFFSET", APP_BIN]
    cmd = [
        '"$PYTHONEXE"', '"$OBJCOPY"',
        "--chip", board.get("build.mcu", "esp32"),
        "merge_bin", "-o", MERGED_BIN,
        # розмір і режим flash беруться із заголовка bootloader (як у sdkconfig)
        "--flash_mode", "keep",
        "--flash_size", "keep",
    ] + [str(item) for item in images]
    env.Execute(" ".join(str(part) for part in cmd))


env.AddPostAction(APP_BIN, merge_bin)
