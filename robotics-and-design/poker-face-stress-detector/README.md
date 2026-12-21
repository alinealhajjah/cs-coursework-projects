# Poker Face: Arduino Stress Detector

An Arduino device that measures stress through the skin and shows it with light and sound. It works as a **mood lamp** that reacts to how calm you are, and as a **"poker face" game** that catches you the moment you lose your cool.

*Course project for Robotics and Design, Lebanese International University.*
*Team: Aline Alhajjah and Maram Abou Swied.*

![Circuit, top view](images/circuit-top-view.jpeg)

## Demo

- 🎬 [Short demo](videos/short-demo.mp4)
- 🎬 [Full project video](videos/project-video.mp4)

## How it works

When people get stressed or excited, their skin sweats slightly and conducts electricity better. A **GSR (galvanic skin response) sensor** with two finger straps measures this. The Arduino compares each reading with the person's own calm level, learned during calibration, and decides whether they are **calm**, **normal** or **stressed**.

### Mood lamp mode
- The RGB LED fades from **blue (calm)** to **green (normal)** to **red (stressed)** as skin response rises.
- Stress has to last **1.5 seconds** before it counts, so a single spike doesn't trigger it.
- When stressed, the LED flashes red. If the stress lasts **one minute**, the buzzer plays a slow, calming melody.
- While the person is calm, the baseline slowly follows natural skin drift, so the lamp stays accurate over time.

### Poker face game mode
- The device learns the player's calm level, counts down with three green flashes, then says "GO!"
- Any sudden change in skin response, up or down, triggers a **3-second alarm**: a red LED and a beeping buzzer.
- An **override button** can trigger the alarm by hand, for when a player is too good at keeping a straight face 😄

### Smart details
- **Signal smoothing:** a moving average of the last 5 readings removes noise.
- **Temperature check:** a TMP36 sensor watches fingertip temperature. Fingers getting colder is another stress sign, so when the temperature drops by more than 0.5 °C the device becomes 30% more sensitive.
- **Auto brightness:** a photoresistor measures room light and dims or brightens the LED to match.
- **3 sensitivity levels:** low, medium and high, chosen with a button.
- **Live graphs:** sends data to the Arduino Serial Plotter, showing the skin response, the stress and calm thresholds, and the current state.
- **Button debouncing**, and non-blocking timing with `millis()`, so music, alarm and sensing run at the same time.

## Components

| Component | Purpose |
|---|---|
| Arduino Uno | Microcontroller |
| GSR sensor + finger straps | Measures skin conductance (stress) |
| TMP36 temperature sensor | Measures fingertip temperature |
| Photoresistor (LDR) + resistor | Measures room light for auto brightness |
| RGB LED | Shows mood colour and alerts |
| Piezo buzzer | Alarm sounds and calming melody |
| 4 push buttons | Mode, calibrate, sensitivity, override |
| Breadboard, jumper wires, resistors | Wiring |
| Wooden box | Enclosure |

## Pin connections

| Pin | Connected to |
|---|---|
| A0 | GSR sensor |
| A1 | TMP36 temperature sensor |
| A2 | Photoresistor |
| 9 / 6 / 5 (PWM) | RGB LED: red / green / blue |
| 8 | Piezo buzzer |
| 2 | Button: switch mode (mood ↔ game) |
| 3 | Button: calibrate |
| 4 | Button: sensitivity (low / medium / high) |
| 7 | Button: override alarm (game mode) |

## How to use

1. Upload [`code/final-sketch/final-sketch.ino`](code/final-sketch/final-sketch.ino) with the Arduino IDE.
2. Put the finger straps on two fingers and stay still. The LED blinks blue for 5 seconds while it learns your calm level.
3. You start in **mood lamp** mode. Press the **mode** button to switch to the **game**.
4. Press **calibrate** any time to re-learn the calm level, and **sensitivity** to change how easily stress is detected.
5. Open **Tools → Serial Plotter** at 9600 baud to watch the live graph.

## Photos

![Circuit, side view](images/circuit-side-view.jpeg)

## What I learned

- Reading and filtering noisy analog sensor data
- Designing a state machine with time-based confirmation (calm → normal → stressed)
- Calibrating against a personal baseline instead of fixed numbers
- Running several tasks at once on a microcontroller without `delay()` blocking
- Working in a team to design, wire and test a full hardware project


