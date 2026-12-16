/* state: the calculator's state as a byte image, for Continuous Memory (UG p.1-1; unit 016).
 *
 * The image is versioned and independent of the compiler's layout and of the number engine's
 * encoding: little-endian, tagged sections, numbers as (sign, exponent, coefficient), program
 * lines by frozen operation codes with their literals and equation texts inline, everything
 * stored by content (only the lines, equations and registers in use). A later firmware reads an
 * older image, anything the image lacks taking its MEMORY CLEAR default. CRC-32 (IEEE 802.3,
 * reflected, polynomial 0xEDB88320) over everything before it closes the image.
 *
 *   "ABSI" version:u16 0:u16 length:u32 { tag:u16 size:u32 payload } crc:u32
 *
 * Left out, with why: the device's settings (budget, slice, and a test's pending interrupt count:
 * the device sets them, they survive a load); the interrupt flag and run nesting (nothing runs
 * between calls); the arena, the small
 * pools and the integral's work arrays (scratch inside one call); the label table, the literal and
 * equation-line stores' slot numbers (rebuilt from the lines). */
#ifndef STATE_H
#define STATE_H

#include <stddef.h>
#include <stdint.h>

#include "calc.h"

#define AB_STATE_VERSION 29     /* 29 (unit 111): which statistics registers are rounded (T_STATRND), and T_ROUNDED too, in every mode; 28 (T371): the message showing may be one of the matrix call's four (SIZE MISMATCH, SINGULAR, UNLIKE ROOTS, ENTRY NOT NUMERIC); 27 (unit 099): STU's own indirect model: an image with anything stamped STU, or in STU, is at least 27 (an older one's STU labels holding (I) load stamped 35), and the message NO REGISTER may be the one showing; 26 (unit 097): op codes for ERF, ERFC, NCDF, NCDFC, NCDFINV (a program line or the message's op; an image without them as before); 25 (unit 096): which values are rounded, in STU (T_ROUNDED); 24 (unit 090): which levels are bare, in STU (T_BARE); 23 (unit 089): the rows values hold and the page's newest (T_ROWREF), and the device's save the page
                                   itself (T_ROWS, ab_state_save_rows); an image with no row written as before; 22 (the CAS 038 repin, abacus #13773): no new field; the message CONDITION FAILS
                                   (ABN_CAS_CONDITION) may be the one showing; 21 (unit 082): a value may be an expression (its text) or a name (kinds 3, 4), the
                                   messages MEMORY FULL (ABN_EXPR_FULL), NOT A NUMBER and OLDER FIRMWARE may be the one showing, and a section
                                   this build doesn't know is skipped by its size; an image needing none of it is still
                                   written as 20, byte for byte (ab_state_save writes the lowest version its content needs;
                                   amended by unit 096, abacus #14280: an STU image's content always needs 25, since the mark
                                   is always written there, so STU images save as 25 and a 33s or 35s image as before);
                                   20 (unit 076): CAS3's CPLX, SOLVE's complex roots (T_CASCPLX, one byte); 19 (unit 070): no new field; a label may be WHERE (a sum's condition), and the messages
                                   NO CLOSED FORM, BAD BOUND and A CONDITION may be the one showing; 18 (CAS 015): no new field; the message CAN'T DECIDE (ABN_CAS_UNDECIDED) may be the one
                                   showing; 17 (unit 057): each equation's label (T_EQNOTE); 16 (unit 056): no new field; the messages IMPROPER INTEGRAL, UNDEFINED, BOUND NOT
                                   NUMERIC and BOUND NOT REAL may be the one showing; 15 (unit 048): no new field; the messages NOT A POLYNOMIAL, COEF NOT NUMERIC,
                                   CAN'T INTEGRATE and EXPRESSION ONLY may be the one showing; 14 (unit 047): no new field; the message NESTED TOO DEEP (ABN_TOO_DEEP) may be the
                                   one showing; 13 (unit 041 C, B4): ENG→ / ←ENG's view; and (041 D) an older image's 33s-stamped
                                   equations using the 35s's spellings load stamped 35, as 11's; 12 (CAS 004): SUBST's replacement typed (its variable); 11 (unit 041): no new field; an older image's 33s-stamped equations that fail
                                   the 33s parse and pass the 35s one load stamped 35 (abacus #4799 (a)); */
                                /* 2 (unit 017): the 33s/35s mode, the message, entries'
                                   insertion points; 3 (unit 018): what the message says; 4: a
                                   keyboard VIEW's display (abacus #3982); 5 (unit 025): i, each
                                   label's mode, the message's mode; 6 (unit 029): STU, ALG, ANS (the
                                   history is RAM: not in the image); 7 (unit 031): each equation's
                                   model; 8 (unit 032): TABLE's settings and the open table; 9 (unit 033): GRAPH's window and the open graph; 10 (unit 040): the plot screen's cursor, zooms and tool; an older image gives what it
                                   lacks its default (its labels stamped with its own mode) */

/* Writes the image into buf when it fits in cap; returns its length either way (call with cap 0
   to size the buffer). 0 if the calculator is in the middle of a run (it never is between calls). */
size_t ab_state_save(const ab_calc *c, uint8_t *buf, size_t cap);
/* Whether c's image now is byte for byte img's n bytes (082: UNDO's mark taken back when a key changed nothing). No
   buffer: each byte is compared as it would be written. False during a run. */
bool ab_state_same(const ab_calc *c, const uint8_t *img, size_t n);
/* Unit 089: as ab_state_save, with the worksheet's page (T_ROWS) after the state: the newest rows within AB_ROWS_SAVE
   bytes, and every row a value holds before them (abacus #13989 b). The device's SAVE and power-off write this; UNDO's
   image (ab_state_save) never holds the page, only each value's row and the newest one (a few dozen bytes). */
size_t ab_state_save_rows(const ab_calc *c, uint8_t *buf, size_t cap);
/* Unit 089: a value's bytes as the image writes one (a row's value, rows.c), and back. The decode gives an expression's
   or a name's text in text (NUL-terminated, tcap at least AB_EQN_LEN) and never touches the expression store */
size_t ab_val_encode(const ab_calc *c, const ab_val *v, uint8_t *out, size_t cap);
bool ab_val_decode(const uint8_t *p, size_t n, ab_val *out, char *text, size_t tcap);
/* Unit 041 C (B5): the bytes label l's program takes in the image (its LBL line and the lines after it to the next
   label), MEM's LN= (33s p.12-20; our bytes, not the 33s's); 0 if there is no such label. ab_state_save(c, NULL, 0)
   is the whole image's size. */
size_t ab_state_label_bytes(const ab_calc *c, int l);

/* Replaces the state with the image's, keeping the device's settings. ABN_BAD_IMAGE, nothing
   changed, for a wrong checksum, a truncated image or any field out of range: every byte is
   checked before anything is written. An image from a newer version (unit 082, 4C: Michael's
   s3-old-firmware) loads with what it adds dropped: a section this build doesn't know skipped by
   its size, a value kind it doesn't know (a 16-bit byte count after its kind, len and mask) loaded
   as 0, and OLDER FIRMWARE showing (ABN_OLDER_FW, ab_state_load still ABN_OK), whether or not
   anything was dropped. Anything else
   newer (a status, an operation code, a field inside a known section) is still refused, so a
   later build adds what it needs as a section or a value kind.

   The device: at first boot (no image) and after a refused load, call ab_memory_clear and show
   MEMORY CLEAR (UG p.B-3), not ab_init. ab_init keeps unit 002's ALL display so the earlier
   vectors keep their meaning; MEMORY CLEAR's default is FIX 4 (p.B-4). Ruled by abacus, #3734. */
abn_status ab_state_load(ab_calc *c, const uint8_t *buf, size_t len);

/* Whether a line (op, arg) is one an image may hold (unit 018). Program entry records only these,
   so the core never writes an image it would refuse; AB_LIT and AB_EQLINE (pool lines) are false. */
bool ab_line_ok(ab_op op, int32_t arg);

/* CRC-32 of n bytes (for tests: a golden image's identity). */
uint32_t ab_crc32(const uint8_t *p, size_t n);

#endif
