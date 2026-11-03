# 🔥 CloeSmart: ESP32 Stove Controller for MicroNova boards
An intelligent, Telegram-based stove control system powered by ESP32 and FreeRTOS, written for MicroNova boards (and all boards having a dry contact for an external Thermostat). 
It manages scheduled ignition (Crono), power modulation, and a "kickstart" safety system to prevent accidental shutdowns during maintenance phases.
It can be managed remotely with Telegram and locally through a web interface served by the ESP32 itself, without any Internet connection.

## 🚀 Key Features
* **FSM (Finite State Machine):** Robust state management including `STATE_OFF`, `STATE_WORK`, `STATE_MODULATING` and `KICKSTART`.
* **Advanced Crono:** Daily scheduling for power ON/OFF saved in non-volatile memory via ESP32 Preferences.
* **Anti-Cooldown Safety:** Automatic "Pulse" system during modulation to keep the stove active without overheating.
* **Local Web Interface:** A responsive web UI and HTTP API served directly by the ESP32. It works on the local network even when the Internet connection is down.
* **Alexa Voice Control (Local):** Native Philips Hue Bridge emulation via Espalexa. Alexa discovers "Stufa" as a standard Hue light on the LAN. No cloud, no Skill, no account linking. Voice commands: "Alexa, accendi Stufa" / "Alexa, spegni Stufa".
* **Firmware Update over HTTP:** Upload a new `firmware.bin` from the web UI or with `curl`, without a USB cable. The update is manual and protected by the administrator password.
* **Multi-Core Execution:** Asynchronous handling with Core 0 dedicated to Telegram, the web server and WiFi, and Core 1 for physical relay control.
* **Access Security:** Telegram whitelist with real-time authorization requests; HTTP Basic authentication for the local web interface.

---

## 🛠 Initial Setup

### 1. Secret Management
The project uses a `secrets.h` file for sensitive credentials.
1. Locate `include/secrets.h.example`.
2. **Duplicate it** and rename it to `include/secrets.h`.
3. Fill in your WiFi credentials, your Telegram Bot Token and a strong `DEVICE_PASSWORD`.
   `DEVICE_PASSWORD` protects the local web interface, its HTTP API and the firmware upload endpoint. If it is left empty, the web server does not start.

### 2. Localization
The system supports multiple languages via `include/localization.h`, which defines both the Telegram messages and the command names (`CMD_ON`, `CMD_OFF`, `CMD_STATUS`).

* `include/localization.h.example` contains the English defaults (`/on`, `/off`, `/status`) used in this README.
* `include/localization.h` contains the Italian version (`/accendi`, `/spegni`, `/stato`).

Copy the example to `include/localization.h` and customize it as needed. The web interface, the HTTP API and Telegram all use the command names defined in the active `localization.h`, so they always stay consistent.

### 3. Firmware Configuration
Before flashing the ESP32, you **must** review the `include/config.h`. These parameters act as the core logic of the system and should be adjusted to match your specific hardware and stove model:

* **RELAY_PIN**: Default is `2`. Ensure this matches the physical GPIO connected to your relay module.
* **TEMP_PIN**: Default is `4`. Ensure this matches the physical GPIO connected to your temp sensor.
* **BUTTON_PIN**: Default is `5`. Ensure this matches the physical GPIO connected to your manual override button.
* **AUTO_OFF_DELAY**: Default is `10 * 60000` (10 minutes). This is the "Modulation" timeout of your stove. **Verify this value on your stove's technical menu** (often called "Standby Delay" or "Mantenimento") and adjust accordingly.
* **KICKSTART_DURATION**: Default is `30000` (30 seconds). This defines how long the relay closes to "wake up" the stove and reset its internal shutdown timer.
* **USE_STATIC_IP**: Default is `0` (DHCP). Set it to `1` to apply the static `LOCAL_IP`, `GATEWAY`, `SUBNET`, `PRIMARY_DNS` and `SECONDARY_DNS` already defined in `config.h`. The static configuration is optional: leave it at `0` if your router assigns addresses via DHCP.
* **HOSTNAME**: Default is `"cloesmart"`. It is sent to the router as the DHCP hostname and used by mDNS as `cloesmart.local`.
* **WEB_PORT**: Default is `8080`. Port of the local web interface and HTTP API. Port 80 is reserved for Hue Bridge emulation (Alexa).
* **WEB_AUTH_USER**: Default is `"admin"`. HTTP Basic authentication user.
* **FW_VERSION**: Firmware version shown in `/status` (or the localized status command), in the web UI and in the API status response.

