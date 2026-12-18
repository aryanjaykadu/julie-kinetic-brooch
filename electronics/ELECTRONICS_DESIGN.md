# JULIE: Electronics, power and firmware

**Status:** designed; the firmware **compiles** (arduino-cli 1.6.0, ESP32 core 3.3.12, `esp32:esp32:XIAO_ESP32C3`, 50 % flash, 5 % RAM).
**v1.2 safety changes** (fuse, battery temperature cut-out, FR4 barrier, 402025 cell): see [`01_Engineering/SAFETY_AND_FIRE_PROTECTION.md`](../engineering/SAFETY_AND_FIRE_PROTECTION.md).
**Nothing has been built, powered or bench-tested yet.** Every current and runtime figure below is an estimate until the bench bring-up (section 6) is done.

Wiring diagram: [`Wiring/JULIE_wiring.svg`](JULIE_wiring.svg) (PNG preview: `Wiring/JULIE_wiring.png`).
Firmware: [`Firmware/JULIE_Controller/JULIE_Controller.ino`](../firmware/JULIE_Controller/JULIE_Controller.ino) and its lookup table `theta_table.h`.

## 1. Architecture

| Block | Part | Why |
|---|---|---|
| MCU | Seeed XIAO ESP32C3 (21 × 17.8 mm) | Smallest common board that has a **LiPo charger on board** and BLE 5. It removes a separate TP4056 charger and its space in the pod. |
| Battery | 1S LiPo 802025, ~400 mAh, **with protection PCM** | Fits the 20 × 25 × 8 mm bay behind the servo. The PCM gives over-discharge, over-current and short protection. |
| Servo supply | Battery directly (3.0–4.2 V), switched by a high-side P-FET | No boost converter: this saves about 1 cm³ and its losses. **Risk:** the SG90 is rated 4.8–6 V (see section 4). |
| Servo switch | AO3401A P-MOSFET plus a 2N7000 level shifter, with a 100 k gate pull-up | The servo is unpowered unless the firmware turns it on. This means no hum or drain at rest and a safe boot. |
| Bulk cap | 470 µF / 6.3 V low-ESR at servo V+ | Covers the SG90 start-up surge (about 650 mA peak, typical for this class) so the ESP32 does not brown out. |
| Battery sense | 220 k / 220 k divider plus 100 nF to D0 | About 9.5 µA continuous drain; acceptable. |
| Power-on | Reed switch on D1 (deep-sleep wake), closed by the magnet in the clasp or dock | Attaching JULIE to her clasp switches her on; removing her parks the wings and sleeps. There is no button to seal. |
| Charging (v1.1) | **USB-C, directly into the XIAO's own port** through a 9.2 × 3.8 mm window in the pod tail wall, closed by a TPU plug | Uses the charger already on the XIAO: no extra part and no extra cost. The same port also **uploads firmware**. Any phone charger and cable works. The v1.0 magnetic pogo port stays as an optional Bloom Dock charging path. |

The microcontroller never powers the servo from a GPIO or from its 3.3 V regulator. This follows the project rule that the servo must not be powered from an inadequate microcontroller output.

## 2. Pin map

| XIAO pin | GPIO | Net | Notes |
|---|---|---|---|
| D0 | 2 | BAT_SENSE | ADC1, 11 dB attenuation, 8-sample average |
| D1 | 3 | REED | internal pull-up, closed = LOW = on clasp; deep-sleep GPIO wake (RTC-capable on the C3) |
| D2 | 4 | BAT_TEMP | **v1.2:** 10 k B3950 NTC on the cell, to GND; 10 k from D5. ADC1 |
| D3 | 5 | SERVO_EN | HIGH = servo powered |
| D4 | 6 | SERVO_PWM | **v1.2 (was D2):** LEDC 50 Hz, 14-bit; 1 kΩ series resistor (220 Ω–1 kΩ all work; 1 kΩ is already in the parts list) |
| D5 | 7 | NTC_PWR | **v1.2:** powers the NTC divider only while measuring |
| 5V | – | USB-C VBUS | charge input (v1.1) |
| BAT+ / BAT- | – | battery | soldered pads under the board; **v1.2:** PTC fuse in series with BAT+ at the cell |
| D6–D10 | – | free | reserved: petal LED, Hall sensor for wing-set ID |

## 3. Firmware behaviour

* **Modes:** `rest`, `gentle` (slow breathing with random perched pauses), `flutter`, `custom` (`speed <Hz>`, `travel <deg>`), and `stop`.
* **Bloom personalities:** `bloom hydrangea|sakura|lavender|peony|lotus|jasmine|marigold` sets the gentle and flutter character to match the clipped-on wing set. The setting is stored in flash.
* **Smooth motion:**
  * Every stroke is a raised cosine, so velocity is zero at both ends.
  * Frequency and travel are slew-limited at 0.8 Hz/s and 25°/s, giving smooth acceleration and deceleration.
  * Wing angle is converted to servo angle through the kinematic table `theta_table.h`. That table comes from the same model the SolidWorks assembly solver matched to within 0.0005°, so the wing motion itself is the shaped motion, not the servo's.
* **Servo speed cap:** the peak crank speed is limited to 350 °/s, as an assumed SG90 capability at 3.7 V. Consequences:
  * Full 35° strokes are capped at about **1.5 Hz**.
  * Faster flutter uses shorter strokes, for example about 3 Hz at 15°.
  * The earlier 2.5 Hz full-stroke case remains a *structural* load case only.
* **Safe start:**
  * The servo is off at boot.
  * The PWM is set to the stored park pulse *before* the power FET switches on.
  * There is a 250 ms settle before any motion.
