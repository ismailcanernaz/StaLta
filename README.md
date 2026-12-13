# StaLta

**A lightweight STA/LTA library for Arduino-based seismic event detection.**

StaLta implements the Short-Term Average / Long-Term Average (STA/LTA) method to detect sudden changes in sensor signals. It was designed with seismic wave and ground-vibration event detection in mind.

The library processes incoming samples, maintains short-term and long-term signal averages, and evaluates their ratio to identify transient events.

It is independent of any particular sensor or microcontroller. You provide the samples; StaLta handles the signal analysis.

## Features

- STA/LTA-based transient event detection.
- High-pass filtering to reduce the effect of static acceleration and slow baseline changes.
- Configurable trigger ratio, noise floor, and filter coefficient.
- Fixed-size sliding-window averaging.
- No dynamic memory allocation.
- No dependency on a specific accelerometer or sensor library.
- Suitable for resource-constrained Arduino platforms.
- Separate X, Y, and Z detector instances for three-axis sensors.

## How It Works

STA/LTA compares the average signal amplitude over two different time windows:

- **STA (Short-Term Average):** Represents recent signal activity.
- **LTA (Long-Term Average):** Represents the longer-term background signal level.

When the short-term average becomes sufficiently larger than the long-term average, the STA/LTA ratio increases and may exceed the configured trigger threshold.

\[
\text{STA/LTA Ratio} = \frac{\text{STA}}{\text{LTA}}
\]

A higher ratio indicates a sudden increase in signal activity relative to the background level.

The library also applies high-pass filtering and a noise floor to reduce unwanted low-level signal variations.

**Important:** STA/LTA detects changes in measured signals. It does not predict earthquakes, determine earthquake magnitude, or replace a certified seismic monitoring instrument.

## Installation

1. Download or clone this repository.
2. Copy the `StaLta` folder into your Arduino libraries directory.
3. Restart the Arduino IDE if it is already running.
4. Include the library in your sketch:

```cpp
#include <StaLta.h>
```

## Basic Usage

Create a detector instance:

```cpp
#include <StaLta.h>

constexpr float HPF_ALPHA = 0.9f;
constexpr float TRIGGER_RATIO = 2.4f;
constexpr float NOISE_FLOOR = 0.04f;

SeismicDetector detector(
    HPF_ALPHA,
    TRIGGER_RATIO,
    NOISE_FLOOR
);
```

The primary class is `StaLtaDetector`. `SeismicDetector` is provided as a compatibility alias.

Initialize the detector using a reference reading:

```cpp
float initialReading = 9.81f;

detector.setInitialRaw(initialReading);
```

Feed sensor samples into the detector:

```cpp
void loop() {
    float sensorReading = readSensor();
    unsigned long now = millis();

    if (detector.push(sensorReading, now)) {
        // An event has been detected.
    }

    float ratio = detector.lastRatio();
    float sta = detector.lastSTA();
}
```

`readSensor()` represents your sensor-reading function and must be implemented for your hardware.

The timestamp supplied to `push()` should use the same millisecond time base as `millis()`.

## API

| Method | Description |
|---|---|
| `setInitialRaw(value)` | Sets the initial raw reference value for high-pass filtering. |
| `push(rawValue, nowMs)` | Processes a new sensor sample and returns `true` when an event is detected. |
| `lastRatio()` | Returns the most recently calculated STA/LTA ratio. |
| `lastSTA()` | Returns the most recently calculated short-term average. |

## Parameters

The following values are used by the library:

| Parameter | Default value | Description |
|---|---:|---|
| HPF Alpha | `0.9` | High-pass filter coefficient. |
| Trigger Ratio | `2.4` | STA/LTA threshold for event detection. |
| Noise Floor | `0.04` | Minimum signal level considered significant. |
| LTA Floor | `0.01` | Minimum value used to prevent division by an excessively small LTA. |
| STA Window | `100 samples` | Short-term averaging window. |
| LTA Window | `1000 samples` | Long-term averaging window. |
| Cooldown | `5000 ms` | Time required before the detector can be rearmed after an event. |
| Initial Raw | `9.81` | Default initial reference value. |

The HPF coefficient, trigger ratio, and noise floor can be configured through the constructor. Window lengths, LTA floor, and cooldown are fixed library constants in this release.

