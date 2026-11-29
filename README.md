# Arduino Sensor Kit Projects

Multiple Arduino Uno R4 WiFi + Sensor Kit Base projects in one repository.

## Wi-Fi setup

Copy `platformio.local.ini.example` to `platformio.local.ini` and replace the
example Wi-Fi name and password with your own. Keep the existing quotes around
the values. PlatformIO loads this local file automatically for builds.

`platformio.local.ini` is ignored by Git so your credentials stay on your
computer. Without it, builds use the example values in `platformio.ini`.

## Projects

### 1. MovieGenreBuild - Interactive Movie Genre Selector
An interactive movie genre selector with button submit and audio/visual confirmation.

### 2. SensorDashboard - Multi-Sensor Display
Real-time sensor data display with potentiometer-controlled views for light, sound, temperature, humidity, and air pressure sensors.

---

# MovieGenreBuild

**Project Name**: `MovieGenreBuild`

## Features

- **OLED Display**: Shows current genre selection
- **Potentiometer**: Scroll through genres (turn left for genre #1)
- **Button (D4)**: Submit selection
- **LED (D6)**: Visual confirmation when submitted
- **Buzzer (D5)**: Audio confirmation with friendly tone
- **10 Genres**: Action, Comedy, Drama, Thriller, Sci-Fi, Horror, Romance, Adventure, Fantasy, Mystery

## Build Configuration

This project supports environment-based configuration through PlatformIO build flags. You can customize hardware pins and features by editing `platformio.ini`.

### Available Build Flags

```ini
build_flags = 
    -D POT_PIN=A0          # Potentiometer analog pin
    -D BUTTON_PIN=4        # Button digital pin
    -D LED_PIN=6           # LED digital pin
    -D BUZZER_PIN=5        # Buzzer digital pin
    -D ENABLE_BUZZER=1     # Enable/disable buzzer (1=on, 0=off)
    -D ENABLE_LED=1        # Enable/disable LED (1=on, 0=off)
    -D NUM_GENRES=10       # Number of genres to display (max 10)
    -D SCREEN_WIDTH=128    # OLED screen width
    -D SCREEN_HEIGHT=64    # OLED screen height
```

### Example: Disable Buzzer

Edit `platformio.ini`:

```ini
build_flags = 
    -D POT_PIN=A0
    -D BUTTON_PIN=4
    -D LED_PIN=6
    -D BUZZER_PIN=5
    -D ENABLE_BUZZER=0     # Buzzer disabled
    -D ENABLE_LED=1
    -D NUM_GENRES=10
```

### Example: Use Only 5 Genres

```ini
build_flags = 
    -D NUM_GENRES=5        # Only show first 5 genres
```

### Example: Change Pin Numbers

```ini
build_flags = 
    -D POT_PIN=A1          # Move potentiometer to A1
    -D BUTTON_PIN=2        # Move button to D2
    -D LED_PIN=3           # Move LED to D3
    -D BUZZER_PIN=4        # Move buzzer to D4
```

## Hardware Connections

### MovieGenreBuild Environment Pin Configuration

| Component      | Pin  | Description                    |
|----------------|------|--------------------------------|
| Potentiometer  | A0   | Analog input for genre selection|
| Button         | D4   | Digital input (built into kit) |
| LED            | D6   | Digital output                 |
| Buzzer         | D5   | Digital output (PWM)           |
| OLED           | I2C  | SDA/SCL (auto-detected)        |

**Note:** Other environments may use different pins. Check `platformio.ini` for specific configurations.

## Build and Upload

### Using Different Build Environments

This project includes multiple pre-configured build environments for the Movie Genre Selector:

**1. MovieGenreBuild** (standard sensor kit wiring):
```bash
platformio run -e MovieGenreBuild
platformio run -e MovieGenreBuild --target upload
```

**2. MovieGenreBuild_Alt1** (different pin configuration):
```bash
platformio run -e MovieGenreBuild_Alt1
platformio run -e MovieGenreBuild_Alt1 --target upload
```

**3. MovieGenreBuild_Silent** (no buzzer, 5 genres):
```bash
platformio run -e MovieGenreBuild_Silent
platformio run -e MovieGenreBuild_Silent --target upload
```

**4. MovieGenreBuild_Minimal** (display and potentiometer only):
```bash
platformio run -e MovieGenreBuild_Minimal
platformio run -e MovieGenreBuild_Minimal --target upload
```

### Creating Your Own Build Environment

Add a new environment in `platformio.ini`:

```ini
[env:my_custom_build]
platform = ${common.platform}
board = ${common.board}
framework = ${common.framework}
lib_deps = ${common.lib_deps}
build_flags = 
    -D POT_PIN=A2
    -D BUTTON_PIN=3
    -D LED_PIN=8
    -D BUZZER_PIN=9
    -D ENABLE_BUZZER=1
    -D ENABLE_LED=1
    -D NUM_GENRES=8
```

Then build with:
```bash
platformio run -e my_custom_build --target upload
```

### Quick Commands

```bash
# List all environments
platformio run --list-targets

# Build all environments
platformio run

# Build specific environment
platformio run -e MovieGenreBuild

# Upload to Arduino (MovieGenreBuild environment)
platformio run -e MovieGenreBuild --target upload

# Monitor serial output
platformio device monitor
```

## Pre-Configured Environments

### MovieGenreBuild Environments

| Environment               | Description                                    | Buzzer | LED | Genres |
|---------------------------|------------------------------------------------|--------|-----|--------|
| `MovieGenreBuild`         | Standard Arduino Sensor Kit Base setup         | ✓      | ✓   | 10     |
| `MovieGenreBuild_Alt1`    | Example with different pin assignments         | ✓      | ✓   | 10     |
| `MovieGenreBuild_Silent`  | No buzzer, only 5 genres                       | ✗      | ✓   | 5      |
| `MovieGenreBuild_Minimal` | Display + potentiometer only (no audio/LED)    | ✗      | ✗   | 10     |

### SensorDashboard Environments

| Environment           | Description                            | Light Pin | Sound Pin |
|-----------------------|----------------------------------------|-----------|-----------|
| `SensorDashboard`     | Standard configuration                 | A3        | A2        |
| `SensorDashboard_Alt` | Alternate pin configuration            | A2        | A3        |

## How It Works

1. **Power On**: Displays "Movie Genres" splash screen
2. **Select**: Turn potentiometer to browse through genres
3. **Submit**: Press button to select current genre
4. **Confirmation**: LED lights up and buzzer plays ascending tone
5. **Reset**: After 2 seconds, returns to selection mode

## Customization

All configuration is done through build flags - no need to edit source code! Simply modify the `build_flags` section in `platformio.ini` and rebuild.

---

# SensorDashboard

**Project Name**: `SensorDashboard`

## Features

- **OLED Display**: Shows sensor data in multiple views
- **Potentiometer**: Cycle through different data views (turn left for overview)
- **Light Sensor (A3)**: Measures ambient light level (0-100%)
- **Sound Sensor (A2)**: Measures sound level (0-100%)
- **BME280 Sensor (I2C)**: Temperature, humidity, and air pressure
- **5 Views**: Overview, Light, Sound, Temperature/Humidity, Pressure

## Hardware Connections

### SensorDashboard Environment Pin Configuration

| Component          | Pin/Bus | Description                    |
|--------------------|---------|--------------------------------|
| Potentiometer      | A0      | Analog input for view selection|
| Light Sensor       | A3      | Analog input (photoresistor)   |
| Sound Sensor       | A2      | Analog input (microphone)      |
| BME280 (Temp/Humid)| I2C     | Temperature & Humidity sensor  |
| BME280 (Pressure)  | I2C     | Air pressure sensor (same chip)|
| OLED Display       | I2C     | SDA/SCL (auto-detected)        |

**Note:** The BME280 sensor combines temperature, humidity, and pressure in one chip. If you're using separate sensors (e.g., BMP280 for pressure and DHT22 for temp/humidity), you may need to modify the code.

## Build and Upload

**Standard configuration:**
```bash
platformio run -e SensorDashboard --target upload
```

**Alternate pin configuration:**
```bash
platformio run -e SensorDashboard_Alt --target upload
```

## Sensor Views

### 1. Overview
Shows all sensors at once:
- Light level (%)
- Sound level (%)
- Temperature (°C)
- Humidity (%)
- Pressure (hPa)

### 2. Light
Large display of light sensor reading with percentage and raw value.

### 3. Sound
Large display of sound sensor reading with percentage and raw value.

### 4. Temperature & Humidity
Displays temperature in Celsius and humidity percentage.

### 5. Pressure
Displays air pressure in hectopascals (hPa) and estimated altitude in meters.

## Available Build Flags

```ini
build_flags = 
    -D POT_PIN=A0              # Potentiometer analog pin
    -D LIGHT_SENSOR_PIN=A3     # Light sensor analog pin
    -D SOUND_SENSOR_PIN=A2     # Sound sensor analog pin
    -D NUM_VIEWS=5             # Number of views to cycle through
    -D SCREEN_WIDTH=128        # OLED screen width
    -D SCREEN_HEIGHT=64        # OLED screen height
```

## How It Works

1. **Power On**: Displays "Sensor Dashboard" splash screen
2. **Auto-Update**: Sensors update every 500ms
3. **View Selection**: Turn potentiometer to cycle through views
4. **Serial Monitor**: Real-time sensor data printed to serial port for debugging

## Troubleshooting

### BME280 Not Detected
If you see "BME280 sensor not detected" on the display:
1. Check I2C connections (SDA/SCL)
2. Try changing BME280_ADDRESS in code from 0x76 to 0x77
3. Use I2C scanner sketch to find actual address
4. Verify BME280 is powered (3.3V or 5V depending on module)

### Analog Sensors Not Reading
- Check analog sensor connections to A2 and A3
- Verify sensors are powered
- Light/sound sensors may need calibration based on your specific modules
