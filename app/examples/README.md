# Example projects

Four power systems with their scenarios, to try the application without
building a network first. Open one with **File > Load** and its project file
(`.etp`), then simulate the scenarios in **TD Analysis** with the software
simulator. No hardware is needed.

| Project | Buses | Generators | Loads | Scenarios |
| --- | --- | --- | --- | --- |
| [`5-bus/5-bus.etp`](5-bus/5-bus.etp) | 5 | 4 (three classical, one 1.1 model) | 1, constant impedance | 3 |
| [`9-bus/9-bus.etp`](9-bus/9-bus.etp) | 9 | 3 classical | 3, constant impedance | 1 |
| [`18-bus/18-bus.etp`](18-bus/18-bus.etp) | 18 | 6 classical | 8, constant current | 1 |
| [`59-bus/59-bus.etp`](59-bus/59-bus.etp) | 59 | 11 classical | 46, constant current | 1 |

Each scenario is a three-phase fault on a branch:

- **5-bus**: scenario 0 is a fault in the middle of branch 4, cleared after
  0.2 s; it stays stable, and the critical clearing time is about 0.33 s.
  Scenarios 1 and 2 clear it after 70 ms by tripping the branch; they are
  inactive in the file, so the critical clearing time search skips them.
- **9-bus**: the WSCC 9-bus system (Anderson and Fouad, *Power System Control
  and Stability*). A fault at bus 7, at the end of line 5-7, is cleared after
  5 cycles (83 ms) by tripping the line; it stays stable, and the critical
  clearing time is about 0.16 s. Its power flow matches the published
  solution, which the tests check.
- **18-bus**: a fault in the middle of branch 6, cleared after 70 ms by
  tripping the branch; it stays stable.
- **59-bus**: a fault in the middle of branch 6, cleared after 0.6 s, too
  late: one generator loses synchronism. The critical clearing time is about
  0.41 s.

The stability results and critical clearing times come from the software
simulator in this repository. The tests in [`../tests/`](../tests/) load
these projects and check that the power flow solves and that each scenario
stays stable or not, as above.

The files come from the test cases used when the application was developed at
ELAB, EPFL. The 5-, 18- and 59-bus ones are unchanged except for the power
systems' names, line endings and trailing spaces, and the faults' resistance
and reactance: 1e-6 pu instead of zero. The simulator takes values below
1e-6 pu as 1e-6 pu (a solid fault), so the results are the same; the files
just say what is simulated.

The 9-bus power system was in the application's first XML format and was
converted with [`../../scripts/convert-v1-powersystem.py`](../../scripts/convert-v1-powersystem.py),
then made the standard case: the old file had shunts at four buses, a base
frequency of 50 Hz and constant-current loads, where the standard case has no
shunts, 60 Hz and constant-impedance loads. Its scenario is new.

The project files have no schematic or mapping, so the power system opens
without a drawing and is not mapped onto the emulator.
