# JULIE: servo torque calculation and selection

The servo torque was calculated before any servo was chosen. Nothing has been bought.

## 1. Torque demand at the servo shaft

| Contribution | Value (mN·m) | Source |
|---|---|---|
| Wing loads reflected to the crank (2 wings, gravity + inertia + aero, 2.5 Hz full stroke) | 1.44 | rigid-body dynamics, SolidWorks mass properties (MECHANISM_CALCULATIONS §4) |
| Linkage losses (6 pin joints × 0.97, yoke slot 0.90, slider guide 0.90 → η ≈ 0.70) | +0.62 | 1.44 / 0.7 − 1.44 (hand model gives 2.13 total) |
| Crank rotor thrust friction: magnet axial pull 5.65 N × μ 0.3 (dry PETG) × mean radius 1.75 mm | 2.97 | hand calc |
| Servo internal thrust friction: the inner rotor is pulled toward the wall, loading the SG90 output bearing (5.65 N × μ 0.3 × r 2.0) | 3.39 | hand calc |
| **Total peak demand** | **8.48** | |
| **Design torque (safety factor 2.5)** | **21.2** | covers printed-part variation, dirt, cold |

Magnetic friction, not the wings, dominates the demand. This is the price of the sealed design. The wing-only demand is just 1.4 mN·m.

## 2. Speed demand

* Peak crank speed of the raised-cosine stroke = π f × (servo sweep).
* For the full 73.94° sweep: 1 Hz needs 232 °/s, 1.5 Hz 348 °/s, 2 Hz 465 °/s, 2.5 Hz 581 °/s.
* SG90 datasheet speed is 0.10 s/60° (600 °/s) at 4.8 V. At 3.7 V (battery direct) assume about 400 °/s.
* **Firmware decision:** cap at 350 °/s. That gives full stroke up to about 1.5 Hz, and faster flutter with shorter strokes.

## 3. Candidate servos (continuous rating = 25 % of stall, a conservative rule for hobby servos)

| Servo | Stall @4.8 V | Continuous (25 %) | Mass | OK for 21.2 mN·m? |
|---|---|---|---|---|
| **SG90 (TowerPro-class), nylon gears** | 1.8 kg·cm = 176 mN·m | 44 mN·m | 9 g | **yes, 2.1× margin** |
| MG90S, metal gears | 2.0 kg·cm = 196 mN·m | 49 mN·m | 13.4 g | yes (heavier) |
| ES08MA | ~1.6 kg·cm | 39 mN·m | 12 g | yes |
| 4.3 g sub-micro | 0.6 kg·cm = 59 mN·m | 14.7 mN·m | 4.3 g | **no** |

**Selected: SG90.**
* It is the lightest servo with margin.
* It is available everywhere, has the best cost, and its 22.8 × 12.2 mm body sets the pod size.
* At 3.7 V its stall torque is about 70 % of the rated value (~120 mN·m), so the 25 % rule still gives about 30 mN·m continuous, which is above 21.2.
* **To bench-verify:** speed and holding behaviour at 3.7 V (ELECTRONICS_DESIGN.md §6). The MG90S is a drop-in fallback (same footprint) if the nylon gears wear.

## 4. Structural margins (from SolidWorks Simulation; see `02_SolidWorks/Simulation/FEA_SUMMARY.md`)

| Part | Load case | FoS |
|---|---|---|
| Petal-Lock tongue (PETG) | wing pushed by hand until the clutch slips | 14 |
| Petal-Lock tongue | 2 N tip snag, mechanism blocked | 4.6 |
| Wing panel (PLA) | clutch-limited push | 1.6 |
| Wing panel (PLA) | 2 N tip snag, mechanism blocked | **0.68: action needed (v1.1 root collar / PETG wings)** |
| Servo mount ears | servo reaction 21.2 mN·m on 2 ears 22.8 mm apart, so 0.93 N per ear; ear section 3 × 3 mm in bending, arm 2 mm, σ = 6·0.93·2 / (3·3²) | ≈ 0.4 MPa, so FoS > 100 |

## v1.1 update (210 mm lace wings)

Recomputed with `sw_dynamics.py` from the new SolidWorks mass properties:
* wing + carrier 6.6 g (Hydrangea), COM arm 27.1 mm.
* Wing demand: **2.10 mN·m** at 2.5 Hz (v1.0 1.44).
* With linkage losses and the unchanged magnetic thrust friction, total peak demand is **9.36 mN·m**. **Design torque ×2.5 = 23.4 mN·m.**

**SG90 still selected:**
* 1.9× margin on the 44 mN·m continuous rating at 4.8 V;
* about 1.3× on the ~30 mN·m estimate at 3.7 V.

**Magnetic clutch:** load ≈ 6.0 mN·m against 17.95 mN·m slip, a 3.0× margin.

The MG90S remains the drop-in fallback if the bench test at 3.7 V is marginal.
