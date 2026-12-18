# JULIE: mechanism design and calculations

Scripts: `calc/mechanism_calcs.py` (kinematics, loads, coupling) and `02_SolidWorks/Macros/sw_dynamics.py` (dynamics with SolidWorks mass properties).
Figures: `calc/figures/kinematics.png`, `torque.png`, `coupling.png`, `02_SolidWorks/Motion_Studies/kinematic_sweep.png`, `dynamics_sw_massprops.png`.

## 1. Concept: why this mechanism

Requirement: **one** micro servo moves **two** wings symmetrically through 30–40°, inside a waterproof wearable.

| Option considered | Verdict |
|---|---|
| Servo horn directly on one wing, gears to the other | gear backlash makes the wings asymmetric; the shaft must pierce the seal |
| Two servos | double the mass, current and cost; must be synchronised |
| **Crank → Scotch-yoke slider → 2 rods → 2 wing levers** (chosen) | the slider translates only along Y, so both wings are driven by **the same input**: **exact mirror symmetry**, no backlash path between them |

Waterproofing decision: the servo shaft **does not pass through the pod wall**. Instead:
* An inner 4-magnet rotor on the servo turns an outer 4-magnet rotor (the crank) through a 1.0 mm PETG wall.
* There are no shaft seals to leak or wear.
* The coupling also works as a **slip clutch** that protects the wings, gears and fingers.

## 2. Kinematics

Symbols (all in `DESIGN_PARAMETERS.md`): crank radius r = 4, lever L = 8 at offset β = −17.5°, rod l = 5, hinges at (±18.1, 12).

* Slider position: `y_s = shaft_y + r·sin α`. The yoke slot converts crank rotation into pure Y translation.
* Rod pin on slider: (x_sp, y_s − d). The values **x_sp = 10.470 and d = 4.5 are synthesised** so that at α = 0 the rod is vertical with the wing at mid-stroke.
* Wing angle θ(α): solve `|tip(θ) − pin(α)| = l` with `tip(θ) = (x_h − L cos(θ+β), y_h − L sin(θ+β))`. The assembled branch is chosen (root nearest mid-travel).

| Result | Value |
|---|---|
| Servo angle for θ = 0 / 35° | +36.971° / −36.971° (sweep 73.94°, well inside the SG90's 180°) |
| Gear ratio dθ/dα | 0.419 – 0.500 (nearly linear) |
| Max rod tilt | 4.25° |
| Max transmission-angle deviation | 17.5° (0° = ideal, 90° = lock); healthy |
| Yoke pressure angle (max) | 36.97° |
| Slider stroke | 4.81 mm |

### SolidWorks verification (assembly solver)

`kinematic_sweep.py` drives the crank of `JULIE_Final_Assembly.SLDASM` with a temporary angle mate in 9 steps. It reads the wing transforms back from SolidWorks.

| Crank step (°) | 0 | −9.24 | −18.49 | −27.73 | −36.97 | −46.21 | −55.46 | −64.70 | −73.94 |
|---|---|---|---|---|---|---|---|---|---|
| Wing R (SW) | 0.000 | 4.064 | 8.431 | 12.979 | 17.598 | 22.191 | 26.674 | 30.969 | 35.000 |
| Wing L (SW) | identical | | | | | | | | |
| Python model | 0.000 | 4.064 | 8.431 | 12.979 | 17.598 | 22.191 | 26.674 | 30.969 | 35.000 |

* The maximum difference is **0.0005°**. Left and right are identical, which confirms exact symmetry and a 1-DOF mechanism.
* **Interference detection** (SolidWorks InterferenceDetectionManager) at every step: **no unintended interference**. The same 6 pairs are reported at every step, and all are designed fits:
  * gasket compression (0.2 mm squeeze, 50.8 mm³);
  * the SG90 spline pressed into the inner rotor (1.9 mm³);
  * the two Ø2.00 hinge pins pressed into Ø1.95 holes in the body and in the backplate (0.47 mm³ each).

  The pins run with clearance in the wing carriers.
  * Earlier false results came from components inserted at their bounding-box centre. That was fixed by forcing an identity transform.
  * Two real clashes were found and fixed: battery against the pod floor, and servo mount against the body and gasket.

## 3. Loads on the wings

Per wing, about the hinge (worst orientation: brooch face-up, so the wings lift their own weight):

* Gravity: m g d cos θ. SolidWorks gives wing + carrier = 5.87 g, COM arm 22.0 mm, so **1.27 mN·m**.
* Inertia: I θ̈. SolidWorks gives I_hinge = 4 859 g·mm² (Hydrangea) and 5 085 g·mm² (Sakura).
* Aerodynamic: quasi-steady flat plate, Cd = 2.5. Below 0.02 mN·m, so negligible.

## 4. Dynamics (crank torque, rigid and frictionless)

Lagrange: `T = M(α)α̈ + ½M'(α)α̇² + dV/dα`. This uses SolidWorks mass properties for every moving part and the SolidWorks-verified kinematics. The drive profile is the same as in the SolidWorks motion study, `α = α_hi − A(1 − cos 2πft)`.

| Case | Peak crank torque | RMS |
|---|---|---|
| Hydrangea 1 Hz | 1.25 mN·m | 1.09 |
| Hydrangea 2 Hz | 1.34 mN·m | 1.09 |
| Hydrangea 2.5 Hz | **1.44 mN·m** | 1.12 |
| Sakura 2.5 Hz | 1.48 mN·m | 1.15 |

Cross-check with the independent hand model (shapely wing masses, η = 0.7): 2.13 mN·m ÷ 0.7 ≈ 1.49 mN·m frictionless, against 1.44 mN·m. The two agree within 3 %.

### SolidWorks Motion Analysis

* `JULIE_Motion_Study` (Motion Analysis, rotary motor with the expression above, gravity −Y) is **created and solves** in SolidWorks 2025 Student Edition (`Calculate` returns True).
* Its result plots **could not be exported automatically**: the 2025 API ignores the plot-axis setters, both late-bound from Python and early-bound from C#. This is documented in `sw_dynamics.py`.
* To view the motor-torque plot: open the assembly, go to the study tab, then Results and Plots, then Motor torque. **No numbers from that study are claimed in this report.**

## 5. Magnetic coupling (charge model)

* 4 × Ø5 × 2 N35 per rotor, alternating poles, pitch radius 5.2 mm, magnet-to-magnet gap 1.8 mm (0.4 running gap + 1.0 wall + 0.4).
* The faces are discretised and the Coulomb force between surface charges is summed. Validation: one coaxial pair at 1.8 mm gives 1.27 N, which is the expected order for N35 Ø5 × 2.

| Option | Peak torque | Axial pull | Stiffness |
|---|---|---|---|
| 4 × Ø4 × 2 N35 | 8.6 mN·m | 3.3 N | 0.52 mN·m/° |
| 4 × Ø4 × 2 N52 | 12.6 | 4.8 | 0.77 |
| **4 × Ø5 × 2 N35 (selected)** | **17.95** | 5.65 | 0.86 |

* Required torque is 8.48 mN·m (section 6 of SERVO_TORQUE_CALCULATIONS.md), so the **slip margin is 2.1**.
* Lag at peak load is about 9.9°. That is not a problem: the firmware drives the wing angle and the lag only phase-shifts the motion slightly.
* As a clutch, the coupling limits the moment that can reach the wing root to about 43 N·mm. The FEA uses this (`02_SolidWorks/Simulation/FEA_SUMMARY.md`).
* **To verify physically:** print a coupling test coupon and measure the slip torque with a spring scale on a 20 mm arm (expected about 0.9 N).
