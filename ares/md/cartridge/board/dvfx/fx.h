/* port/fx.h - FX-2 (FX_02.md): the drawing as a command stream for the EverDrive PRO's FPGA.
 *
 * Every pixel of the 32X picture is drawn by one of these commands. The SH2 sends them (16-bit words); the FPGA
 * draws them into its two picture banks and keeps nothing else between commands than:
 *   the two banks (320 x 224, 8-bit), the current bank, the clip registers (SETCLIP), the table slots (TABLE),
 *   the cursor-background buffers (SAVE / RESTORE, one per bank), and the font (68 glyphs, port/font5.h).
 * Graphics are read from the PSRAM by address; nothing else of the SH2's memory is visible to the FPGA.
 *
 * Word layout: word 0 = (op << 8) | flags; then the op's fields, each one word (signed where it can be
 * negative); an address is two words, high then low. Table slot 0xFF = no table.
 *
 *   FRAME                                   the current bank is finished: show it, draw into the other
 *   CLEARALL                                both banks 0
 *   SETCLIP   ui_y0 ui_y1 world_h           rows put() may write (ui), rows the world drawing may write
 *   FILL      x0 y0 x1 y1 col               flags 1: no clip (the world's clear), else the ui clip
 *   DARKEN    x0 y0 x1 y1                   0 where x = x0 + (y & 1) + 2k (ui clip)
 *   PIXEL     x y col                       (ui clip)
 *   COPY      sx sy dx dy w h               picture to picture, row by row (source inside the picture only)
 *   REMAP     x0 y0 x1 y1 slot min          pixel >= min -> table[pixel] (screen bounds only)
 *   MICRO     cel hxy                       16x16 piece (FX-2b: 3 words); flags: 0-1 mode (solid, wall, left,
 *                                           right), 2 black, 3-6 light table li (slot li; 0 = none);
 *                                           cel: bits 0-11 the piece's number in the level's cel file (SETCEL),
 *                                           bit 12 = bit 8 of hx+16; hxy: (hx+16) & 0xFF << 8 | hy (0-174)
 *   TILE      hx hy mask pieces...          a tile's pieces (FX-2b): flags 2 black, 3-6 light li; piece i (bit i of
 *                                           mask, ascending) at hx + (i & 1) * 16, hy - (i >> 1) * 16; one word a
 *                                           piece: bits 0-11 its cel number, 12-13 its mode
 *   CELL      xy n bytes...                 n tiles read from the level's own tables (FX-2c), the cells xy,
 *                                           (x+1, y-1), ... (xy = x * 112 + y), as render32x.cpp
 *                                           draw_tile_micros; flags 0-1 the pieces drawn (10, 12, 16); a byte a
 *                                           cell, two to a word (low byte first): 0-3 light li, 4 black, 5 see-
 *                                           through (pieces 2-15 as walls), 6 / 7 piece 0 / 1 see-through (left /
 *                                           right); positions from VIEW; the pieces from dPiece and the piece
 *                                           list (SETMAP)
 *   VIEW      x y hx hy                     the cell (x, y) is at (hx, hy): any cell at hx + 16 (dx - dy),
 *                                           hy + 8 (dx + dy); flags 1: 16 pieces a tile in the list (town, hell)
 *   SETMAP    pieces(2) map(2)              the level's piece list (pLevelPieces); map: unused since FX-5 (MAPW)
 *   MAPW      i n words...                  (FX-5) n words of dPiece into the FPGA's own copy of it, from index
 *                                           i (x * 112 + y): the SH2 cannot write the PSRAM, so the map CELL
 *                                           reads lives in the FPGA's SRAM (byte 0x30000 + 2i, high byte first)
 *   SETCEL    addr(2)                       the level's piece file (its frame table first: FILE_DW(cel, n))
 *   CYCLE                                   hell's colour cycling: slots 0..n-1 (flags n: 4 or 16), entries
 *                                           1-31 rotated one place down (lighting.cpp lighting_color_cycling)
 *   SPRITE    hx hy addr(2) slots           run-length frame [w][h]...; flags 1: checker; slots: the colour
 *                                           translation (high byte), then the light table (low byte)
 *   OUTLINE   hx hy addr(2) col             the colour around a frame's pixels
 *   BLACK     hx hy                         the black diamond
 *   UIBLIT    x0 by addr(2) len(2) slot col rowlo rowhi collo colhi
 *                                           a 640-coordinate frame, halved; flags 0-1 mode (plain, table,
 *                                           trans, outline), 2 zero transparent, 3 ui32x_full (row mapping)
 *   CHAR      x y glyph ink                 a font5 glyph (ui clip)
 *   SAVE      x y w h                       the cursor's background into the current bank's buffer
 *   RESTORE                                 that buffer back (ui clip), then empty
 *   FORGET                                  both buffers empty
 *   TABLE     slot, 128 words               a 256-byte colour table into a slot (low byte first)
 * Slots 0-15 hold the light tables 0-15 (pLightTbl rows); 16-63 the other tables, least recently used out.
 * A command naming a table names its slot: a light row is always its own slot, so CYCLE keeps every user right.
 */
