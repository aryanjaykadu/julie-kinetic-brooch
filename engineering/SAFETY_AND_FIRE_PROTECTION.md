# JULIE: safety and fire protection (v1.2)

**Status:** designed, modelled and compiled. **Nothing has been built or tested yet.** Every protection below must be checked on the bench (section 7) before JULIE is worn.

## 1. What "fire-proof" can and cannot mean here

JULIE carries a lithium-polymer cell, and no small wearable with a lithium cell is fire-proof. A damaged, over-charged or shorted cell can vent hot gas and burn. Printed PLA, PETG and TPU are flammable plastics too: none of them is flame-retardant.

The design therefore aims at two things:

1. **Make a fault very unlikely.** Each failure that can heat the cell gets two independent protections.
2. **Make any fault that does happen as small and as slow as possible,** with a non-flammable barrier between the cell and the plastic.

## 2. Hazards and protections

| Hazard | Cause | Protection 1 | Protection 2 | Type |
|---|---|---|---|---|
| Short circuit | pinched or worn wire, solder bridge, metal in the pod | cell's own protection circuit (PCM) | **PTC fuse, 0.75 A hold / 1.5 A trip**, at the cell + lead before anything else | hardware |
| Over-current | servo jammed (stall about 0.65 A) | PTC fuse | firmware: servo unpowered at boot and at rest; wings parked when the brooch is taken off | hardware + firmware |
| Over-discharge (damages the cell, makes later charging dangerous) | flat battery | firmware cut-out at 3.35 V, then deep sleep | PCM cuts at about 3.0 V | firmware + hardware |
| Over-charge | charger fault | XIAO charge IC stops at 4.2 V | PCM over-charge cut at about 4.25–4.3 V | hardware |
| Cell overheating | hot day, hard running, internal fault | **NTC on the cell:** ≥ 45 °C motor off; ≥ 55 °C full shut-down, re-check every 2 min | 30-minute limit on continuous flutter; motion locked while warm (re-enabled below 40 °C) | firmware |
| Temperature sensor broken | NTC wire off or shorted | firmware treats open or short as a fault: **motion locked** | status reports "sensor fault" | firmware |
| Firmware hang | software bug | loop watchdog resets the board | the servo boots **unpowered** | firmware + hardware |
| Cell punctured or crushed | screw, sharp edge, swelling cell pressed against the case | 0.5 mm FR4 fibreglass sheet on both faces of the cell | 2.4 mm swell gap kept in the 8 mm bay (CAD) | mechanical |
| Flame reaching the plastic | cell venting | FR4 sheets (fibreglass laminate; FR4 is a flame-retardant grade) | Kapton tape on the cell edges, pads and tabs; silicone (not PVC) wires | mechanical |
| Water | rain, spills (IPX4 = splashes only) | TPU gasket and USB-C plug | never charge wet: dry it first | mechanical / user |

The firmware **cannot** stop the XIAO's charger. It is a hardware circuit that runs whenever USB is plugged in. Safe charging therefore depends on the hardware (charge IC + PCM) and on the charging rules in section 5.

## 3. Changes made in v1.2

| Area | Change | File |
|---|---|---|
| Firmware | Battery-temperature cut-out (45 / 55 °C), sensor-fault lock-out, loop watchdog, 30-minute fast-mode limit; temperature shown in `status`. **Compiles:** 50 % flash, 5 % RAM. | `04_Electronics/Firmware/JULIE_Controller/JULIE_Controller.ino` (old: `JULIE_Controller_v1.1_backup.ino.txt`) |
| Pins | Servo signal moved D2 → D4; D2 = NTC, D5 = NTC power | firmware, `ELECTRONICS_DESIGN.md` §2, `Wiring/JULIE_wiring.svg/.png` |
| Battery | 802025 (8 mm) → **402025 (4 mm)** between two 0.5 mm FR4 sheets; 2.4 mm swell gap left in the bay | `02_SolidWorks/Macros/build_parts.py` `battery_dummy()` |
| CAD check | Battery part rebuilt (5.98 g, modelled estimate), both assemblies rebuilt; wing-motion interference sweep 0–35°: **0 unintended interferences** in both | `kinematic_sweep.py` |
| Wiring | PTC fuse at the cell; NTC divider | `Wiring/JULIE_wiring.svg` |