## 🤖 Bot Creation & Security

### Creation via @BotFather
1. Search for **@BotFather** on Telegram.
2. Send `/newbot` and follow the instructions to get your **API Token**.
3. Use `/setcommands` to configure the quick menu:
   * `on - Turn on the stove`
   * `off - Turn off the stove`
   * `status - Check status and timers`
   * `set_temp - Set target temperature`
   * `crono_on - Activate hourly schedule`
   * `crono_off - Deactivate hourly schedule`
   * `set_on - Set ON time`
   * `set_off - Set OFF time`
   

### Retrieve your Chat ID (Secure Method)
Do not use third-party "ID bots". Use the official Telegram API via your browser:
1. Open a chat with your new bot and press **Start**.
2. Write a message
3. Paste this URL into your browser: 
   `https://api.telegram.org/bot<YOUR_BOT_NAME>/getUpdates`
4. Look for the `"id":` field inside the `"from"` object. That is your **CHAT_ID_VAL** for `secrets.h`.

---

## 🏗 Installation (PlatformIO)
1. Clone or download this repository.
2. Ensure your `.gitignore` includes `.pio/` and `.vscode/`.
3. Open the folder with VS Code + PlatformIO.
4. The `platformio.ini` file automatically handles the external dependencies:
   * `UniversalTelegramBot`
   * `ArduinoJson`
   * `ezTime`
   * `OneWire` / `DallasTemperature`
   * `Espalexa`
5. Build and flash the first time over USB:
   ```bash
   pio run -e esp32dev -t upload
   ```
   The `board_upload.before_reset = usb_reset` option is required by the ESP32-C3 USB-Serial/JTAG interface.
  Build flags `ARDUINO_USB_CDC_ON_BOOT=1` and `ARDUINO_USB_MODE=1` are set in `platformio.ini` to enable USB CDC serial on boot.
6. Subsequent updates can be performed over the local network from the web interface, without a cable.

---

## 🌐 Local Web Interface

The ESP32 serves a web interface and an HTTP API on port `8080` (configurable with `WEB_PORT`). Port 80 is reserved for the Philips Hue Bridge emulation used by Alexa. No Internet connection is required: as long as the local network is working, the interface is reachable.

* URL: `http://<device-ip>:8080/`
* mDNS alias: `http://cloesmart.local:8080/` (supported by most desktop browsers; some Android devices may not resolve `.local`, so use the IP shown in `/status`)
* DHCP hostname: `cloesmart`

The web interface is protected by HTTP Basic authentication:

* User: `WEB_AUTH_USER` (`admin` by default)
* Password: `DEVICE_PASSWORD` from `include/secrets.h`

If `DEVICE_PASSWORD` is empty, the web server does not start (fail-closed) and an error is logged.

> ⚠️ HTTP Basic authentication is sent in clear text. Use the interface only on your local network and never expose port 80 to the Internet. For remote access, use Telegram or a VPN.

### Supported commands

The web interface exposes exactly the same commands as Telegram. The names below are the English defaults from `localization.h.example`; with the Italian localization they are `/accendi`, `/spegni` and `/stato`.

| Command | Description |
| :--- | :--- |
| `/on` | Turn the stove ON |
| `/off` | Turn the stove OFF |
| `/status` | Show status, schedule, time, firmware version and IP |
| `/crono_on` | Enable the daily schedule |
| `/crono_off` | Disable the daily schedule |
| `/set_on HH:MM` | Set the schedule ON time |
| `/set_off HH:MM` | Set the schedule OFF time |
| `/set_temp N` | Set the target temperature (10-30 °C) |

All commands share the same implementation (`processCommand()`), so behaviour is identical across Telegram and HTTP. The web interface buttons automatically use the command names from the active `localization.h`.

### HTTP API

The API accepts the same command strings (port 8080):

```bash
# Status as JSON
curl -u admin:'YOUR_PASSWORD' http://cloesmart.local:8080/api/status

# Send a command (form encoded)
curl -u admin:'YOUR_PASSWORD' -d "cmd=/on" http://cloesmart.local:8080/api/command

# Set the target temperature
curl -u admin:'YOUR_PASSWORD' -d "cmd=/set_temp 21.5" http://cloesmart.local:8080/api/command

# Reboot device
curl -u admin:'YOUR_PASSWORD' -X POST http://cloesmart.local:8080/api/reboot
```

