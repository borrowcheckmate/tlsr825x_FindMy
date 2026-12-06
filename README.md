# tlsr825x_FindMy
FindMy firmware for the Telink 825x MCU

Target: Ai-Thinker TB-03F (TLSR8253); other TLSR825x boards should work too.

Built on Telink's official BLE SDK, [telink-semi/tc_ble_single_sdk](https://github.com/telink-semi/tc_ble_single_sdk),
included as a git submodule in `SDK/` and pinned to a fixed commit. Its sources are Apache-2.0; its BLE/RF/power
libraries (`proj_lib/*.a`) are Telink's closed binaries.

## Building
Clone with the SDK submodule:
```bash
git clone --recursive https://github.com/borrowcheckmate/tlsr825x_FindMy
```
(In an existing clone: `git submodule update --init`.)

With Docker (any OS, including Apple Silicon):
```bash
make docker
```
Or natively on x86 Linux with the tc32 toolchain on your `PATH`
([tc32_gcc_v2.0.tar.bz2](https://shyboy.oss-cn-shenzhen.aliyuncs.com/readonly/tc32_gcc_v2.0.tar.bz2), SHA-256 in the `Dockerfile`, unpacked to `/opt`):
```bash
make
```
Output: `out/FindMy.bin`.

## Adding your key and flashing
1. Generate a `.keys` file with `generate_keys.py` from [biemster/FindMy](https://github.com/biemster/FindMy).
2. Patch it into the firmware: `./prep_fw.py <path to .keys file>` writes `FindMy_<name>.bin`.
3. Flash over a USB-UART dongle with [TlsrComSwireWriter](https://github.com/pvvx/TlsrComSwireWriter):
```bash
python TLSR825xComFlasher.py -p /dev/ttyUSB0 -t 1000 -r wf 0 FindMy_<name>.bin
```

## Power
Advertises every 4 s on all three channels at 0 dBm and sleeps in deep-retention (16 KB SRAM kept) in between,
with the CPU at 16 MHz while awake.

## Battery
Once an hour the battery voltage is measured and sent in the FindMy status byte (bits 7-6: full / medium / low /
critically low at >= 2.9 / 2.7 / 2.5 V / below, tuned for a CR2032). Below 2.0 V the tag shuts down for good so flash is
never used at an unsafe voltage; swapping the battery restarts it.

The TLSR825x measures its supply through a GPIO it drives high: **leave PC4 (TB-03F module pin 2) unconnected**, or
change `GPIO_VBAT_DETECT` in `app_config.h`.

## Retrieving the location of the module
This is explained in more detail in the `FindMy` repository, but boils down to running the `request_reports.py` script in the same
directory as the `.keys` file generated here.
