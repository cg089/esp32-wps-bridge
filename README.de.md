# WPS-Brücke für ESP32

[English](README.md) · **Deutsch**

Manche Geräte lassen sich nur per WPS ins WLAN bringen, aber viele Access
Points (zum Beispiel UniFi) bieten kein WPS. Dieser ESP32 schließt die Lücke:
Er sendet kurzzeitig **dieselbe SSID wie dein echtes Netz**, bietet WPS per
Tastendruckverfahren (PBC) an und übergibt dem Gerät WLAN-Name und Passwort.
Danach verbindet sich das Gerät selbstständig mit deinem echten Access Point,
und der ESP kann abgesteckt werden.

Beispiel: eine smarte Waschmaschine, die sich nur per WPS anmelden lässt, in
einem Netz, dessen UniFi-Access-Points kein WPS können.

**Im Alltag genügt Einstecken.** Sind einmal Zugangsdaten gespeichert, geht der
ESP bei jedem Einschalten ohne Tastendruck in den Kopplungsmodus.

## Schnellstart

### 1. Firmware flashen (einmalig)

Lade `wps-bridge-esp32-<Version>-merged.bin` von der Seite
[Releases](../../releases) herunter. Das ist ein einzelnes Abbild für einen
klassischen ESP32 (z. B. ESP32-DevKitC / WROOM-Boards), das an die
Flash-Adresse `0x0` geschrieben wird.

> Das Flashen des Abbilds löscht auch gespeicherte Einstellungen (den
> NVS-Bereich).

**Variante A – im Browser (Chrome oder Edge, nichts zu installieren):**
<https://espressif.github.io/esptool-js/> öffnen, *Connect* klicken, den
seriellen Port wählen, als Flash-Adresse `0x0` eintragen, die `.bin`-Datei
auswählen und *Program* klicken.

**Variante B – esptool:**

```bash
pip install esptool
```

```bash
esptool --chip esp32 --baud 460800 write-flash 0x0 wps-bridge-esp32-v1.0.0-merged.bin
```

Hinweise: Unter Linux braucht dein Benutzer Zugriff auf den seriellen Port
(Gruppe `dialout`). Hängt die Verbindung bei „Connecting…“, halte die
**BOOT**-Taste des Boards gedrückt, bis es weitergeht.

### 2. Einrichten (einmalig)

1. ESP an USB-Strom stecken. Die LED blinkt doppelt.
2. Mit Handy oder Laptop das WLAN **`WPS-Bridge-Setup`** verbinden, Passwort
   **`wps-setup`**. Die Einrichtungsseite öffnet sich von selbst, sonst
   <http://192.168.4.1> aufrufen.
3. SSID und Passwort deines echten WLANs eintragen, ein eigenes Passwort für das
   Setup-WLAN vergeben und auf *Speichern & koppeln* tippen. Die Seite gibt es
   auf Deutsch und Englisch (Umschalter oben rechts).

### 3. Gerät koppeln

ESP in die Nähe des Geräts stecken, am Gerät WPS starten und warten, bis es
gekoppelt ist. Dann leuchtet die LED dauerhaft, und der ESP schaltet sein WLAN
ab. Jetzt kannst du ihn abziehen.

## Verhalten

| LED | Bedeutung |
|---|---|
| Doppelblinken | Setup-WLAN offen |
| langsames Blinken | koppelbereit |
| dauerhaft an | Gerät gekoppelt, WLAN des ESP ist aus |
| schnelles Flackern | Taste lange genug gehalten, jetzt loslassen |

Die **BOOT-Taste** (GPIO 0) brauchst du nur in Sonderfällen und nur, solange
der ESP läuft:

- 3 Sekunden halten, dann loslassen: Setup-WLAN öffnen
- kurz drücken: Neustart (weiteres Gerät koppeln oder Setup verlassen)

BOOT nicht beim Einstecken gedrückt halten, das startet den Flash-Modus des
Chips.

Ohne gespeicherte Zugangsdaten startet der ESP im Setup. Ein Setup mit
gespeicherten Zugangsdaten kehrt nach 10 Minuten ohne Aktivität zur Kopplung
zurück. Im Kopplungsmodus läuft weder ein Webserver noch ein DHCP-Server.

