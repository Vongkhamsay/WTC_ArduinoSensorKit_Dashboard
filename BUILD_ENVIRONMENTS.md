# Adding New Build Environments

This guide shows you how to create custom build environments for different hardware wiring configurations.

**Available Projects**: 
- **MovieGenreBuild** - Interactive Movie Genre Selector
- **CurrentMoodBuild** - Current Mood Selector  
- **ITProgramBuild** - Western IT Program Interest Selector
- **SensorDashboard** - Multi-sensor data display

## Quick Start

1. Open `platformio.ini`
2. Add a new `[env:YourBuildName]` section
3. Configure your pins and features
4. Build with `platformio run -e YourBuildName --target upload`

## Available Build Types

### MovieGenreBuild
Interactive movie genre selector with 10 genres. Users turn a potentiometer to select their favorite genre and press a button to submit.

**JSON Output**: `{"board":"MovieGenre","payload":{"selected_genre":"Action"}}`

**Source File**: `src/main.cpp`

### CurrentMoodBuild
Interactive mood selector with 10 moods. Users turn a potentiometer to select their current mood and press a button to submit.

**JSON Output**: `{"board":"CurrentMood","payload":{"selected_mood":"Happy"}}`

**Source File**: `src/mood_selector.cpp`

### ITProgramBuild
Interactive IT program selector with 5 Western Technical College programs. Students turn a potentiometer to select which IT program interests them most and press a button to submit.

**Programs**:
- IoT Integration Specialist
- Computer Support Specialist  
- Cybersecurity & Network Administration
- Data & Analytics Specialist
- Software Development with Applied AI

**JSON Output**: `{"board":"ITProgram","payload":{"selected_program":"IoT Integration"}}`

**Source File**: `src/it_program_selector.cpp`

### SensorDashboard
Multi-sensor dashboard displaying light, sound, temperature, humidity, and pressure data.

**JSON Output**: `{"board":"SensorData","payload":{"light":512,"sound":128,"temperature":72.5,"humidity":45.2,"pressure":1013.25}}`

**Source File**: `src/sensor_dashboard.cpp`

## Example: Creating a New Environment

Let's say you want to create a variant called "MovieGenreBuild_Cinema" with:
- Potentiometer on A2
- Button on pin 7
- LED on pin 8
- Buzzer on pin 9
- All 10 genres
- Both LED and buzzer enabled

### Step 1: Add to platformio.ini

```ini
[env:MovieGenreBuild_Cinema]
platform = ${common.platform}
board = ${common.board}
framework = ${common.framework}
lib_deps = ${common.lib_deps}
build_flags = 
    -D POT_PIN=A2
    -D BUTTON_PIN=7
    -D LED_PIN=8
    -D BUZZER_PIN=9
    -D ENABLE_BUZZER=1
    -D ENABLE_LED=1
    -D NUM_GENRES=10
    -D SCREEN_WIDTH=128
    -D SCREEN_HEIGHT=64
```

### Step 2: Build and Upload

```bash
# Build for cinema variant
platformio run -e MovieGenreBuild_Cinema

# Upload to Arduino
platformio run -e MovieGenreBuild_Cinema --target upload
```

## Available Configuration Options

| Flag             | Type    | Description                           | Example Values    | Applies To                    |
|------------------|---------|---------------------------------------|-------------------|-------------------------------|
| `POT_PIN`        | Pin     | Potentiometer analog input            | `A0`, `A1`, `A2` | All builds                     |
| `BUTTON_PIN`     | Pin     | Button digital input                  | `2`, `4`, `7`    | MovieGenre, CurrentMood, ITProgram |
| `LED_PIN`        | Pin     | LED digital output                    | `5`, `6`, `8`    | MovieGenre, CurrentMood, ITProgram |
| `BUZZER_PIN`     | Pin     | Buzzer digital output (PWM)           | `5`, `9`, `10`   | MovieGenre, CurrentMood, ITProgram |
| `ENABLE_BUZZER`  | 0 or 1  | Enable/disable buzzer                 | `0`, `1`         | MovieGenre, CurrentMood, ITProgram |
| `ENABLE_LED`     | 0 or 1  | Enable/disable LED                    | `0`, `1`         | MovieGenre, CurrentMood, ITProgram |
| `NUM_GENRES`     | Number  | Number of genres (max 10)             | `5`, `8`, `10`   | MovieGenre only               |
| `NUM_MOODS`      | Number  | Number of moods (max 10)              | `5`, `8`, `10`   | CurrentMood only              |
| `NUM_PROGRAMS`   | Number  | Number of IT programs (default 5)     | `5`              | ITProgram only                |
| `SCREEN_WIDTH`   | Number  | OLED screen width in pixels           | `128`            | All builds                     |
| `SCREEN_HEIGHT`  | Number  | OLED screen height in pixels          | `64`             | All builds                     |