At a sampling rate of 100 Hz, the STA and LTA windows represent approximately 1 second and 10 seconds, respectively.

The detector needs to accumulate a complete LTA window before it can evaluate the STA/LTA ratio. At 100 Hz, this initial period is approximately 10 seconds.

The appropriate parameters depend on the sensor, sampling frequency, mounting conditions, and the type of events being monitored.

## Memory Usage

The detector uses fixed-size internal arrays for its STA and LTA windows. No heap allocation is performed by the library.

On platforms where `float` occupies 4 bytes, the two window arrays require approximately 4.3 KiB per detector instance.

Using three independent detector instances for X, Y, and Z axes requires approximately 12.9 KiB for window storage, excluding other object members and application memory.

## Example: Seismic Node

The repository includes an ESP8266-01 and ADXL345 example:

```text
examples/
└── SeismicNode/
    ├── SeismicNode.ino
    ├── Calibration.h
    └── WebDashboard.h
```

**Seismic Node** demonstrates:

- Three-axis acceleration monitoring using an ADXL345.
- Independent STA/LTA detectors for X, Y, and Z axes.
- Initial sensor calibration and reference capture.
- Event counting and a web-based monitoring dashboard.
- Wi-Fi connectivity and OTA firmware updates.
- LED status indication and audible event notification.

The example uses a 100 Hz sensor data rate and a 10 ms sampling interval.

### Required Hardware

- ESP8266-01 module.
- ADXL345 accelerometer module.
- Active buzzer.
- S8550 PNP transistor.
- Appropriate base resistor.
- Blue status LED and its current-limiting resistor.
- Regulated 3.3 V power supply.

### ESP8266-01 Pin Connections

| ESP8266-01 pin | Function |
|---|---|
| GPIO0 | ADXL345 SDA |
| GPIO2 | ADXL345 SCL |
| GPIO1 (TX) | Blue status LED |
| GPIO3 (RX) | Buzzer control |

The example configures I²C at 100 kHz. The ADXL345 is configured for 100 Hz sampling and a ±2 g measurement range.

The example attempts to initialize the ADXL345 at I²C address `0x53` or `0x1D`.

### Buzzer Driver Circuit

The buzzer is controlled through an S8550 PNP transistor rather than being driven directly by an ESP8266 GPIO pin.

Connections:

- S8550 emitter → VCC.
- S8550 base → ESP8266 GPIO3 through a base resistor.
- S8550 collector → positive terminal of the active buzzer.
- Active buzzer negative terminal → GND.

The circuit uses active-LOW control:

| GPIO3 state | Transistor | Buzzer |
|---|---|---|
| OUTPUT, LOW | ON | ON |
| INPUT | OFF (released control) | OFF |

GPIO3 is also the ESP8266 UART RX pin. In this example it is assigned to buzzer control, so normal UART RX functionality is unavailable while the pin is used this way.

GPIO1 is also the UART TX pin and is assigned to the blue status LED. Serial output is therefore disabled in the ESP-01 example.

**Using another ESP8266 board:** NodeMCU and other development boards can use different GPIO assignments. Update the pin definitions and wiring to match your hardware.

### Example Dependencies

The Seismic Node example uses:

- Adafruit ADXL345
- Adafruit Unified Sensor
- ESP8266 Arduino Core

`Calibration.h` and `WebDashboard.h` are example-specific helper files. They are not required by the StaLta library itself.

## Library Structure

```text
StaLta/
├── LICENSE
├── README.md
├── library.properties
├── src/
│   ├── StaLta.h
│   ├── StaLta.cpp
│   ├── WindowBuffer.h
│   └── WindowBuffer.cpp
└── examples/
    └── SeismicNode/
        ├── SeismicNode.ino
        ├── Calibration.h
        └── WebDashboard.h
```

## Compatibility

StaLta is written in C++ for the Arduino environment and does not depend on a particular sensor model.

The library uses fixed-size arrays and standard C++ features. The example is designed for ESP8266-01 hardware. Other Arduino-compatible boards can use the library by supplying sensor samples and adapting their hardware connections.

## Version

**2.1.0**

## License

This project is licensed under the MIT License. See the [LICENSE](LICENSE) file for details.

## Author

**İsmail Caner Naz**

ismailcanernaz@aol.com

GitHub: [@ismailcanernaz](https://github.com/ismailcanernaz)