#ifndef PORT_FX_H
#define PORT_FX_H
enum {
	FXO_FRAME = 1, FXO_CLEARALL, FXO_SETCLIP, FXO_FILL, FXO_DARKEN, FXO_PIXEL, FXO_COPY, FXO_REMAP,
	FXO_MICRO, FXO_SPRITE, FXO_OUTLINE, FXO_BLACK, FXO_UIBLIT, FXO_CHAR, FXO_SAVE, FXO_RESTORE,
	FXO_FORGET, FXO_TABLE, FXO_SETCEL, FXO_CYCLE, FXO_TILE, FXO_CELL, FXO_VIEW, FXO_SETMAP, FXO_MAPW, FXO_N
};
#define FX_SLOTS 64      /* table slots in the FPGA (64 x 256 bytes: 16 M9K) */
#define FX_NOSLOT 0xFF
/* CD32X_FX (FX-5): the FX build - the SH2 only makes the commands; its own drawing is left out (FX_ONLY returns after
 * the command, FX_SKIP skips the statement after it). The host's dvhost32fx is the same, with the model's picture as
 * the one shown. Without it the host draws both and compares them (dvhost32); the DV-10 SH2 build makes no commands. */
#if defined(DVL_HOST) || defined(CD32X_FX)
#include <stdint.h>
typedef unsigned char BYTE_;
/* the emitter (port/fx_emit.cpp): called by render32x.cpp / ui32x.cpp beside their own drawing */
void fx_frame();
void fx_clearall();
void fx_setclip(int ui_y0, int ui_y1, int world_h);
void fx_uiclip(int y0, int y1);  /* ui32x_clip_rows */
void fx_worldclip(int h);        /* render32x sgClipH */
void fx_uiclip_get(int *y0, int *y1);
void fx_noshift(bool on);      /* DVFX 11: the player's own sprite: not moved in an in-between picture */
void fx_rec_clobber();          /* (path_nodes, which holds the frame's words, was written) */
bool fx_replay(int dx, int dy); /* the last frame again with the world moved (FRAME left open) */
void fx_replay_frame();         /* its FRAME */
void fx_replay_close(bool wait); /* the platform: (wait for the copy,) show the tick's picture, FRAME, copy */
bool fx_replay_ready();          /* the platform: the slave has finished the tick's picture (FRAME may go) */
void fx_replay_flush();         /* an open in-between picture closed now */
bool fx_replay_open();
bool fx_panel_same();  /* DVFX 10: the frame just closed left the panel rows as two frames before */
void fx_panel_dirty(); /* (something wrote the picture behind the emitter's back) */
void fx_report();
void fx_map_dirty();          /* dPiece was written (cartmem.cpp): MAPW sends what changed */
void fx_tables_changed();       /* the colour tables were rewritten: every slot must be sent again */
void fx_table_changed(const void *t);
void fx_light_cycled(int n);
void fx_tile(int hx, int hy, const BYTE_ *cel, int li, int black, int mask, const uint16_t *pieces);
bool fx_cell_try(int x, int y, int lv, int hx, int hy, int count, int li, int black, int trans, int m0, int m1);
bool fx_cell_more(int x, int y, int count, int b, int li);
void fx_chars(const unsigned short *xg, int n, int y, int ink);
/* DVFX 14: the run of CELL bytes being made and the light slots sent, open to render32x.cpp's draw_row - a clean cell's
 * byte is appended there without a call (fx_cell_more's test, in place) */
struct FxRun {
	int x, y, code, n;
	unsigned char b[256];
};
extern FxRun gFxRun;
extern bool gFxLightValid[16];
extern signed char fx_cell_code[17];
bool fx_light_same(int li); /* host: the slot still holds the light table's row */
void fx_cell_counted();     /* host: the statistics */
void fx_cell_fallback();
void fx_cell(int x, int y, int hx, int hy, int count, int li, int black, int trans, int m0, int m1,
    int mask, const uint16_t *pieces); /* falls back to TILE where the tables do not give the pieces */   /* lighting_color_cycling: rows 0..n-1 rotated */ /* one table rewritten in place (control.cpp SetSpellTrans) */
void fx_fill(int x0, int y0, int x1, int y1, int col, int noclip);
void fx_darken(int x0, int y0, int x1, int y1);
void fx_pixel(int x, int y, int col);
void fx_copy(int sx, int sy, int dx, int dy, int w, int h);
void fx_remap(int x0, int y0, int x1, int y1, const BYTE_ *tbl, int min);
void fx_micro(int hx, int hy, const BYTE_ *cel, int n, int li, int black, int mode);
void fx_sprite(int hx, int hy, const BYTE_ *fr, const BYTE_ *tbl, const BYTE_ *trn, int checker);
void fx_outline(int hx, int hy, const BYTE_ *fr, int col);
void fx_black(int hx, int hy);
void fx_uiblit(int x0, int by, int full, const BYTE_ *frame, int len, int mode, const BYTE_ *tbl, int col,
    int rowLo, int rowHi, int colLo, int colHi, int zeroTransparent);
void fx_char(int x, int y, int glyph, int ink);
void fx_save(int x, int y, int w, int h);
void fx_restore();
void fx_forget();
long port_pack_addr(const void *p); /* where a pointer lies in the PSRAM image: -1 if it is not in a pack */
#define FX(call) call
#ifdef CD32X_FX
#define FX_ONLY(call) do { call; return; } while (0)
#define FX_SKIP if (0)
#else
#define FX_ONLY(call) call
#define FX_SKIP
#endif
#else
#define FX(call)
#define FX_ONLY(call)
#define FX_SKIP
#endif
#ifdef DVL_HOST
/* the check (port/fxmodel.cpp): the model draws the frame's commands; its bank must equal the reference's */
void fx_model_run(const uint16_t *w, int n);
const BYTE_ *fx_model_bank();
const BYTE_ *port_pack_ptr(long addr); /* (port/storm_host.cpp) */
#endif
#endif
