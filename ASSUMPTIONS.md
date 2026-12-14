# Model limitations

Supply rails, impedance, bias, absolute gain, tolerances, drift, component packages and board revisions remain unknown unless documented otherwise. Prototype values are working assumptions in SI units. Internal voltages use a virtual ground reference. There are no measurements of error relative to the physical instrument. These hypotheses are unsuitable for hardware repairs.

The [analog model](Research/Analog.md) uses fixed circuit constants, 49 manufacturing deviations, filtered drift and variation per note assignment. It excludes environmental effects. Virtual calibration corrects part of the tuning error. Noise levels, gain, distortion and channel variation need independent measurements across multiple units. The RC and diode SPICE test is separate from the instrument.

- VCOs run freely and can sync to the master. Discontinuity correction, mixer saturation and the four stages of each ladder use discrete-time approximations. Selective oversampling and averaging provide limited alias rejection.
- The one, two or four paraphonic groups share two envelopes. The VCAs and both lines of 4096 equivalent stages use reduced models. Physical chip identity, companding and circuit loading remain open questions.
- The [routing graph](Research/Hardware.md) exposes 74 front and 16 rear sockets. Each connection adds one sample. Each multiple has one fixed input and three ideal outputs. Impedance is omitted. The auxiliary TRI OUT retains the sine wave of previous versions. The instrument receives MIDI and outputs stereo audio. Euro signals are internal. External audio input and physical CV or MIDI transmission are unavailable.
- Patterns have eight steps and can be recorded on screen. Full hardware sequence memory, external MIDI sequence recording and DAW transport sync are unavailable. Sync/Tap sets delay time. MIDI events have sample accuracy. Host automation is read at the start of each block.
- Dynamic controls sit on a panel rasterized at 2× resolution. The wheels follow the supplied reference crop. Small scales reduce readability. Rear connections follow the available diagram. Physical dimensions remain unverified.
- Classics contains original interpretations. Differences from the reference recordings have yet to be measured.
