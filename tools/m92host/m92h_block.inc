
/* ---- m92host (Gunforce2 32X MD+FX, tools/m92host): appended to FBNeo's d_m92.cpp by patch_m92.py - ours, not FBNeo's. */
static INT32 h_pend = -1, h_toggle = 0, h_dly = 0;
void (*m92h_cmd_cb)(INT32) = NULL;
void m92h_sndcmd(INT32 d)
{
	if (m92h_cmd_cb) m92h_cmd_cb(d);
	if (d == 0x20) { h_pend = h_toggle ? 0x13 : 0x00; h_toggle ^= 1; h_dly = 61; }   /* 0.5 ms: 61 slices of 1/2048 frame */
}
void m92h_slice()
{
	if (h_pend >= 0 && --h_dly <= 0) {
		VezOpen(0); sound_status[0] = (UINT8)h_pend; pic8259_set_irq_line(3, 1); VezClose();
		h_pend = -1;
	}
}
void m92h_drv_reset()
{
	DrvDoReset();
	h_pend = -1; h_toggle = 0;
	VezOpen(0); sound_status[0] = 0x00; pic8259_set_irq_line(3, 1); VezClose();   /* the sound board's 0x00 at its start */
}
void m92h_drv_inputs(UINT16 p1, UINT16 p2, UINT32 dip)
{
	for (INT32 i = 0; i < 8; i++) { DrvJoy1[i] = DrvJoy2[i] = DrvButton[i] = 0; }
	/* the window's bits (MiSTer's p1_input): 0 right, 1 left, 2 down, 3 up, 4 button 1, 5 button 2; 10 start, 11 coin */
	for (INT32 i = 0; i < 4; i++) { DrvJoy1[i] = (p1 >> i) & 1; DrvJoy2[i] = (p2 >> i) & 1; }
	DrvJoy1[7] = (p1 >> 4) & 1; DrvJoy1[6] = (p1 >> 5) & 1;
	DrvJoy2[7] = (p2 >> 4) & 1; DrvJoy2[6] = (p2 >> 5) & 1;
	DrvButton[0] = (p1 >> 10) & 1; DrvButton[1] = (p2 >> 10) & 1;
	DrvButton[2] = (p1 >> 11) & 1; DrvButton[3] = (p2 >> 11) & 1;
	/* MiSTer's m92.sv: port 4 = ~dip_sw[7:0], port 5 = ~dip_sw[15:8], port 3 = ~dip_sw[23:16] */
	DrvInput[5] = (UINT8)~dip; DrvInput[6] = (UINT8)~(dip >> 8); DrvInput[7] = (UINT8)~(dip >> 16);
}
UINT8 *m92h_drv_ram() { return DrvV33RAM; }
UINT8 m92h_drv_video_reg() { return (UINT8)m92_video_reg; }
