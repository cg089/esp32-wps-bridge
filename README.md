# WPS Bridge for ESP32

**English** · [Deutsch](README.de.md)

Some devices can only join a Wi-Fi network via WPS, but many access points
(for example UniFi) do not offer WPS. This ESP32 closes the gap: it briefly
broadcasts **the same SSID as your real network**, offers WPS push-button
pairing (PBC) and hands your Wi-Fi name and password to the device. The device
then connects to your real access point on its own, and you can unplug the ESP.

Example: a smart washing machine that can only be paired via WPS, in a network
whose UniFi access points have no WPS.

**In everyday use you just plug it in.** Once credentials are saved, the ESP
enters pairing mode at every power-up, without any button press.

## Quick start

### 1. Flash the firmware (once)

Download `wps-bridge-esp32-<version>-merged.bin` from the
[Releases](../../releases) page. It is a single image for a classic ESP32
(e.g. ESP32-DevKitC / WROOM boards) that is written to flash address `0x0`.

> Flashing the merged image also erases saved settings (the NVS area).

**Option A – in the browser (Chrome or Edge, nothing to install):** open
<https://espressif.github.io/esptool-js/>, click *Connect*, choose the serial
port, enter flash address `0x0`, select the `.bin` file and click *Program*.

**Option B – esptool:**

```bash
pip install esptool
```

```bash
esptool --chip esp32 --baud 460800 write-flash 0x0 wps-bridge-esp32-v1.0.0-merged.bin
```

Notes: on Linux your user needs access to the serial port (group `dialout`). If
the connection hangs at “Connecting…”, hold the board's **BOOT** button until
it continues.

### 2. Set it up (once)

1. Plug the ESP into USB power. The LED double-blinks.
2. Connect a phone or laptop to the Wi-Fi **`WPS-Bridge-Setup`**, password
   **`wps-setup`**. The setup page opens by itself, otherwise browse to
   <http://192.168.4.1>.
3. Enter the SSID and password of your real Wi-Fi, choose your own password for
   the setup Wi-Fi, and press *Save & pair*. The page is available in English
   and German (switch top right).

### 3. Pair a device

Plug the ESP in near the device, start WPS on the device, wait until it is
paired. The LED then stays on and the ESP switches its Wi-Fi off. Unplug it.

## Behaviour

| LED | Meaning |
|---|---|
| double blink | setup Wi-Fi is open |
| slow blink | ready for WPS pairing |
| solid | a device was paired, the ESP's Wi-Fi is off |
| fast flicker | button held long enough, release it |

The **BOOT button** (GPIO 0) is only needed in special cases, and only while the
ESP is running:

- hold for 3 seconds, then release: open the setup Wi-Fi
- short press: restart (pair another device, or leave setup)

Do not hold BOOT while plugging in; that starts the flash mode of the chip.

Without saved credentials the ESP starts in setup mode. Setup mode with saved
credentials returns to pairing after 10 minutes without activity. In pairing
mode the ESP runs no web server and no DHCP server.

## 3D-printed case

The folder [`gehaeuse/`](gehaeuse/) contains a printable case for 38-pin ESP32
DevKits with Micro-USB: the BOOT button is operable from outside, the LED is
visible through the lid, and “WPS BRIDGE” is engraved on top. It comes as STL
files plus a parametric OpenSCAD source. Boards differ, so check the dimensions
before printing: see the [case instructions](gehaeuse/README.md).

## Requirements and limits

- 2.4 GHz must be enabled for the SSID.
- The network must allow WPA2 (WPA2 or WPA2/WPA3 transition mode). WPS hands the
  device WPA2-PSK credentials; WPA3-only networks do not work.
- The password must be 8–63 ASCII characters. The SSID may be up to 32 bytes.
- Channels 1–13 (country code is fixed to `DE` in `main/wps_mode.c`).
- If you have a separate IoT Wi-Fi, enter its credentials: the device ends up
  in that network.

## Security

- While the ESP is in pairing mode, **any WPS client within radio range can
  fetch the Wi-Fi password**. Plug the ESP in only while pairing.
- The password is stored unencrypted in the ESP's flash.
- The default setup password `wps-setup` is public. Anyone who knows it and
  eavesdrops while you set up can read your input, including the Wi-Fi
  password. A custom setup password takes effect the next time you open the
  setup.

## Status

Built and tested with ESP-IDF v6.1.1 on an ESP32-WROOM DevKit. A Linux laptop
(`wpa_cli wps_pbc`) was paired successfully and joined the real access point
afterwards. Other WPS clients (appliances, printers) have not been tested yet;
please report your results as an issue.

## Build from source

Requires [ESP-IDF](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/get-started/)
v6.1 (the registrar option `CONFIG_ESP_WIFI_WPS_SOFTAP_REGISTRAR` is set in
`sdkconfig.defaults`).

```bash
. ~/esp/esp-idf-v6.1.1/export.sh
```

```bash
idf.py build
```

```bash
idf.py -p /dev/ttyUSB0 flash monitor
```

LED and button GPIOs can be changed with `idf.py menuconfig` → “WPS-Bruecke”
(defaults: LED 2, button 0). A single merged image like the release file is
created with `idf.py merge-bin -o wps-bridge-merged.bin`.

Host-side tests for the hardware-independent code:

```bash
gcc -Wall -Wextra -Werror -fsanitize=address,undefined -Imain test/test_host.c main/validate.c main/dns_reply.c -o /tmp/wpsb_test && /tmp/wpsb_test
```

Note: code comments and the serial log are in German.

## How it works

ESP-IDF can act as a WPS registrar in SoftAP mode
(`esp_wifi_ap_wps_enable` / `esp_wifi_ap_wps_start`, based on the
`wifi/wps_softap_registrar` example). The credentials handed to the device come
from the SoftAP configuration: SSID, plain-text password, WPA2-PSK with AES.
The bridge therefore runs a WPA2 SoftAP with exactly your network's SSID and
password, and re-arms the push-button window every two minutes until a device
is paired.

## License

[MIT](LICENSE)
