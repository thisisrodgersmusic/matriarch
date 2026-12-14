# Research for 0.2.0

The [analog engine study](Research/Analog.md) covers the models, comparisons and performance tests. The [hardware inventory](Research/Hardware.md) links to the sources and distinguishes software conventions from hardware measurements still needed. The [sound design research](Research/Sources/BANKS.md) identifies the references for both banks.

## Design notes before prototype 0.1

Sections 4–17 of the supplied specification were the only initial source for claims about the hardware. Requests for the January 2023 manual and TL074 data sheet returned HTTP 403. Research/Sources/links.txt lists sources to check. The investigation did not include circuit boards, service schematics or physical signal captures. Parts identified by third parties are classified as REPORTED. Historical references inform the following hypotheses.

|Block|Circuit hypothesis and proposed simplification|Test still needed|
|---|---|---|
|VCO|CV summing (U5/U13), exponential converter, current charging a capacitor to threshold, reset switch, comparator and PWM clamp. Integrate normalized charge and correct discontinuities with PolyBLEP.|Measure slope, reset time and pulse width against CV and record the test temperature.|
|Mixer|Resistive sum of four oscillators and noise into a biased bipolar stage. Approximate the differential pair with a shifted tanh and remove DC through RC coupling.|Sweep the level and measure even and odd harmonic distortion with one and two inputs.|
|VCF|Four transconductance cells with capacitors and global negative feedback. Use one trapezoidal integrator per pole, solve the feedback implicitly with an input nonlinearity and derive the high-pass output from a binomial sum of states.|Measure complex response in each mode, bass loss and oscillation threshold.|
|EG and VCA|Charge toward a voltage above the attack threshold, then discharge through an RC network toward sustain or zero. Use exponential gain control for a 2164-type cell. Its exact assignment is unknown.|Measure time constants and dB/V.|
|BBD|Equivalent chain of 4096 transfers at twice the clock rate. Hold each sample's charge until readout, then apply cumulative loss. Scale input and reconstruction filters with the clock.|Count chips and measure noise, clock bleed and response at different delay times.|
|Output|U40 and U39, linear mix and an output RC pole. The positions of the reported capacitors in the signal path remain unclear.|Measure impedance, gain and cutoff under load.|
|CV|Ideal sources and virtual voltages. Patching an input breaks its normal connection. Each cable adds one sample of delay.|Confirm the inventory, levels, summing behavior and loads of all 90 points.|

## Controls in the front-panel photograph

The panel identifies destinations. Voltage laws and firmware behavior need separate verification. Revision 0.1.2 proposed phase resets when the master wraps, normalized linear FM, exponential clock modulation and ideal multiples with one sample per route. A 5 ms pulse marks the end of envelope discharge. Sample and hold captures noise at the start of each cycle. Sequence controls operate on four eight-step patterns. These choices need comparison with CV sweeps, resets and gate captures from a physical unit.

## Preset references

The [Classics notes](Research/Sources/CLASSICS.md) distinguish the historical information consulted from the project's own synthesis settings.