`GET /api/status` returns JSON with English keys: `state`, `enabled`, `temperature_c`, `target_c`, `crono_enabled`, `crono_on`, `crono_off`, `time`, `uptime_s`, `version`, `ip`, `rssi`.

`POST /api/command` accepts either a form field `cmd` or a JSON body such as `{"cmd":"/status"}`. It returns:

```json
{"ok":true,"response":"..."}
```

`POST /api/reboot` restarts the ESP32 (useful to restart Alexa discovery).

---

## ⬆️ Firmware Update over HTTP

Firmware updates are **manual** and can be performed entirely over the local network, without a USB cable.

1. Build the firmware:
   ```bash
   pio run -e esp32dev
   ```
2. Make sure the stove is **OFF**. The update endpoint refuses to start while the stove is enabled.
3. Upload the application image (`.pio/build/esp32dev/firmware.bin`):

   From the web interface: open the device page, choose `firmware.bin` in the **Firmware update** section and press **Upload and reboot**.

   From a terminal:
   ```bash
   curl -u admin:'YOUR_PASSWORD' \
        -F "update=@.pio/build/esp32dev/firmware.bin" \
        http://cloesmart.local/update
   ```

4. The device verifies the image with `Update.end()`, responds `OK`, and reboots automatically.

Notes:

* Use `firmware.bin`, not the merged factory image.
* The partition table contains two OTA application slots, so an interrupted upload does not destroy the running firmware.
* During the upload the relay is forced OFF and the schedule is suspended.
* There is no automatic rollback: if a newly flashed firmware cannot connect to WiFi, USB recovery is required.
* Firmware upload is protected by the same HTTP Basic authentication as the rest of the interface; there is no separate OTA password.

## 🗣️ Alexa Voice Control (Local, No Cloud)

The device emulates a **Philips Hue Bridge** on port 80 using the **Espalexa** library. Alexa discovers the device natively on the LAN — **no cloud account, no Skill, no Internet required**.

### Setup
1. Ensure the device is on the same LAN as your Echo/Alexa app.
2. Open the Alexa app → **Dispositivi** → **+** → **Aggiungi dispositivo** → **Altro** → attendi 60–90 secondi.
3. Alexa troverà "**Stufa**" come luce Hue.
4. Comandi vocali: **"Alexa, accendi Stufa"** / **"Alexa, spegni Stufa"**.

### Technical Details
- **Bridge emulation**: Espalexa (port 80) → `/description.xml`, `/api/<user>/lights`, `/api/<user>/lights/<id>/state`
- **SSDP discovery**: Dedicated FreeRTOS task (`taskHueSSDP`) on multicast 239.255.255.250:1900
- **Device exposed**: "Stufa" (on/off switch, mapped to `CMD_ON`/`CMD_OFF`)
- **UUID stabile**: `uuid:2f402f80-da50-11e1-9b23-aca704b7f6e0`
- **Endpoints Alexa**:
  - `GET /description.xml` — Bridge description
  - `GET /api/<user>/lights` — Lista luci
  - `PUT /api/<user>/lights/<id>/state` — `{"on":true/false}`

> ⚠️ Porta 80 riservata al bridge Hue. L'interfaccia web è su porta 8080. Se la scansione Alexa non trova il dispositivo, ripeti la scansione "Altro" 2-3 volte.

## 🔌 Hardware Connection & Logic

