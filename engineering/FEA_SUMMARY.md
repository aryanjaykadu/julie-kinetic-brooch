# JULIE: FEA summary (SOLIDWORKS Simulation 2025, linear static)

All numbers below are **solver results** from studies saved inside the part files:
* `Parts/JULIE_Pivot_Right.SLDPRT`: studies `FEA_Pivot_Tongue_100Nmm` (0.5 mm mesh) and `FEA_Pivot_Tongue_mesh0p4` (0.4 mm mesh).
* `Parts/JULIE_Wing_Right.SLDPRT`: study `FEA_Wing_Tip_1N`.

They were run through the Simulation API by `Macros/dotnet/JulieFEA.cs`. Raw outputs: `fea_pivot_tongue.json`, `fea_pivot_tongue_mesh0p4.json`, `fea_wing_tip.json`.
Each study uses a **unit load**. Because the analysis is linear-elastic, the load cases are obtained by scaling (σ ∝ F).

Material data are project assumptions (library `Materials/JULIE_Materials.sldmat`), *not* measured:

| Material | E | Yield | Note |
|---|---|---|---|
| PETG (FDM, XY) | 2.0 GPa | 42 MPa | |
| PLA (FDM, XY) | 2.6 GPa | 40 MPa | |

FDM strength across layers (Z) is about 50–60 % of these values.

## 1. Wing carrier / Petal-Lock tongue (PETG)

* **Restraints:** hinge bore (Ø2.25) and lever pin hole (Ø1.95), both fixed. This represents the steel hinge pin and the connecting rod holding the lever.
* **Load:** pressure on the tongue's upper face (95.8 mm², centroid 7.55 mm from the hinge axis), sized to give 100 N·mm about the hinge. This is how the wing socket bears on the tongue when the wing is pushed toward the body.

| Mesh | σ_vM max | Max deflection |
|---|---|---|
| 0.5 mm | 6.30 MPa | 0.0445 mm |
| 0.4 mm | **6.89 MPa** | 0.0446 mm |

Deflection is converged. Peak stress is still rising slowly, which is typical of a fixture-edge concentration, so 6.89 MPa is used.

| Load case | Moment at hinge | σ_vM | FoS (vs 42 MPa) |
|---|---|---|---|
| Normal flapping (2.5 Hz, gravity + inertia + aero) | 1.6 N·mm | 0.11 MPa | > 300 |
| **Back-driven by hand: magnetic clutch slips** (17.95 mN·m crank ÷ min dθ/dα 0.419) | 43 N·mm | 2.96 MPa | **14** |
| 2 N snag at the wing tip with the mechanism blocked (66.9 mm arm) | 134 N·mm | 9.2 MPa | **4.6** |

The tongue is not a weak point, even with Z-direction derating (FoS ≥ 2.5 for the blocked snag).

## 2. Wing panel, Blue Hydrangea (PLA)

* **Restraint:** the 5 Petal-Lock pocket faces (where the wing sits on the tongue).
* **Load:** 1 N total, as a pressure on the upward-facing faces beyond x = 65 mm (600.5 mm², mean arm 51.5 mm from the hinge). This represents a fingertip or snag near the tip.
* **Mesh:** 0.5 mm.
* **Result per 1 N:** σ_vM max **29.6 MPa**, tip deflection **6.0 mm**.

| Load case | Equivalent tip force | σ_vM | FoS (vs 40 MPa) |
|---|---|---|---|
| Normal flapping loads | 0.03 N | 0.9 MPa | ~40 |
| **Wing pushed by hand until the clutch slips** (43 N·mm) | 0.83 N | 24.7 MPa | **1.6** |
| 2 N tip snag with the mechanism blocked | 2 N | 59 MPa | **0.68: root can break** |

**Limitations (honest):**
* The 0.4 mm membrane is meshed with only about one solid element through its thickness, so the panel is over-stiff. Real deflection will be larger, and membrane bending stress may be under-predicted.
* The peak is likely at the edge of the fixed pocket faces, which is a stress concentration or partial singularity.
* Treat the wing figures as indicative. A shell-mesh study or a physical bend test of a printed wing is recommended.

**Engineering conclusion and decision for v1.1:** the wing root is JULIE's structural weak point under abuse. It is not a weak point in normal use, and the magnetic clutch protects it in the common "someone touches the wing" case (FoS 1.6). Recommended changes, not yet modelled:
1. A 0.8 mm thick **root collar** (veins merge into a solid band 6 mm wide around the socket).
2. Print the wings in **PETG**. It is more ductile, so it bends instead of snapping.
3. Rely on the Petal-Lock magnet as a **breakaway fuse** for outward pulls (wing pops off rather than breaking).

## 3. Not analysed by FEA (covered by hand calculation)

| Item | Reason |
|---|---|
| Backplate and pod | loads are below 1 N (servo reaction 8.5 mN·m) |
| Servo mount | the SG90 reaction torque (≤ 21 mN·m design) on 2 × 3 mm ears gives below 1 MPa (hand calc in SERVO_TORQUE_CALCULATIONS.md) |
| Clasp / brooch pin | a 77 g brooch with 5 g shock is about 3.8 N on a Ø0.9 mm steel pin seat; to be verified by a pull test on the print |

## 3. v1.1 wing (210 mm, 0.2 mm membrane, spar ribs): scaled, not re-solved

A new solid-element study was **not** run: the 0.2 mm membrane would need about 10× the elements, and free RAM was about 0.4 GB.

`01_Engineering/calc/v11_checks.py` compares root cross-sections (x = 31.8–55 mm) of the exported v1.0 and v1.1 wings. It scales the v1.0 result above by the worst section-modulus × lever-arm ratio, giving **≈ 33 MPa per 1 N tip load** (v1.0 29.6). Load arm: 74.9 mm (v1.0 53.9).

| Load case | v1.0 FoS | v1.1 FoS (scaled) |
|---|---|---|
| Wing pushed until the clutch slips (43 N·mm) | 1.6 | **2.1** |
| 2 N tip snag, mechanism blocked | 0.68 | **0.61** (known weak point; breakaway and PETG mitigations unchanged) |

**Recommended:** a shell-element study once more memory is free, plus the physical bend test (TEST_LOG #15).