**Mass:** about 2.5 g lighter than the 802025 estimate (5.98 g vs 8.5 g modelled). This is still an estimate.

**Runtime trade-off:** the thinner cell holds less energy. The Quartz listing says 480 mAh for a 4 × 20 × 25 mm cell. That is about twice what cells of this size normally hold, so **treat 480 mAh as doubtful** and expect roughly half the runtime of the earlier design until it is measured. Measure the real capacity on the bench (section 7).

## 4. Charging current check (important)

A LiPo should normally be charged at no more than its 1C rate: 200 mA for a 200 mAh cell. The XIAO's charge current is **not verified** here (see `ELECTRONICS_DESIGN.md` v1.1).

- On the first charge, measure it with a USB power meter.
- If the measured charge current is above the cell's real capacity in mA, **do not use that cell.**
- In that case, choose a larger cell that still leaves the FR4 sheets and a swell gap. A 602025 (6 mm) leaves 1 mm of gap. That would be a design change: ask before making it.

## 5. Rules for charging and wearing

Printed on a card for the wearer.

**Charging**

1. Take the brooch off. **Never charge it while it is worn, in a bag or pocket, or while asleep.**
2. Pop the flower off. The petals are thin PLA.
3. Charge on a hard, non-flammable surface: a ceramic plate, tile or steel tin. Never on a bed, sofa or carpet.
4. Use a normal phone charger (5 V). Stay nearby, and unplug once it is full.
5. Dry it first if it got wet.
6. If it gets hot to the touch, smells, hisses or looks swollen: unplug it, put it on the tile away from anything that burns, and do not use it again.

**Wearing**

1. The brooch switches off on its own about 2 seconds after it is taken off the clasp.
2. Don't leave it in a hot car or in direct sun on a dashboard. The battery should stay below about 45 °C.
3. If the wings stop by themselves and won't restart, it may have switched off because it was warm. Take it off and let it cool.

**Storage**

1. Store it half charged, somewhere cool and dry.
2. A swollen battery must be replaced. Never press it back into the pod.

## 6. Other safety points

| Item | Risk | Measure |
|---|---|---|
| Neodymium magnets (about 20) | swallowing two magnets is a serious medical emergency, especially for children and pets; strong magnets near pacemakers | magnets glued into closed pockets (epoxy); keep spare magnets away from children and pets; wearers with a pacemaker or ICD should not wear it on the chest |
| Moving wings | pinch on fingers or hair | 35° travel, slow; wings stop when the brooch is taken off; the servo is weak (0.65 A stall) |
| Pin back | skin prick; nickel allergy | buy nickel-free or stainless pin backs; fasten the pin over clothing only, never in skin |
| Hot surface | warm pod against the body | the pod sits on clothing; firmware stops the motor at 45 °C |
| Adhesive | skin irritation | no adhesive on skin (project rule); glue is used inside the parts only |
| Solder | lead | use lead-free solder; wash hands after soldering |

## 7. Bench tests before it is worn (none done yet)

| # | Test | Pass |
|---|---|---|
| S1 | Look under the cell's tape for the PCM board | board present; otherwise **reject the cell** |
| S2 | Measure the real cell capacity (discharge at about 100 mA to 3.0 V) | record it; use it for S3 |
| S3 | USB charge current, using a USB meter | at or below 1C of the S2 capacity |
| S4 | Cell temperature while charging, with the `status` command or a thermometer every 10 min | stays below 40 °C |
| S5 | NTC reading: room temperature, then warmed by a finger | reads about 25 °C, then rises |
| S6 | Unplug the NTC lead | `status` shows sensor fault; wings will not move |
| S7 | Warm the cell area gently with a hair dryer (**not a heat gun**), on a tile, while watched | motor stops at about 45 °C |
| S8 | Stall the servo by holding the wing for 2 s | servo keeps working; the PTC does not trip at normal stall; nothing gets warm |
| S9 | 60 min of flutter on the bench | cell below 40 °C; drops to gentle mode after 30 min |
| S10 | Splash test (IPX4) | no water inside the pod |

Record the results in `06_Testing/TEST_LOG.md`. Nothing here counts as passed until the test has actually been done.
