Sensor38 Rev A bring-up firmware

Arduino IDE
1. Install "esp32" by Espressif Systems in Boards Manager. The build was
   verified with Arduino-ESP32 3.3.10.
2. Open Sensor38_Bringup/Sensor38_Bringup.ino.
3. Select ESP32C6 Dev Module, 4 MB flash, default 4 MB partition scheme,
   and USB CDC On Boot Enabled.
4. Connect the Rev A board to your computer through J1 with a USB data
   cable. Select its USB port and upload. For manual bootloader entry,
   hold SW2, press and release SW1, then release SW2 and select the port.
5. With SW2 released, tap SW1 if needed. Open Serial Monitor at 115200.
   Expect CSV readings approximately once per second.

Command line from this folder (replace COMx with the board port)
arduino-cli compile -b esp32:esp32:esp32c6:CDCOnBoot=cdc Sensor38_Bringup
arduino-cli upload -b esp32:esp32:esp32c6:CDCOnBoot=cdc -p COMx Sensor38_Bringup

Optional prebuilt image
Sensor38_Bringup.merged.bin includes the ESP32-C6 bootloader, partition
table and application. Flash it at address 0x0 in ROM download mode.
Writing the merged image can overwrite existing flash contents. Use it
on a fresh board or where replacing existing firmware and data is intended.

python -m esptool --chip esp32c6 --port COMx write-flash 0x0 Sensor38_Bringup.merged.bin

The sketch is intended for the Sensor38 Rev A pinout. It was compiled and
packaged. Physical board upload and sensor verification are bench steps.
