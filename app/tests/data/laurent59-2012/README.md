# laurent59 (2012)

A 59-bus case simulated by the application's software simulator on
11 May 2012, at ELAB, EPFL, and the files to simulate it again today. The
`simulatorSwMatches2012` test in [`../../tst_core.cpp`](../../tst_core.cpp)
compares the two.

| File | What it is |
| --- | --- |
| `simu57.res` | The 2012 results, as exported by the application then: the angle of each of the 11 generators, every 10 ms for 5 s. Kept byte for byte (see `.gitattributes`). |
| `laurent59.xml` | The power system of the 2012 test cases (`laurent59_slack_0.0gens_iloads.xml`), in the application's first XML format, converted with [`scripts/convert-v1-powersystem.py`](../../../../scripts/convert-v1-powersystem.py) `--name "laurent59 (2012)"`. |
| `laurent59_scenarios.xml` | The scenario: a three-phase fault in the middle of branch 6 at 0 s, cleared at 0.2 s, simulated for 5 s. |

The scenario file of 2012 is not in the archive: the project file there names
`laurent59_scs_abb.xml`, which is missing, and `laurent59_scs_abb2.xml`
clears the fault at 0.6 s. The scenario here is rebuilt from the results:
`simu57.res` has the samples at 0 s and 0.2 s twice, where the events were,
and its title names scenario "sce 0". Its fault impedance is 1e-6 pu, which
the simulator uses for any smaller value, as in the examples.

This power system is not the `59-bus` example in [`../../../examples/`](../../../examples/):
that one comes from a later version of the test cases and ends up further
from these results.

## How close today's results are

| Until | Largest angle difference from 2012 | The test allows |
| --- | --- | --- |
| 0 s | 6e-10 rad | 1e-8 rad |
| 0.3 s | 0.0087 rad | 0.01 rad |
| 1 s | 0.10 rad | 0.12 rad |
| 5 s | 0.29 rad | 0.35 rad |

The initial angles, from the power flow, agree to the precision of the file.
During the fault, generators 11, 12 and 36 accelerate 12 to 40% differently
from 2012, and the difference carries on afterwards. The cause is not known.
Making the loads constant impedance or constant power does not remove it,
and neither does dropping the 0.7 pu voltage below which loads become
constant impedance. The code from before this revival (2015) shows the same
gap.

Because these bounds are loose, the test also compares today's angles at 1 s
and 5 s with values recorded from today's simulator, to 1e-6 rad. A change to
the simulator that moves the results fails there. If such a change is
intended, update those values in the test and the table above.
