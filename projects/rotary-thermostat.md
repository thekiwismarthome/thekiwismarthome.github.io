---
title: nESP rotary thermostat
description: A redesigned thermostat for Home Assistant on a 2.1 inch round rotary display, built with ESPHome and LVGL. Try it in the browser, then install it.
---

# nESP rotary thermostat

A thermostat for a heat pump or air conditioner on a **2.1 inch round rotary display**, redesigned from the ground up. Turn the knob to set the temperature, press it for a ring menu, hold it to switch on or off. It runs ESPHome and works with any Home Assistant `climate` entity.

<div class="kh-meta">
  <a class="primary" href="/downloads/rotary-thermostat.zip" download>Download (.zip)</a>
  <a href="/demos/rotary-thermostat/" target="_blank">Demo full screen</a>
  <a href="#install">How to install</a>
</div>

## Try it

Turn the dial with your mouse wheel or by dragging around it. Click to press, and keep holding to hold.

<DemoFrame src="/demos/rotary-thermostat/" :height="620" title="nESP rotary thermostat demo" />

This is a browser copy of the screens and controls with a pretend house behind it. It is not the firmware itself.

## The screens

These pictures are drawn by the firmware's own screen code.

<div class="kh-screens">
  <figure><img src="/images/rotary-thermostat/heating.webp" alt="Orange dial reading Heating to 23 degrees, room 18.2 degrees"><figcaption>Heating</figcaption></figure>
  <figure><img src="/images/rotary-thermostat/cooling.webp" alt="Blue dial reading Cooling to 20 degrees, room 25.8 degrees"><figcaption>Cooling</figcaption></figure>
  <figure><img src="/images/rotary-thermostat/menu.webp" alt="Ring of eight icons around the edge with Mode selected"><figcaption>Menu</figcaption></figure>
  <figure><img src="/images/rotary-thermostat/fan.webp" alt="Five segments showing fan speed set to Medium"><figcaption>Fan speed</figcaption></figure>
  <figure><img src="/images/rotary-thermostat/boost.webp" alt="Dial reading Boosting to 25 degrees with 20 minutes left"><figcaption>Boost</figcaption></figure>
  <figure><img src="/images/rotary-thermostat/timer.webp" alt="Sleep timer set to 45 minutes"><figcaption>Sleep timer</figcaption></figure>
  <figure><img src="/images/rotary-thermostat/off.webp" alt="Grey screen showing 18.2 degrees inside and Hold to turn on"><figcaption>Off</figcaption></figure>
  <figure><img src="/images/rotary-thermostat/clock.webp" alt="Clock reading 12:41 with twelve hours of weather around the edge"><figcaption>Clock and forecast</figcaption></figure>
</div>

## Controls

| Do this | What happens |
|---|---|
| **Turn** | Changes the target temperature. While the system is off it does nothing, so a bumped knob never starts the aircon. |
| **Press** | Opens the menu. Turn to move around the ring, press to choose. |
| **Press and hold** | Switches on or off. A white ring fills while you hold. |
| **Hold longer, when locked** | Unlocks the child lock. |
| **Any touch while the clock is showing** | Wakes the screen without changing anything. |

## What it does

- **Colour tells you the mode:** orange for heat, blue for cool, purple for auto, amber for dry. While it is working, light flows along the dial from the room temperature to your target.
- **Boost:** fan on max and two degrees further for 20 minutes, then everything goes back.
- **Sleep timer:** switches off after up to three hours.
- **Child lock:** the knob does nothing until you hold it.
- **Clock and forecast:** after 45 seconds it shows the time, with the next 12 hours of weather around the edge.
- **Light ring:** the 13 LEDs follow what the system is doing. Screen and LEDs dim from 10 pm to 7 am.
- **Vibration:** off, light, medium or strong, set from the knob or from Home Assistant.
- **Bluetooth proxy:** it also extends Home Assistant's Bluetooth range.

## What you need

