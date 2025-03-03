#pragma once


// typical waveforms generated during astable operation. 
// The output high-level duration tH and low-level duration tL can be calculated as follows
//-- tH = 0.693 ( R A + R B )C
//-- tL = 0.693 ( RB )C
// Other useful relationships are shown below
//-- period:                     tH + tL = 0.693 ( Ra + 2Rb ) C
//-- frequency:                  1.44 / (0.693 * (Ra + 2Rb) * C)
//-- Output driver duty cycle:   tL / (tH + tL Ra + 2Rb) == Ra / (Ra + 2Rb)
//-- Output waveform duty cycle: tH / (tH + tL) == 1 - (Rb / (Ra + 2Rb))
//-- Low-to-high ratio:          tL / tH == Rb / (Ra + Rb)

