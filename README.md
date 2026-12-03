# Sensor38

Sensor38 Rev A is a 38 × 38 mm, four-layer ESP32-C6 board for measuring three-axis acceleration and temperature. It uses an IIS3DWB accelerometer over SPI and a TMP117 temperature sensor over I²C. USB-C provides power, native firmware upload, and serial data. A JST-PH connector accepts a 3.6–4.2 V battery source.

![Annotated top view of the Sensor38 PCB](docs/board-top.png)

## Project files

| Task | Files |
|---|---|
| Open the design | [KiCad project](hardware/Sensor38.kicad_pro), [schematic](hardware/Sensor38.kicad_sch), and [PCB](hardware/Sensor38.kicad_pcb) |
| Understand the hardware | [Hardware and firmware guide](docs/Sensor38_Hardware_and_Firmware_Guide.docx) |
| Fabricate the PCB | [Gerbers and Excellon drill files](manufacturing/Sensor38-Gerbers-Drill.zip) and [fabrication notes](hardware/Fabrication.txt) |
| Order assembly | [BOM](manufacturing/BOM.csv) and [component placement list](manufacturing/CPL.csv) |
| Program the board | [Arduino sketch](firmware/Sensor38_Bringup/Sensor38_Bringup.ino), [upload instructions](firmware/README.txt), and [firmware package with prebuilt image](firmware/Sensor38_Firmware.zip) |

## Bring up the board

1. Connect a USB data cable to J1. Leave the battery disconnected for the first upload.
2. In Arduino IDE, select **ESP32C6 Dev Module**, **4 MB flash**, and **USB CDC On Boot → Enabled**. The sketch was compiled with Arduino-ESP32 3.3.10.
3. Upload the sketch and open the serial monitor at 115200 baud. For manual download mode, hold SW2, tap SW1, then release SW2.
4. Watch for one CSV record per second with acceleration, temperature, and sensor diagnostic fields.

## Verification

KiCad 10.0.5 reported zero [ERC](verification/ERC.rpt) and [DRC](verification/DRC.rpt) violations, zero unrouted connections, and zero schematic parity issues. The firmware compiled for ESP32-C6. Physical board testing remains open.

See the [third-party notices](hardware/THIRD_PARTY_NOTICES.md) for attribution and terms covering the bundled KiCad library material.
