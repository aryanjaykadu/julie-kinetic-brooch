# JULIE: a kinetic butterfly brooch that blooms

JULIE is a wearable mechanical butterfly brooch, about 210 mm across.
* Two lace wings slowly "breathe" (0–35°), driven by one micro servo hidden in a sealed pod.
* A large 3D-printed flower pops on with magnets and hides the machine completely.
* Both the flowers and the wings are interchangeable. Each wing set has its own way of moving.

![JULIE with the Lily bloom and Sakura wings](renders/JULIE_v1.2_Lily_hero.png)

| | |
|---|---|
| ![Four flowers](renders/JULIE_v1.2_Big_Bloom_options.png) | ![Magnolia](renders/JULIE_v1.2_magnolia_hero.png) |
| Lily, Hibiscus, Magnolia and Lotus blooms | Magnolia bloom with Blue Hydrangea wings |

> **Status, honestly:** JULIE is fully designed in CAD, checked in simulation, and her firmware compiles. **She has not been printed or built yet.** Every image here is a render of the real CAD geometry, not a photograph. The first build is planned for January 2027.

## Build guide

**[JULIE Build Book (PDF, 29 pages)](build-book/JULIE_Build_Book.pdf)**: a LEGO-style, step-by-step picture guide drawn from the CAD model. It covers the parts list, magnet polarity, wiring and firmware, the 18 assembly steps, calibration, charging rules and troubleshooting.

[![Build book: finished brooch](build-book/img/finished.png)](build-book/JULIE_Build_Book.pdf)

## How she works
* **One motor, two mirrored wings.** A Scotch-yoke and twin connecting rods turn about 74° of servo rotation into exactly symmetric 0–35° wing motion. This was checked in the SOLIDWORKS assembly solver.

  ![Kinematic sweep](engineering/plots/kinematic_sweep.png)

* **No shaft through the wall.** The servo is sealed inside the pod. It drives the outside mechanism through a 4-pole magnetic coupling across a 1 mm wall. This makes the pod splash-resistant by design, and the coupling slips like a clutch if a wing gets caught.
* **Flowers that dodge the wings.** The flowers are generated procedurally. Each petal is lifted automatically until it clears the swept volume of the moving wings by at least 2.5 mm.
* **Torque checked before choosing the motor:** 21.2 mN·m design need, against 44 mN·m for the SG90 servo.
* **Electronics:**
  * Seeed XIAO ESP32-C3, SG90 servo, small LiPo battery, MOSFET-switched servo supply.
  * A reed switch wakes her when she is clipped on.
  * USB-C charging.
  * Bluetooth LE and USB serial control.
* **Battery safety:**
  * resettable fuse;
  * battery temperature sensor (motor off at 45 °C, shutdown at 55 °C);
  * sensor-fault lock-out and watchdog;
  * fibreglass sheets around the cell.

## What's in this repo

| Folder | Contents |
|---|---|
| [`build-book/`](build-book/) | 29-page LEGO-style build book ([PDF](build-book/JULIE_Build_Book.pdf)), with step pictures rendered from the CAD |
| [`renders/`](renders/) | Renders of v1.2 (big bloom flowers) and v1.1 |
| [`print-files/`](print-files/) | Printable STL files and [print settings](print-files/PRINT_SETTINGS.md) |
| [`firmware/`](firmware/JULIE_Controller/) | Arduino firmware for the XIAO ESP32-C3 |
| [`electronics/`](electronics/) | Wiring diagram and electronics design notes |
| [`engineering/`](engineering/) | Mechanism and torque calculations, FEA summary, safety design, parts list, plots |

Paths in the documents such as `02_SolidWorks/...` or `01_Engineering/calc/...` point to the full design project. That includes the native SOLIDWORKS parts and assemblies and the scripts that generate them, and it is kept private.

## Tools used
SOLIDWORKS 2025, Blender, PrusaSlicer, Python (NumPy, trimesh), Arduino (ESP32 core).

## Licence
© 2026 aryanjaykadu. Licensed under [Creative Commons Attribution-NonCommercial 4.0 International (CC BY-NC 4.0)](https://creativecommons.org/licenses/by-nc/4.0/). The full text is in [LICENSE](LICENSE).

You may print, build, remix and share JULIE for **non-commercial** purposes, if you credit the original design and link back here. Selling the design, the prints or built brooches requires permission.