* **Rest:** after parking, the servo power is cut.
* **Battery:**
  * Below 3.50 V, only gentle mode is allowed.
  * Below 3.35 V, JULIE parks and enters deep sleep. The cell's PCM is the last line of defence at about 3.0 V.
* **Clasp removed for 2 s:** JULIE parks and enters deep sleep, waking when the reed switch closes again.
* **Control:** USB serial at 115200 baud, or BLE Nordic-UART service "JULIE" (works with any BLE UART app, for example nRF Connect or Serial Bluetooth Terminal). The same text commands work on both; type `help`.
* **Calibration (stored in NVS):**
  * `cal centre <µs>` sets the servo pulse at α = 0.
  * `cal usdeg <µs/deg>` sets the servo gain (default 10.3).
  * `cal dir ±1` sets the direction.
  * `cal save` stores them.

## 4. Power budget (estimates, not measured)

| State | Servo | MCU (BLE adv.) | Total | 400 mAh × 0.8 usable |
|---|---|---|---|---|
| Continuous flutter (full stroke, 1.5 Hz) | ~150 mA avg | ~30 mA | ~180 mA | **~1.8 h** |
| Gentle (≈40 % moving, rest of time servo powered and holding) | ~70 mA avg | ~30 mA | ~100 mA | **~3.2 h** |
| Rest (servo off, BLE on) | 0 | ~30 mA | ~30 mA | ~10 h |
| Deep sleep (off the clasp) | 0 | ~0.05 mA + 9.5 µA divider | ~0.06 mA | months |

The mechanical load is tiny. The SolidWorks-mass-property dynamics give a peak crank torque of 1.44 mN·m, or ~8.5 mN·m with friction and drag, against an SG90 continuous rating of ~44 mN·m. Servo current is therefore dominated by its own motor and gear losses. These numbers replace the earlier ~0.9 h figure, which assumed a 5 V boost converter at 85 % efficiency.

**SG90 at 3.7 V: the main electrical risk.** Datasheet ratings are at 4.8 V. At 3.7 V a typical SG90 still runs, with roughly 70–80 % of its speed and torque. Required torque is about 21 mN·m with a 2.5 safety factor, against roughly 120 mN·m stall at 3.7 V, so torque is not the issue. Speed and deadband behaviour must be checked on the bench.
**Plan B** (if the servo jitters or is too slow): add a TPS61023-class 5 V boost (about 3 × 2 mm) between the FET and the servo. Runtime then falls by about 15–20 %.

## 5. Waterproofing (IPX4 target: splashing water)

* The electronics live in the sealed pod: the PETG body plus a backplate with a 0.8 mm flat TPU gasket compressed by 6 × M2 screws.
* **No shaft passes through the wall.** The servo drives the crank through a 1.0 mm wall via the 4-magnet coupling, which is JULIE's core waterproofing idea.
* Charging (v1.1) is through the XIAO's USB-C, reached via a sealed window in the tail. The pogo pins are optional and potted in epoxy. The reed switch is fully internal.
* Not claimed: submersion (IPX7) or a tested IP rating. A splash test procedure is in `05_Manufacturing/ASSEMBLY_GUIDE.md`.

## 6. Bench bring-up (to do before installing anything in the pod)

1. Flash the XIAO over USB-C: `arduino-cli upload -p COMx --fqbn esp32:esp32:XIAO_ESP32C3 JULIE_Controller`.
2. Check `status` on the serial monitor. Battery should read 3.6–4.2 V; compare with a multimeter and correct `DIVIDER` if it is off by more than 2 %.
3. Servo on the bench (no linkage), powered from the LiPo through the FET board:
   * Run `cal centre 1500`, then `custom`/`travel` at low speed.
   * Measure current with a USB meter or a shunt.
   * Confirm there is no brown-out reset during start-up.
4. Measure servo speed at 3.7 V with `speed 1.5` and `travel 35`. If the servo cannot follow, lower `SERVO_MAX_DPS`.
5. Fit the magnet coupling and crank (section 7 of the Assembly Guide). Set `cal centre` so the wings sit at 0°, then `cal save`.
6. Run the reed test: remove the magnet; within 2 s the wings should park and the board should sleep (current below 1 mA). Bring the magnet back and the board should wake.
7. Log the measured currents and runtime in `06_Reports/TEST_LOG.md`, replacing the estimates above.

## v1.1: USB-C charging

**Placement:**
* The XIAO ESP32C3 has moved to z = 44–65 mm on the electronics shelf.
* Its USB-C receptacle faces the tail, with its mating face 0.4 mm inside the 1.6 mm rear wall.
* The wall window is 9.2 × 3.8 mm, larger than a USB-C plug shell (8.34 × 2.56 mm).
* **Plug reach:** the overmould stops at the wall, about 2.0 mm short of the receptacle face. Standard USB-C plugs tolerate that, but very fat overmoulds may not seat; check with your cable (TEST_LOG #17).

**Charging:**
* The XIAO charges the 1S LiPo from USB VBUS at the current set by its on-board charger. That value is **not verified here**; check Seeed's XIAO ESP32C3 documentation.
* Bench-measure the charge time with a USB meter (TEST_LOG #17).

**Firmware upload:** use the same port; `arduino-cli upload` is unchanged.

**Sealing:**
* The `JULIE_USB_C_Plug` (TPU 95A) stem is 0.05 mm per side oversize in the window; its flange and pull tab sit flush.
* Target is IPX4 splash with the plug in. **It is not waterproof while charging, and must never be charged wet.**
* The Bloom Case has a port cut-out, so you can charge without removing the case.

**Safety:**
* Charge on a non-flammable surface.
* The LiPo must have a PCM (already specified).
* Do not charge if the pod is swollen or hot.
