# ESP32 Cube Study Device

This directory is the product firmware project for the study device built on
ESP32-S3-Touch-AMOLED-2.16. It reuses the vendor-validated ESP-IDF 6.x board
support and the Brookesia runtime from `examples/`, without editing the
vendor examples.

## Current milestone

The initial skeleton only does three things:

- starts the CO5300 AMOLED and touch input through the official board support;
- boots the 480 x 480 Brookesia phone shell with a dark study theme;
- registers one own application, `Study`, as the product-shell seed.

The next milestone is to replace this seed with the selected product
applications and shared services:

- flashcards;
- focus timer;
- todo;
- weather;
- XiaoZhi AI;
- settings and storage transfer.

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

The first clean build was verified with ESP-IDF `v6.1.1`:

- app image: `0x21bb20` bytes (about 2.11 MiB);
- smallest app partition: 5 MiB, with 58% free;
- Brookesia core: 0.6.0;
- LVGL: 9.4.0;
- board manager: `esp_board_manager` 0.7.6 with `waveshare_boards` 0.3.9.

The board-manager generator currently reports legacy audio configuration keys
and expected I2S pin-sharing warnings in the vendor board definition. The
generated project still builds; these vendor warnings should be reviewed before
audio work begins.

## Provisional partition layout

`partitions.csv` is a first-pass 16 MiB OTA layout:

- two 5 MiB OTA application slots;
- one 3 MiB shared assets partition;
- one 1 MiB speech-model partition;
- roughly 1.9 MiB for local data;
- NVS and OTA metadata.

This is intentionally provisional. Final offsets and sizes must be adjusted
after the combined Brookesia, business applications, and XiaoZhi build are
measured. Card packs, images, and pronunciation audio belong on the removable
microSD card, not in these internal flash partitions.

## Ownership boundaries

- Product code lives under `products/study_device/`.
- Vendor code under `examples/` and `hardware/` stays unchanged.
- Reusable product-independent logic belongs in components or ordinary
  modules that do not depend on the Brookesia app base class.
- Hardware access is owned by shared services rather than individual pages.
