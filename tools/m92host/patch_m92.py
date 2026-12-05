#!/usr/bin/env python3
"""patch_m92.py <FBNeo's d_m92.cpp> <out .cpp> - FBNeo's Irem M92 driver as the cart's core has it, for m92host (ares).
The cart has no sound board (fpga/rtl/m92_sound_cart.sv): the music is MD+'s and the effects the 32X's. So here:
  - the main CPU's command to the sound board (port 0x00) goes to m92h_sndcmd() - the sound CPU is never run;
  - the sound board's answers are m92_sound_cart.sv's: 0x00 at the start; to each command 0x20, 0x00 and 0x13 in turn,
    0.5 ms after it (m92h_slice(), called where the driver ran the sound CPU's slice);
  - m92host.cpp's entry points, which reach the driver's own statics, are appended (the block at the end).
FBNeo's code keeps its licence (FBNeo's src/license.txt); this patch and the block are ours (Gunforce2 32X MD+FX)."""
import sys
s = open(sys.argv[1]).read()
def rep(a, b):
    global s
    assert s.count(a) == 1, 'patch_m92.py: FBNeo changed: ' + a[:60]
    s = s.replace(a, b)
rep("""			sound_latch[0] = data;
			VezClose();
			VezOpen(1);
			VezSetIRQLineAndVector(NEC_INPUT_LINE_INTP1, 0xff/*default*/, CPU_IRQSTATUS_ACK);
			VezRun(10);
			VezSetIRQLineAndVector(NEC_INPUT_LINE_INTP1, 0xff/*default*/, CPU_IRQSTATUS_NONE);
			VezRun(10);
			VezClose();
			VezOpen(0);
			return;""", """			sound_latch[0] = data;
			{ extern void m92h_sndcmd(INT32); m92h_sndcmd(data); }   /* (m92host) */
			return;""")
rep("""		VezOpen(1);
		CPU_RUN_TIMER(1);
		VezClose();
	}""", """		{ extern void m92h_slice(); m92h_slice(); }   /* (m92host: no sound CPU) */
	}""")
s += open(sys.argv[3] if len(sys.argv) > 3 else __file__.replace('patch_m92.py', 'm92h_block.inc')).read()
open(sys.argv[2], 'w').write(s)