## Gehäuse zum 3D-Drucken

Im Ordner [`gehaeuse/`](gehaeuse/) liegt ein druckbares Gehäuse für
38-Pin-ESP32-DevKits mit Micro-USB: Die BOOT-Taste lässt sich von außen
bedienen, die LED ist durch den Deckel sichtbar, und oben ist „WPS BRIDGE“
eingraviert. Dabei sind STL-Dateien und eine parametrische OpenSCAD-Quelle.
Die Boards unterscheiden sich, also vor dem Druck die Maße prüfen: siehe
[Anleitung zum Gehäuse](gehaeuse/README.de.md).

## Voraussetzungen und Grenzen

- Für die SSID muss 2,4 GHz aktiv sein.
- Das Netz muss WPA2 erlauben (WPA2 oder WPA2/WPA3-Mischbetrieb). WPS übergibt
  dem Gerät WPA2-PSK-Daten; reine WPA3-Netze funktionieren nicht.
- Das Passwort braucht 8–63 ASCII-Zeichen, die SSID darf bis zu 32 Byte lang
  sein.
- Kanäle 1–13 (der Ländercode ist in `main/wps_mode.c` fest auf `DE` gesetzt).
- Gibt es ein eigenes IoT-WLAN, trag dessen Zugangsdaten ein: Dort landet dann
  das Gerät.

## Sicherheit

- Solange der ESP im Kopplungsmodus ist, kann **jedes WPS-Gerät in Funkreichweite
  das WLAN-Passwort abholen**. Den ESP nur zum Koppeln einstecken.
- Das Passwort liegt unverschlüsselt im Flash des ESP.
- Das Standard-Setup-Passwort `wps-setup` ist öffentlich. Wer es kennt und beim
  Einrichten mitschneidet, kann deine Eingaben lesen, auch das WLAN-Passwort.
  Ein eigenes Setup-Passwort wirkt ab dem nächsten Öffnen des Setups.

## Stand

Gebaut und getestet mit ESP-IDF v6.1.1 auf einem ESP32-WROOM-DevKit. Ein
Linux-Laptop (`wpa_cli wps_pbc`) wurde erfolgreich gekoppelt und war danach mit
dem echten Access Point verbunden. Andere WPS-Clients (Haushaltsgeräte, Drucker)
sind noch nicht getestet; melde deine Erfahrungen gern als Issue.

## Aus dem Quelltext bauen

Benötigt [ESP-IDF](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/get-started/)
v6.1 (die Registrar-Option `CONFIG_ESP_WIFI_WPS_SOFTAP_REGISTRAR` steht in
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

LED- und Tasten-GPIO lassen sich mit `idf.py menuconfig` → „WPS-Bruecke“ ändern
(Standard: LED 2, Taste 0). Ein einzelnes Abbild wie die Release-Datei entsteht
mit `idf.py merge-bin -o wps-bridge-merged.bin`.

Tests für den hardwareunabhängigen Code am PC:

```bash
gcc -Wall -Wextra -Werror -fsanitize=address,undefined -Imain test/test_host.c main/validate.c main/dns_reply.c -o /tmp/wpsb_test && /tmp/wpsb_test
```

Hinweis: Code-Kommentare und serielles Log sind auf Deutsch.

## So funktioniert es

ESP-IDF kann im SoftAP-Modus als WPS-Registrar arbeiten
(`esp_wifi_ap_wps_enable` / `esp_wifi_ap_wps_start`, nach dem Beispiel
`wifi/wps_softap_registrar`). Die Zugangsdaten für das Gerät stammen aus der
SoftAP-Konfiguration: SSID, Passwort im Klartext, WPA2-PSK mit AES. Die Brücke
betreibt deshalb einen WPA2-SoftAP mit exakt SSID und Passwort deines Netzes und
öffnet das Tastendruck-Fenster alle zwei Minuten neu, bis ein Gerät gekoppelt
ist.

## Lizenz

[MIT](LICENSE)
