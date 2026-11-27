# ESP32 LDR to MQTT: live light sensor demo

An ESP32 reads a light-dependent resistor (LDR), prints the value to the Serial Monitor, and publishes it over Wi-Fi to an MQTT broker as JSON. It also listens for `on` / `off` commands that switch the on-board LED.

Built for the webinar *The Future of Embedded Systems & IoT*.

```
LDR + ESP32  --Wi-Fi-->  MQTT broker  -->  any MQTT client or dashboard
     ^                                              |
     +-------------- "on" / "off" command ----------+
```

## What is in this repo

| Path | What it is |
|---|---|
| `esp32_ldr_mqtt/esp32_ldr_mqtt.ino` | The Arduino sketch |
| `docs/circuit-diagram.png` | Wiring diagram (also as `circuit-diagram.svg`) |

## Circuit

![Circuit diagram: LDR from 3V3 to GPIO 34, with a 10k resistor from GPIO 34 to GND](docs/circuit-diagram.png)

The LDR and a 10k resistor form a **voltage divider**. The voltage at GPIO 34 rises when it is bright and falls when it is dark.

| From | To |
|---|---|
| ESP32 **3V3** | one leg of the **LDR** |
| other leg of the **LDR** | **GPIO 34** and one leg of the **10 kΩ resistor** |
| other leg of the **10 kΩ resistor** | ESP32 **GND** |

**Parts:** ESP32 dev board, USB data cable, LDR, 10 kΩ resistor, breadboard and jumper wires.

**Using an LDR module (3 or 4 pins)?** Connect VCC to 3V3, GND to GND and AO (analog out) to GPIO 34. No resistor is needed.

**Pin choice:** use an ADC1 pin (GPIO 32, 33, 34, 35, 36 or 39). ADC2 pins stop working while Wi-Fi is on.

## Setup

1. Install the **Arduino IDE 2.x**, then install the board package **esp32 by Espressif Systems** (Boards Manager).
2. Install the library **PubSubClient** by Nick O'Leary (Library Manager).
3. Open `esp32_ldr_mqtt/esp32_ldr_mqtt.ino` and edit the settings at the top:
   ```cpp
   const char* WIFI_SSID  = "YOUR_WIFI_NAME";      // 2.4 GHz only
   const char* WIFI_PASS  = "YOUR_WIFI_PASSWORD";
   const char* TOPIC_DATA = "CHANGE-ME-unique-prefix/light";
   const char* TOPIC_CMD  = "CHANGE-ME-unique-prefix/cmd";
   ```
   Use your own unique prefix in both topics.
4. Select **Tools > Board > ESP32 Dev Module** and the correct **Port**, then click **Upload**. If it hangs on "Connecting...", hold the BOOT button.
5. Open **Tools > Serial Monitor** and set the baud rate to **115200**.

## What you should see

Serial Monitor, every 2 seconds:

```
Wi-Fi connecting...
MQTT connected
{"light_pct":63,"raw":2580}
```

Cover the LDR with your finger and the number drops. Shine a phone torch on it and the number rises.

## Check it on the broker

Use the HiveMQ web client at `hivemq.com/demos/websocket-client`:

1. Set Port to **8884** and leave SSL ticked, then click **Connect**.
2. Subscribe to your `.../light` topic. A message arrives every 2 seconds.
3. Publish `on` or `off` (lowercase) to your `.../cmd` topic. The on-board LED switches and the Serial Monitor prints `Command received`.

## Settings

| Setting | Default |
|---|---|
| Broker | `broker.hivemq.com`, port `1883` |
| LDR pin | GPIO 34 |
| LED pin | GPIO 2 |
| Publish interval | 2000 ms |
| Message | `{"light_pct":0-100,"raw":0-4095}` |

## Troubleshooting

| Symptom | Fix |
|---|---|
| Nothing in the Serial Monitor | Set 115200 baud, check the port, and use a data cable (not charge-only). |
| Stuck on "Wi-Fi connecting..." | Wrong credentials or a 5 GHz network. Try a phone hotspot. |
| `MQTT failed, state=-2` | The broker is unreachable. Check the internet connection. |
| Value is always 0 or always 4095 | LDR or resistor not connected, wrong pin, or a wire is loose. |
| Value goes down in bright light | Swap the LDR and the resistor, or use `100 - pct` in the sketch. |
| Messages do not arrive in the client | Topic names must match exactly, including case. |
| LED ignores commands | The command must be exactly `on` or `off`. Check `LED_PIN`. |
| Upload fails with "device not functioning" | Close the Serial Monitor, try another cable, install the CH340 or CP210x driver. |

## How it works

- `readLightRaw()` averages 16 `analogRead` samples (0 to 4095) to smooth noise, and `map()` turns that into a 0 to 100 percentage.
- The sensor loop runs on a timer, so readings always print to the Serial Monitor even if Wi-Fi or MQTT is down.
- Wi-Fi and MQTT reconnect every 5 seconds without blocking, and the sketch publishes only when connected.
- The sketch subscribes to the command topic and calls `onMessage()` for each incoming message.

## Security

- `broker.hivemq.com` is a **public** broker. Anyone who knows or guesses your topic names can read your data and send commands. Use a unique prefix and send nothing private.
- Do not commit your real Wi-Fi name and password. Keep the placeholders in the repository.

## Ideas to extend it

- Add a second sensor and a second topic.
- Publish only when the light level changes by more than a threshold.
- Put the ESP32 into deep sleep between readings and measure the current.
- Move to a private broker with a username and password.

## Licence

Add a licence of your choice (for example MIT) before publishing.