### 1. Connection Schema
The system acts as an Intermediary: **ESP32 -> Relay -> External Thermostat Port**.
* Connect **ESP32 PIN 2** to the Relay module signal input.
* Connect **ESP32 GND** to the Relay module ground (GND) to ensure a common reference.
* Connect the Relay's **Normally Open (NO)** and **Common (COM)** terminals to the stove's external thermostat input (dry contact).
* Connect OneWire temp sensor to pin 4 (optional but if you don't, comment initThermometer() and taskThermometer in setup() in main.cpp)
* Connect switcher to pin 1 (optional but if you don't, comment initSwitcher() in setup() in main.cpp)

#### Component Connections

##### 1.1 Relay Module (Stove Control)
* **VCC (+):** RED wire → **5V** Pin
* **GND (-):** BLACK wire → **G** Pin
* **IN (Signal):** GREEN wire → **GPIO 2**

##### 1.2 Temperature Probe (DS18B20)
* **VCC:** RED wire → **3.3V** Pin
* **GND:** BLACK wire → **G** Pin
* **DATA:** YELLOW wire → **GPIO 4**
* **Note:** A **5.1kΩ pull-up resistor** must be soldered between the **3.3V** pin and **GPIO 4**.

##### 1.3 Capacitive Touch Sensor (TTP223)
* **VCC:** RED wire → **5V** Pin (Shared with Relay)
* **GND:** BLACK wire → **G** Pin (Shared with others)
* **I/O (Signal):** [Chosen Color] wire → **GPIO 1**

#### Pinout Summary Table (Right Side)

Following the physical layout of the ESP32-C3 SuperMini (USB-C port at the top), use this sequence for soldering:

| Physical Pin | Component / Wire | Action |
| :--- | :--- | :--- |
| **5V** | Relay VCC + Touch VCC | Solder both RED wires here |
| **G (GND)** | Relay, Probe, and Touch GND | Twist all BLACK wires and solder here |
| **3.3V** | Probe VCC + 5.1k Resistor leg | Probe RED wire + Resistor leg |
| **4 (GPIO 4)** | Probe DATA + 5.1k Resistor leg | Probe YELLOW wire + Resistor leg |
| **3 (GPIO 3)** | *EMPTY* | Reserved |
| **2 (GPIO 2)** | Relay Signal | Stove trigger (Internal LED linked) |
| **1 (GPIO 1)** | Touch Signal | Manual override switch |
| **0 (GPIO 0)** | *EMPTY* | Reserved |

#### Assembly Best Practices

* **Common Rails:** Since the SuperMini has limited pins, twist the multiple GND (black) and 5V (red) wires together and "tin" them with solder before inserting them into the PCB holes.
* **Resistor Placement:** To keep the build compact, solder the 5.1k resistor flat against the board between the 3.3V and GPIO 4 pins before attaching the probe wires.
* **Mechanical Stability:** * Solder all wires directly to the board (avoid headers/pins) for better resistance to stove vibrations.
    * After testing, apply a drop of **hot glue** over the solder joints to act as "strain relief."
* **Enclosure:** Mount the components on a rigid plastic base (e.g., Polyethylene) using **VHB 5952F tape** or hot glue to ensure the USB-C port remains aligned with the enclosure opening.

### 2. Stove Configuration (Master/Slave Logic)
To allow the ESP32 to take full control, the stove must be configured as follows:
* **Target Temperature:** Set to the minimum (e.g., **7°C**).
* **Standby Mode:** Must be set to **ON**.
* **Internal Chrono:** Must be **DISABLED**.

Check your stove manual to be sure these params are valid for your stove.

### 3. Operational Behavior
Once configured, the ESP32 dictates the stove's behavior via the relay:
* **Relay Open (Stove OFF/Modulating):** The stove enters "Modulation" mode because the low target temperature (7°C) is reached. After the timeout set in the technical settings (typically **10 minutes**), the stove will perform its shutdown cycle.
* **Relay Closed (Stove ON/Work):** The ESP32 overrides the internal thermostat, forcing the stove into "Work" mode. From this moment, the ESP32 logic (including the Anti-Shutdown Pulse) manages the state.

## 🧭 Network Behaviour and Fallbacks

* **Internet available:** Telegram works as the remote control.
* **Internet down, local network up:** the web interface and HTTP API keep working; Telegram is unavailable until the WAN connection returns.
* **Local network down:** the physical button remains the fallback. Hold it for `BUTTON_HOLD_MS` (2 seconds by default) to toggle the stove.
* **Address stability:** DHCP is the default. For a stable address without a static IP, configure a DHCP reservation on your router. If you prefer a fixed address on the device, set `USE_STATIC_IP` to `1`.

### mDNS and hostname

The device sets the DHCP hostname `cloesmart` and starts mDNS for `cloesmart.local`:

* `http://cloesmart.local/` works on most desktop systems and iOS. Some Android browsers do not resolve `.local` addresses reliably.
* `http://cloesmart/` (without `.local`) works only if your router registers DHCP client names in its local DNS.
* `http://<device-ip>/` always works; the current IP is shown in the web interface and by `/status` (or the localized status command).

## 📄 License

MIT License

Copyright (c) 2026

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.



------

*Enjoy your smart heat!* 🔥
