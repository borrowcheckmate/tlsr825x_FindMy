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

## Creating a tag and flashing
1. Install the [findmy](https://github.com/malmeloo/FindMy.py) library (the one hass-FindMy uses): `pip install findmy`
2. Create the tag: `./prep_fw.py <name>` writes `FindMy_<name>.bin` (firmware with this tag's keys) and
   `FindMy_<name>.json` (the accessory, with its secret keys: keep it private).
3. Flash over a USB-UART dongle with [TlsrComSwireWriter](https://github.com/pvvx/TlsrComSwireWriter)
   (on macOS the port is `/dev/tty.usbserial-*`):
```bash
python TLSR825xComFlasher.py -p /dev/ttyUSB0 -t 1000 -r wf 0 FindMy_<name>.bin
```

Run `prep_fw.py` once per tag; flashing the same `.bin` on two tags gives them the same keys.

## Rotating keys
Like an AirTag, the tag changes its key and Bluetooth address every day, so it can't be followed by its broadcasts.
`prep_fw.py` builds an Apple-style accessory (master key, shared secrets, pairing time) with the findmy library and stores
about 5 years of its daily keys in the firmware. The day count is kept in flash (sector `0x70000`), so a battery swap
continues with the right key; reflashing starts over at day 0. After the last key the tag keeps broadcasting it.

The tag's clock drifts and stops while the battery is out, so it slowly falls behind real time. That is fine: the
findmy library searches from the last key it saw up to now.

## Power
Advertises every 4 s on all three channels at 0 dBm and sleeps in deep-retention (16 KB SRAM kept) in between,
with the CPU at 16 MHz while awake.

## Battery
Once an hour the battery voltage is measured and sent in the FindMy status byte (bits 7-6: full / medium / low /
critically low at >= 2.9 / 2.7 / 2.5 V / below, tuned for a CR2032). Below 2.0 V the tag shuts down for good so flash is
never used at an unsafe voltage; swapping the battery restarts it.

The TLSR825x measures its supply through a GPIO it drives high: **leave PC4 (TB-03F module pin 2) unconnected**, or
change `GPIO_VBAT_DETECT` in `app_config.h`.

## Retrieving the location
Import `FindMy_<name>.json` in [hass-FindMy](https://github.com/malmeloo/hass-FindMy) as a **rolling_derived** device,
or load it with `FindMyAccessory.from_json` in the findmy library. hass-FindMy also sees the tag through Home Assistant
Bluetooth adapters and ESPHome proxies, including its battery level.
