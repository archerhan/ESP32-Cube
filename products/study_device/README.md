# ESP32 Cube Study Device

This directory is the product firmware project for the study device built on
ESP32-S3-Touch-AMOLED-2.16. It reuses the vendor-validated ESP-IDF 6.x board
support and the Brookesia runtime from `examples/`, without editing the
vendor examples.

## Current milestone

The product shell now reuses the official Pomodoro, XiaoZhi AI and Settings
applications without modifying their source:

- starts the CO5300 AMOLED and touch input through the official board support;
- boots the 480 x 480 Brookesia phone shell with a dark study theme;
- initializes NVS, RTC, audio session, SD/chat services and the official
  Chinese fonts/prompt sounds;
- registers only `Pomodoro`, `AIChats` and `Settings`;
- starts the AXP2101/Wi-Fi status monitor and home-screen clock;
- bundles the WakeNet9 "Hi ESP" model and the official XiaoZhi expression pack.

The next product applications are still intentionally deferred:

- flashcards;
- todo;
- weather;
- the dedicated low-power `PowerManager` policy layer.

## Build

Use ESP-IDF `v6.1.1`, matching the vendor factory project:

```bash
cd products/study_device
idf.py bmgr -b esp32_s3_touch_amoled_2_16
idf.py build
```

The generated `sdkconfig`, `build/`, `managed_components/`, and generated
board-manager sources are ignored. This product's `dependencies.lock` is
explicitly tracked so a clean checkout resolves the same component versions.

The integrated official-app build was verified with ESP-IDF `v6.1.1` and
flashed to the device:

- app image: `0x483dc0` bytes (about 4.52 MiB);
- smallest app partition: 5 MiB, with about 0.49 MiB / 9.7% free;
- Brookesia core: 0.6.0;
- LVGL: 9.4.0;
- board manager: `esp_board_manager` 0.7.6 with `waveshare_boards` 0.3.9.

The app is close to the current 5 MiB OTA-slot limit. Flashcard code and future
features need either a larger OTA slot, further component trimming, or moving
more optional data out of the application image before they are added.

The board-manager generator currently reports legacy audio configuration keys
and expected I2S pin-sharing warnings in the vendor board definition. The
generated project still builds; these vendor warnings should be reviewed before
audio work begins.

## Partition layout

`partitions.csv` uses a 16 MiB OTA layout:

- two 5 MiB OTA application slots;
- one 256 KiB data partition named `factory` for the official XiaoZhi
  expression pack (the label is required by `emote_face.c`);
- one 1 MiB speech-model partition;
- one 4.625 MiB SPIFFS `storage` partition for official fonts and prompt
  sounds;
- NVS and OTA metadata.

Card packs, images, and pronunciation audio belong on the removable microSD
card, not in these internal flash partitions. Partition sizes should be
revisited before adding the flashcard application because the current OTA slot
has only about 0.49 MiB free.

## Ownership boundaries

- Product code lives under `products/study_device/`.
- Vendor code under `examples/` and `hardware/` stays unchanged.
- Reusable product-independent logic belongs in components or ordinary
  modules that do not depend on the Brookesia app base class.
- Hardware access is owned by shared services rather than individual pages.