## Common Use Cases

### Silent Mode (No Buzzer)

```ini
[env:MovieGenreBuild_Silent]
platform = ${common.platform}
board = ${common.board}
framework = ${common.framework}
lib_deps = ${common.lib_deps}
build_flags = 
    -D POT_PIN=A0
    -D BUTTON_PIN=4
    -D LED_PIN=6
    -D BUZZER_PIN=5
    -D ENABLE_BUZZER=0      ; Buzzer OFF
    -D ENABLE_LED=1
    -D NUM_GENRES=10
```

### External Hardware Setup

If you're using breadboard with custom wiring:

```ini
[env:MovieGenreBuild_Breadboard]
platform = ${common.platform}
board = ${common.board}
framework = ${common.framework}
lib_deps = ${common.lib_deps}
build_flags = 
    -D POT_PIN=A3           ; Your custom pot pin
    -D BUTTON_PIN=2         ; Your custom button pin
    -D LED_PIN=13           ; Built-in LED
    -D BUZZER_PIN=11        ; Your custom buzzer pin
    -D ENABLE_BUZZER=1
    -D ENABLE_LED=1
    -D NUM_GENRES=10
```

### Fewer Genres (Easier Selection)

If 10 genres is too many:

```ini
[env:MovieGenreBuild_Simple]
platform = ${common.platform}
board = ${common.board}
framework = ${common.framework}
lib_deps = ${common.lib_deps}
build_flags = 
    -D POT_PIN=A0
    -D BUTTON_PIN=4
    -D LED_PIN=6
    -D BUZZER_PIN=5
    -D ENABLE_BUZZER=1
    -D ENABLE_LED=1
    -D NUM_GENRES=5         ; Only 5 genres
```

## Testing Your Configuration

1. **Check compilation**:
   ```bash
   platformio run -e your_env_name
   ```

2. **Upload to board**:
   ```bash
   platformio run -e your_env_name --target upload
   ```

3. **Monitor serial output**:
   ```bash
   platformio device monitor
   ```

4. **Verify** your pins are working correctly by checking the serial output when you interact with the hardware.

## Tips

1. **Name environments descriptively**: Use names like `MovieGenreBuild_Breadboard`, `MovieGenreBuild_Production`, `MovieGenreBuild_Test`
2. **Test one change at a time**: If something doesn't work, change one setting at a time
3. **Document your wiring**: Add comments in `platformio.ini` to remember your setup
4. **Keep a working backup**: Keep at least one known-good environment (like `MovieGenreBuild`)

## Example: Production vs Development

Create separate environments for development and production:

```ini
; Development setup with all features enabled
[env:MovieGenreBuild_Dev]
platform = ${common.platform}
board = ${common.board}
framework = ${common.framework}
lib_deps = ${common.lib_deps}
build_flags = 
    -D POT_PIN=A0
    -D BUTTON_PIN=4
    -D LED_PIN=6
    -D BUZZER_PIN=5
    -D ENABLE_BUZZER=1
    -D ENABLE_LED=1
    -D NUM_GENRES=10

; Production setup (disabled buzzer for quiet operation)
[env:MovieGenreBuild_Prod]
platform = ${common.platform}
board = ${common.board}
framework = ${common.framework}
lib_deps = ${common.lib_deps}
build_flags = 
    -D POT_PIN=A0
    -D BUTTON_PIN=4
    -D LED_PIN=6
    -D BUZZER_PIN=5
    -D ENABLE_BUZZER=0      ; Quiet for production
    -D ENABLE_LED=1
    -D NUM_GENRES=10
```

Then switch easily between them:
```bash
# Development
platformio run -e MovieGenreBuild_Dev --target upload

# Production
platformio run -e MovieGenreBuild_Prod --target upload
```
