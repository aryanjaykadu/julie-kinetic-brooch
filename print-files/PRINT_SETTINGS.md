# JULIE: print settings

Target machine: any well-tuned **0.4 mm FDM** printer (model still unknown, so this is an open item). No slicer is installed on this PC yet, and installing one (e.g. PrusaSlicer or OrcaSlicer, both free) needs your permission.
STL files: `05_Manufacturing/STL/` (exported from the native SolidWorks parts, mm units). All parts are modelled in the assembly frame, so **re-orient each one in the slicer** as listed.

## Material per part

| Part | Material | Qty | Orientation on bed | Layer | Walls / infill | Supports | Mass (SolidWorks) |
|---|---|---|---|---|---|---|---|
| Central_Body (sealed pod) | PETG | 1 | back opening face-down | 0.12 mm | 4 walls, 40 % gyroid | tree, outer canopy only | 11.0 g |
| Backplate | PETG | 1 | flat, outer face down | 0.12 | 4 walls, 50 % | none | 10.6 g |
| Gasket | TPU 95A | 1 | flat | 0.2 | 100 % | none | 0.25 g |
| Servo_Mount | PETG | 1 | base down | 0.12 | 4 walls, 60 % | none | 5.0 g |
| Magnet_Rotor_Inner | PETG | 1 | magnet pockets up | 0.08 | 100 % | none | 1.0 g |
| Crank (outer magnet rotor) | PETG | 1 | magnet pockets up, pin vertical | 0.08 | 100 % | none | 0.6 g |
| Yoke_Slider | PETG | 1 | flat | 0.08 | 100 % | none | 0.5 g |
| Connecting_Rod L/R | PETG | 2 | flat | 0.08 | 100 % | none | 0.06 g each |
| Pivot L/R (wing carrier + lever + tongue) | PETG | 2 | tube axis vertical, lever on the bed | 0.08 | 100 % | none | 1.4 g each |
| Wing L/R, Blue Hydrangea | PLA (silk or translucent) | 2 | membrane flat on a textured PEI sheet | 0.2 first layer, then 0.12 | membrane = 2 layers, veins solid | none | 4.4 g each |
| Wing L/R, Sakura | PLA | 2 | as above | | | | 4.5 g each |
| Cover (canopy) | PETG or silk PLA | 1 | top down on supports, or split in slicer | 0.12 | 3 walls | tree | 4.3 g |
| Clasp_Shoulder | PETG | 1 | dovetail up | 0.12 | 4 walls, 60 % | none | 3.8 g |
| Bloom_Dock | PLA | 1 | base down | 0.2 | 3 walls, 15 % | none | 23.0 g |

PETG is used for every load-path and sealing part. Its toughness, creep resistance and 70–80 °C glass transition survive a summer car dashboard better than PLA (~55 °C). PLA is used only for wings, where colour, silk sheen and stiffness matter most and the loads are tiny.

## Wings: the jewellery finish

1. Print the **membrane** (first 0.4 mm) in a translucent or "crystal" PLA in the Bloom's light colour.
2. **Colour change** (M600 or pause) at the layer where the veins start, z = 0.4 mm above the bed. Switch to a silk/metallic PLA in the Bloom's vein colour.
3. The raised flower motifs are part of the vein layers. For a two-tone flower, add a second colour change at z = 1.0 mm (top of the veins) and paint the motif tops.

| Bloom | Membrane | Veins / rim | Accent |
|---|---|---|---|
| Blue Hydrangea (signature) | translucent periwinkle | silk silver | pearl white flower |
| Sakura | translucent blush pink | silk rose gold | white |
| Lavender Mist | translucent lilac | silk silver | deep violet |
| Peony Dream | translucent peony pink | silk gold | coral |
| Lotus Pearl | pearl white | silk champagne | soft pink |
| Jasmine Night | translucent midnight blue | silk gold | ivory |
| Marigold | translucent peach | silk copper | gold |

* Print at **≤ 40 mm/s** with the part-cooling fan at 100 %, and turn on "detect thin walls".
* Wings (v1.1): the membrane is **one 0.2 mm first layer**, so print it in translucent filament with a clean, level bed. Veins are 0.9 mm, spar ribs 0.9 × 1.8 mm, with Ø4 mm eyelets. (v1.0 was 0.4 mm membrane plus 1.0 mm veins.) Check in the slicer preview that every vein is at least 2 perimeters wide (vein width 1.2 mm; 2 × 0.45 mm lines).

## Precision features: print a test coupon first

| Feature | Design size | Check |
|---|---|---|
| Hinge bore (2 mm steel pin, running) | Ø2.25 | the pin turns freely with no wobble; ream with a 2.2 mm drill if tight |
| Lever pin hole (press) | Ø1.95 | the pin presses in by hand or with a vice |
| Petal-Lock socket on tongue | 0.2 mm clearance | the wing slides on with light force and the magnet snaps it home |
| Magnet pockets Ø5 × 2 | Ø5.1, depth 2.1 | the magnet presses in and is held with a drop of CA glue |
| Coupling wall (pod front) | 1.0 mm | must be **pin-hole free**: 100 % solid, 3 perimeters + 0 % gap, 0.08 mm layers |

## Sealing details

* Print the Central_Body with **4 perimeters and ≥ 5 top/bottom layers**. PETG at 240–245 °C and 0.12 mm layers gives good layer fusion.
* After printing, brush one thin coat of clear epoxy or nail-polish top coat on the inside of the coupling window and the pogo bosses. FDM walls can weep under pressure; this closes the porosity.
* The TPU gasket is compressed 25 % (0.8 → 0.6 mm) by the 6 M2 screws. Do not over-tighten.

## v1.1 Bloom Crowns

* Print flat-side-down (the base on the bed) with no supports.
* Settings: 0.10 mm layers, 2 perimeters, 20 % infill.
* **Magnet pause:** none needed. The magnets are glued in afterwards from below, through the stud recesses.
* **Colour:** the layers step at 0.4 / 1.9 / 3.4 / 4.7 mm above the base. Add filament changes at those heights for a graded flower, or use one silk filament.
