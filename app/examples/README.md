# Example projects

Three power systems with their scenarios, to try the application without
building a network first. Open one with **File > Load** and its project file
(`.etp`), then simulate the scenarios in **TD Analysis** with the software
simulator. No hardware is needed.

| Project | Buses | Generators | Loads | Scenarios |
| --- | --- | --- | --- | --- |
| [`5-bus/5-bus.etp`](5-bus/5-bus.etp) | 5 | 4 (three classical, one 1.1 model) | 1, constant impedance | 3 |
| [`18-bus/18-bus.etp`](18-bus/18-bus.etp) | 18 | 6 classical | 8, constant current | 1 |
| [`59-bus/59-bus.etp`](59-bus/59-bus.etp) | 59 | 11 classical | 46, constant current | 1 |

Each scenario is a three-phase fault in the middle of a branch:

- **5-bus**: scenario 0 clears the fault after 0.2 s and stays stable; the
  critical clearing time is about 0.33 s. Scenarios 1 and 2 clear it after
  70 ms by tripping the branch; they are inactive in the file, so the
  critical clearing time search skips them.
- **18-bus**: the fault is cleared after 70 ms by tripping branch 6, and the
  system stays stable.
- **59-bus**: the fault is cleared after 0.6 s, too late: one generator loses
  synchronism. The critical clearing time is about 0.41 s.

These figures come from the software simulator in this repository. The tests in
[`../tests/`](../tests/) load these projects and check that the power flow
solves and that each scenario stays stable or not, as above.

The files come from the test cases used when the application was developed at
ELAB, EPFL. They are unchanged except for the power systems' names, line
endings and trailing spaces, and the faults' resistance and reactance: 1e-6 pu
instead of zero. A zero gives the simulator infinite admittances, whose result
depends on the compiler's complex arithmetic (the MSVC build found the 59-bus
case stable); 1e-6 pu gives the same results as zero does with GCC. The
project files have no schematic or mapping, so the power system opens without
a drawing and is not mapped onto the emulator.
