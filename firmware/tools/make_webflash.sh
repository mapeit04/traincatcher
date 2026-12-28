#!/usr/bin/env bash
# Baut die Firmware und legt ein einziges Flash-Image (ab Adresse 0x0) für den
# Browser-Flasher unter docs/flash/ ab.  Aufruf:  firmware/tools/make_webflash.sh
set -euo pipefail
FW="$(cd "$(dirname "$0")/.." && pwd)"
OUT="$FW/../docs/flash"
PIO="${PIO:-$(command -v pio || echo "$HOME/.platformio/penv/bin/pio")}"
B="$FW/.pio/build/cyd2usb"

"$PIO" run -d "$FW"
BOOT_APP0="$(ls "$HOME"/.platformio/packages/framework-arduinoespressif32*/tools/partitions/boot_app0.bin | head -n1)"
"$PIO" pkg exec -p tool-esptoolpy -- esptool.py --chip esp32 merge_bin \
  -o "$OUT/traincatcher.bin" --flash_mode dio --flash_freq 40m --flash_size 4MB \
  0x1000 "$B/bootloader.bin" 0x8000 "$B/partitions.bin" 0xe000 "$BOOT_APP0" 0x10000 "$B/firmware.bin"
echo "OK: $OUT/traincatcher.bin"