| Part | Notes |
|---|---|
| **Smart Panlee ZX2D10GE01R-V4848** | A 2.1 inch round rotary screen, 480 by 480, with a push-turn knob, vibration motor and 13 RGB LEDs. It has an ESP32-S3 with 16 MB flash and 8 MB PSRAM on board. [Datasheet](https://github.com/thekiwismarthome/Rotary-Display-Thermostat-ZX2D10GE01R-V484/blob/main/ZX2D10GE01R-V4848-Datasheet.pdf). |
| **ESPHome** | Built and tested with 2026.11.2. |
| **A `climate` entity** | Your heat pump or air conditioner in Home Assistant. |
| **A `weather` entity** | For the outside temperature and the clock screen. |
| **A USB cable** | For the first install. |

## Install

1. **Download** the zip below. The one file you need is `nesp-thermostat.yaml`.
2. **Create a device** in ESPHome Device Builder, replace its configuration with the contents of that file, and save.
3. **Add your secrets** in ESPHome:

   ```yaml
   wifi_ssid: "YourWiFiName"
   wifi_password: "YourWiFiPassword"
   ota_password: "a-password-of-8-or-more-characters"
   api_encryption: "a-32-byte-base64-key"   # openssl rand -base64 32
   ```

4. **Change the settings** at the top of the file:

   | Setting | What to put |
   |---|---|
   | `static_ip`, `gateway`, `dns` | A free address for the thermostat, and your router and DNS server |
   | `climate_entity` | Your thermostat, for example `climate.living_room` |
   | `weather_entity` | Your weather entity |
   | `temp_min`, `temp_max`, `temp_step` | Match your climate entity |
   | `name`, `friendly_name`, `device_name` | What to call it |

5. **Install over USB** the first time. After that, updates can go wirelessly.
6. **Add it to Home Assistant**, then open **Settings → Devices & services → ESPHome**, choose **Configure** on the thermostat and turn on **Allow the device to perform Home Assistant actions**. Without this the knob cannot change anything.

### Check these match your system

- **Modes.** The thermostat sends `cool`, `heat`, `auto`, `dry` and `off`.
- **Fan speeds.** It sends `auto`, `quiet`, `low`, `med`, `high` and `super high`. If your climate entity uses other names, search the file for `fan_key` and change them there.
- **Forecast ring.** It reads a `forecast_hourly` attribute on the weather entity, which the New Zealand MetService integration provides. Many weather integrations do not, and then the clock shows without the ring.

### Add a second Wi-Fi network

It joins whichever of the two has the stronger signal when it starts or reconnects. Both need to be on the same network as Home Assistant. Replace the top of the `wifi:` section with this, and add `wifi_ssid_2` and `wifi_password_2` to your secrets. Leave the `ap:` lines below it as they are.

```yaml
wifi:
  networks:
    - ssid: !secret wifi_ssid
      password: !secret wifi_password
      manual_ip: &lan
        static_ip: ${static_ip}
        gateway: ${gateway}
        subnet: 255.255.255.0
        dns1: ${dns}
    - ssid: !secret wifi_ssid_2
      password: !secret wifi_password_2
      manual_ip: *lan
```

## If something goes wrong

| Problem | Try this |
|---|---|
| The screen says **Waiting for Home Assistant** | It is not connected. Check the Wi-Fi signal where it is sitting. Next to a computer can be surprisingly bad, so try powering it from a phone charger near an access point. |
| Turning the knob changes nothing in Home Assistant | Turn on **Allow the device to perform Home Assistant actions** (step 6). |
| **Failed to open serial port** when installing from Linux | Run `sudo usermod -aG dialout $USER`, then log out and back in. |
| The vibration is too strong | Choose **Vibration** in the knob menu. |

## Download

<Downloads slug="rotary-thermostat" title="nESP rotary thermostat" />

You only need the source files if you want to change the screens. They are drawn in `nesp_ui.h`; run `python3 build.py` to put it back together with `thermostat.yaml` into the single file ESPHome installs.

## Wiring

These come built into the display board, so there is nothing to wire. They are here for reference.

| Part | Pin |
|---|---|
| Backlight (PWM) | GPIO38 |
| RGB LED ring, 13 WS2812 | GPIO4 |
| Push button | GPIO3 |
| Rotary encoder A and B | GPIO6 and GPIO5 |
| Vibration motor | GPIO7 |
| Display SPI clock and data | GPIO47 and GPIO41 |
| Display chip select, DE, VSYNC, HSYNC, pixel clock | GPIO21, 39, 48, 40, 45 |

## Other rotary builds

- **[The previous version](https://github.com/thekiwismarthome/Rotary-Display-Thermostat-ZX2D10GE01R-V484).** The earlier thermostat config, with two zone controls and a weather screen. It started from [velijv/nesp](https://github.com/velijv/nesp), which is for the 2.4 inch screen.
- **[Rotary display clock, heat pump and light dimmer](https://github.com/thekiwismarthome/Rotary-Display-Clock-HeatPump-LightDimmer).** A clock face with heat pump and light dimmer pages on the same display. Still being developed. It expects a `common.yaml` with your Wi-Fi, API and OTA settings, which is not included.

<Downloads slug="rotary-clock" title="Rotary clock, heat pump and light dimmer" />
