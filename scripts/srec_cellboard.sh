#!/usr/bin/bash

pio run -e release-bootloader -t clean
pio run -e release-bootloader

# The image already contains the address (0x08008000) and the OpenBLT checksum
cp ./.pio/build/release-bootloader/firmware.srec ./binaries/cellboard.srec
