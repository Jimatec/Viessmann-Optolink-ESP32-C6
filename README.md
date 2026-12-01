# Viessmann Optolink – ESP32-C6 / Home Assistant

Local, read-only monitoring of a Vitoladens 300-T oil boiler with Vitotronic 200 KW2 (device ID `2098`). No Viessmann cloud required.

## Hardware

ESP32-C6 Super Mini, SFH487-2 IR LED, SFH309FA phototransistor, 220 Ω LED series resistor and 4.7 kΩ pull-up (5 kΩ tested). Supply: 3.3 V only. TX GPIO7 sinks LED current; RX GPIO6 connects to the collector, emitter to GND. See `hardware/` and the French technical document in `docs/`.

### Electronic schematic

![Optolink schematic](hardware/Optolink%20Schematic%20ESP32-C6.png)

### Real installation

ESP32-C6 Optolink interface with a 3D-printed enclosure installed on a Viessmann Vitotronic 200 KW2 controller.

<p align="center">
  <img src="hardware/Optolink_installed.jpg" width="450">
</p>

## Installation

1. Open `firmware/Optolink_V9_7/Optolink_V9_7.ino` in Arduino IDE with ESP32-C6 board support and PubSubClient installed.
2. Replace all `YOUR_...` placeholders and the OTA password. Keep credentials local; never commit them. Select your ESP32-C6 board and upload over USB.
3. Connect the optical head. UART: 4800 baud, 8E2, KW protocol. The firmware checks device ID 2098. Open its local IP in a browser to inspect readings.
4. Configure MQTT in Home Assistant and enable discovery. Check the discovered entity IDs before installing the dashboard.
5. Merge `home-assistant/optolink_package.yaml` into your HA packages (do not overwrite existing configuration). Add `dashboard_view.yaml` as a view in the raw dashboard editor. Check configuration and restart HA as needed.

The optional tank comparison requires an existing cumulative tank sensor `sensor.fioul_consomme_cumule`; remove tank-related meters/cards if absent. Fuel estimates use a provisional 2.9 L/h, not a calibrated measurement. Daily/monthly/yearly counters start collecting at installation. The dashboard is in French.
## Embedded web interface

The ESP32-C6 includes a built-in web server providing
direct access to the Optolink interface from any
computer, tablet or smartphone on the local network.

No Home Assistant installation or cloud service is
required to access the web interface.

### Main features

- Real-time boiler and heating circuit monitoring
- Burner and circulation pump status
- Heating curve parameters
- Vitotronic configuration and coding values
- Weekly heating schedules
- Burner operating hours and start counters
- Raw Optolink addresses and hexadecimal values
- Communication statistics and diagnostics
- Internal boiler clock monitoring
- Wi-Fi signal strength
- Password-protected OTA firmware updates

The current firmware operates in read-only mode.
Boiler settings and safety functions remain under
the control of the original Vitotronic controller.

### Web interface preview

<p align="center">
  <img src="docs/Web_interface.png" width="650"
       alt="Optolink embedded web interface">
</p>

## Home Assistant dashboard

Real-time boiler monitoring, heating regulation,
weekly schedules, fuel consumption and Optolink diagnostics.

| Regulation | Heating | Fuel consumption |
|---|---|---|
| ![Regulation](home-assistant/Dashboard_regulation.png) | ![Heating](home-assistant/Dashboard_heating.png) | ![Fuel](home-assistant/Dashboard_fuel.png) |

## Status and limitations

V9.7 firmware, V9.8 dashboard, V5 housing. Temperature, burner runtime, schedules and coding reads were tested on one KW2 installation. Some addresses remain experimental (room temperature, regulation block, internal fuel counter). The CSV describes implemented decoding, not an official manufacturer specification. No boiler register writes are implemented. Permanent day/night control is planned, not available. The 4.7 kΩ replacement and sanitized build have not been independently retested. OTA uses HTTP basic authentication; use only on a trusted local network, never expose directly to the internet.

## Français

Interface Optolink locale en lecture seule pour Vitotronic 200 KW2. Le montage, le boîtier imprimable, le firmware Arduino et les fichiers Home Assistant sont fournis. Remplacer les paramètres Wi-Fi, MQTT et OTA avant compilation. Ne jamais publier les identifiants. Le package HA est à intégrer sans écraser la configuration existante. Les entités de jauge fioul sont facultatives et nécessitent une adaptation locale. Les réglages techniques restent sur la Vitotronic ; la commande Jour/Nuit permanente reste à développer. Voir `docs/Optolink_FR.docx` et `docs/Parameter_Addresses.csv`.

# References and acknowledgments

Special thanks to the following projects and
contributors for their valuable technical work:

- [OpenV community](https://github.com/openv/openv/wiki)
  – Viessmann Optolink protocol documentation.

- [OpenV KW protocol](https://github.com/openv/openv/wiki/Protokoll-KW)
  – KW communication protocol.

- [Optolink Splitter – philippoo66](https://github.com/philippoo66/optolink-splitter)
  – Parameter addresses and technical documentation.

- [Der RC-Modellbauer](https://makerworld.com/fr/models/2606263)
  – Original 3D enclosure design.

## Publication / Licence

License and credits

Software

The original Arduino firmware and Home Assistant configuration are released under the MIT License.

Copyright (c) 2026 Jimatec.

3D printed enclosure

The enclosure is based on the original design by Der RC-Modellbauer:

ESPHome Optolink 3D printed case for Viessmann

Modified by Jimatec for the ESP32-C6 Super Mini.

The original and modified 3D models are distributed under the CC BY-NC-SA 4.0 International License.

The MIT License does not apply to these 3D models.

Disclaimer

This is an independent DIY project, not affiliated with or endorsed by Viessmann. Use at your own risk.

## Support the project

If you find this project useful, please consider
giving it a star on GitHub.

Feedback, suggestions and contributions are welcome.

