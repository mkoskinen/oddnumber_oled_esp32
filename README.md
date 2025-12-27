# Greatest Odd Number Search

![Greatest Odd Number Search](assets/picture1.jpg)

An ESP32 test project for "Ideaspark ESP-VROOM-32" (microusb + OLED) that searches for the greatest odd number.

This is a recreation from an old project by Jaakko Väyrynen (https://github.com/hcjake) on HP Alpha servers that searched for the greatest odd number. 

## Hardware

- **Board:** Ideaspark ESP32-WROOM-32 with built-in 0.96" OLED display
- **Display:** SSD1306 128x64 pixels (dual-color: yellow top 16px, blue bottom 48px)
- **I2C pins:** SDA=GPIO21, SCL=GPIO22
- **I2C address:** 0x3C
- **USB:** Micro USB with CH340 chip

## Requirements

### Arduino IDE

Install Arduino IDE 2. On Fedora via Flatpak:

```bash
flatpak install flathub cc.arduino.IDE2
```

### ESP32 Board Support

1. Open Arduino IDE
2. Go to **File > Preferences**
3. Add to "Additional Board Manager URLs":
   ```
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```
4. Go to **Tools > Board > Boards Manager**
5. Search for "esp32" and install **esp32 by Espressif Systems**

### Libraries

Install via **Tools > Manage Libraries**:

- Adafruit SSD1306
- Adafruit GFX Library
- Adafruit BusIO

### Serial Port Access (Linux)

Add your user to the `dialout` group:

```bash
sudo usermod -aG dialout $USER
```

Log out and back in for the change to take effect.

## Building and Uploading

1. Open Arduino IDE:
   ```bash
   # Fedora Flatpak
   flatpak run cc.arduino.IDE2

   # Or if installed normally
   arduino-ide
   ```

2. Open `oddnumber_oled_esp32.ino`

3. Configure the board:
   - **Tools > Board:** ESP32 Dev Module
   - **Tools > Port:** /dev/ttyUSB0 (or your serial port)

4. Click **Upload** (or press Ctrl+U)

## Display Layout

```
+----------------------------+
| Greatest Odd Number Search | <- YELLOW (scrolling marquee)
+----------------------------+
| Searching (1.2M/s)         | <- Rate display
|                            |
|            123456789       | <- Current number (right-aligned, scrolls)
|                            |
|----------------------------|
| Info text scrolling...     | <- BLUE (scrolling marquee)
+----------------------------+
```

## Configuration

Edit the constants at the top of the `.ino` file:

- `VERSION` - Version string shown in title
- `INFOTEXT` - Text scrolling at the bottom
- `BATCH_TIME_MS` - Time spent checking numbers per frame (ms)
- `INTERVAL_*` - How often the displayed number updates based on size
- `*_SCROLL_SPEED` - Scroll speeds for each text element (lower = faster)

## License

Do whatever you want with it.
