# PropellerLab

A C++17 model of an isolated multirotor propeller in hover. Give it a thrust target and it calculates how fast three blade shapes must turn, how much torque they take and how much shaft power they use. It also exports cross sections for CAD.

[![PropellerLab demo cover showing the reference propeller and design target](media/PropellerLab-Cover.png)](media/PropellerLab-Demo.mp4)

[Watch the 40-second demo](media/PropellerLab-Demo.mp4) · [Rotate the reference propeller on GitHub](cad/Propeller_Reference.stl) · [Download the reference STEP solid](cad/Propeller_Reference.step)

## Run it

**Windows.** Extract or clone the complete repository. Double-click **Run-Windows.cmd**. It finds an installed Microsoft C++ compiler or a recent MinGW g++, compiles the source, and leaves the results on screen. For Microsoft’s compiler, install the **Desktop development with C++** workload. The same launcher accepts arguments from a terminal, for example `Run-Windows.cmd --thrust 5.50`. [Microsoft installation guide](https://learn.microsoft.com/en-us/cpp/build/vscpp-step-0-installation?view=msvc-170)

**Linux, macOS or a GitHub Codespace.** In a terminal at the repository root with a C++17 compiler installed, run:

```sh
g++ -std=c++17 -O2 src/hover.cpp -o hover
./hover --thrust 4.80
```

To use a Codespace after uploading the repository, open **Code → Codespaces → Create codespace** and use its terminal. [GitHub instructions](https://docs.github.com/en/codespaces/developing-in-a-codespace/creating-a-codespace-for-a-repository)

The program writes `comparison.csv`, `bench.csv` and one section-coordinate CSV per design into `output/`. The [examples](examples/) contain the results of the default run. To try modifying only the outer fifth of each blade and keep those results in a separate folder:

```sh
./hover --thrust 4.80 --tip-start 0.80 --out output/outer-fifth
```

## The design experiment

NASA Langley reports a weight of 4.32 lb and a propeller diameter of 10 in for its four-rotor IMPACT test vehicle. In level hover, equal load sharing gives about 4.80 N per rotor. Those numbers set the design target. For the reference blade, the model uses selected chord and twist stations from APC’s 10×4.5 MR geometry. The APC blade is an independent comparison geometry. [NASA, Table 7](https://ntrs.nasa.gov/citations/20250000954) · [APC geometry data](https://www.apcprop.com/propeller-technical-data-files/10x45MR-PERF.PE0)

**Chord** is the width of a blade section from its leading edge to its trailing edge. Starting at 70% of the radius, the program gradually changes the local chord multiplier toward 0.90 or 1.10 at the tip. The reference multiplier is 1.00. At roughly 90% of the radius, the chords are 11.96, 12.79 and 13.63 mm. Each design uses two blades, 254 mm diameter and the same twist distribution.

| Design | Thrust (N) | RPM | Torque (N·m) | Shaft power (W) |
|---|---:|---:|---:|---:|
| Narrow | 4.80 | 6,666 | 0.0602 | 42.00 |
| Reference | 4.80 | 6,626 | 0.0606 | 42.04 |
| Wide | 4.80 | 6,587 | 0.0610 | 42.08 |

The wider blade reaches the target at a lower speed and draws more torque. The predicted difference between the narrow and wide blades is **0.08 W**. Establishing a real efficiency difference would require measured shaft torque and RPM at equal thrust.

## How the program calculates hover

1. From the requested thrust `T`, estimate a uniform induced airspeed through the rotor disk: `vi = sqrt(T / (2 * rho * A))`, with air density 1.225 kg/m³ and disk area `A = pi * R²`.
2. Divide the aerodynamic span into 128 radial strips. For each strip, combine its rotational speed with the induced axial speed, use local twist to calculate angle of attack, and resolve lift and drag into axial thrust and shaft torque.
3. Use bisection on angular speed until the total thrust from the two blades matches the input. Calculate mechanical shaft power as `P = torque * angular_speed`, with angular speed in radians per second.
4. Write the results and blade section coordinates. The C++ calculation uses the standard library. The optional CAD generator reads the section files and creates the solids.

See [the C++ source](src/hover.cpp) and [NASA Glenn's explanation of propeller momentum theory](https://www1.grc.nasa.gov/beginners-guide-to-aeronautics/propeller-thrust/).

## Comparison with bench measurements

At each published thrust, the program predicts RPM for its reference shape. All four points come from Innov8tive Designs tests of the APC 10×4.5 MR on the Cobra CM-2217/20 motor.

| Measured thrust (N) | Measured RPM | Predicted RPM | RPM error |
|---:|---:|---:|---:|
| 3.18 | 4,708 | 5,389 | +14.5% |
| 4.58 | 5,626 | 6,475 | +15.1% |
| 6.20 | 6,508 | 7,531 | +15.7% |
| 8.58 | 7,536 | 8,859 | +17.6% |

The model uses a simple capped lift curve and quadratic drag polar, uniform inflow and an unloaded inner span. Reynolds effects, wake swirl and tip losses are omitted. The positive RPM bias limits the absolute predictions. The manufacturer lists motor electrical input power, while this model calculates mechanical power at the shaft. The four points check RPM only. [4S partial-throttle data](https://innov8tivedesigns.com/images/specs/CM-2217-20-APC-10x45-MR-Perf-4S.pdf) · [3S full-throttle data](https://www.innov8tivedesigns.com/images/specs/Cobra-CM-2217-20-Specs.htm)

## Open the CAD

Open any of the three STEP solids in [cad/](cad/) with SolidWorks 2023. Each file contains one two-blade propeller with a hub. The section thickness and hub geometry are modeling assumptions. The parts illustrate the aerodynamic study. Structural loading, fatigue and motor fit are outside its scope.

The [SolidWorks guide](cad/SOLIDWORKS.md) covers opening, saving as a part, recording a native clip and replacing the demo's closing shot. To regenerate the solids after changing the C++ inputs, run the solver, then run the following with **Python 3.11** and CadQuery. The checked-in STEP files are ready to open directly.

```sh
python -m pip install cadquery==2.7.0
python tools/build_cad.py --sections output --out cad
```
