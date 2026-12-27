// script.c -- the script interpreter and its built-in instructions

#include "common.h"

/*
================
x_nop

Leaves the script track unchanged
================
*/
void x_nop(SCRIPT_TRACK *s)
{
    return;
}

/*
================
x_add

Replaces the top two values on the script stack with their sum
================
*/
void x_add(SCRIPT_TRACK *s)
{
    INT32 t;

    t = s->stack[s->sp--];
    s->stack[s->sp] += t;
}

/*
================
x_mul

Replaces the top two values on the script stack with their product
================
*/
void x_mul(SCRIPT_TRACK *s)
{
    INT32 t;

    t = s->stack[s->sp--];
    s->stack[s->sp] *= t;
}

/*
================
x_sub

Pops the top value off the script stack and subtracts it from the value below it
================
*/
void x_sub(SCRIPT_TRACK *s)
{
    INT32 t;

    t = s->stack[s->sp--];
    s->stack[s->sp] -= t;
}

/*
================
x_div

Pops the divisor and replaces the value below it with the integer quotient. A zero divisor gives 0x7FFFFFFF.
================
*/
void x_div(SCRIPT_TRACK *s)
{
    INT32 t;

    if ((t = s->stack[s->sp--]) != 0) {
        s->stack[s->sp] /= t;
    } else {
        s->stack[s->sp] = 0x7FFFFFFF;
    }
}

/*
================
x_mod

Pops the divisor and replaces the value below it with the remainder. A zero divisor gives 0x7FFFFFFF.
================
*/
void x_mod(SCRIPT_TRACK *s)
{
    INT32 t;

    if ((t = s->stack[s->sp--]) != 0) {
        s->stack[s->sp] %= t;
    } else {
        s->stack[s->sp] = 0x7FFFFFFF;
    }
}

/*
================
x_or

Replaces the top two values on the script stack with their bitwise OR
================
*/
void x_or(SCRIPT_TRACK *s)
{
    s->stack[s->sp - 1] |= s->stack[s->sp];
    s->sp--;
}

/*
================
x_and

Replaces the top two values on the script stack with their bitwise AND
================
*/
void x_and(SCRIPT_TRACK *s)
{
    s->stack[s->sp - 1] &= s->stack[s->sp];
    s->sp--;
}

/*
================
x_not

Replaces the top value on the script stack with 1 if it is zero, or 0 otherwise
================
*/
void x_not(SCRIPT_TRACK *s)
{
    s->stack[s->sp] = !s->stack[s->sp];
}

/*
================
x_neg

Sets the sign bit of the top value on the script stack and leaves the other bits unchanged
================
*/
void x_neg(SCRIPT_TRACK *s)
{
    s->stack[s->sp] |= 0x80000000;
}

/*
================
x_oror

Replaces the top two values on the script stack with 1 if at least one is nonzero, or 0 otherwise
================
*/
void x_oror(SCRIPT_TRACK *s)
{
    s->stack[s->sp - 1] = s->stack[s->sp - 1] || s->stack[s->sp];
    s->sp--;
}

/*
================
x_andand

Replaces the top two values on the script stack with 1 if both are nonzero, or 0 otherwise
================
*/
void x_andand(SCRIPT_TRACK *s)
{
    s->stack[s->sp - 1] = s->stack[s->sp - 1] && s->stack[s->sp];
    s->sp--;
}

/*
================
x_xor

Replaces the top two values on the script stack with their bitwise XOR
================
*/
void x_xor(SCRIPT_TRACK *s)
{
    s->stack[s->sp - 1] ^= s->stack[s->sp];
    s->sp--;
}

/*
================
x_gt

Pops the top value off the script stack and leaves 1 if the value below it was greater, or 0 otherwise
================
*/
void x_gt(SCRIPT_TRACK *s)
{
    s->stack[s->sp - 1] = s->stack[s->sp - 1] > s->stack[s->sp];
    s->sp--;
}

/*
================
x_ge

Pops the top value off the script stack and leaves 1 if the value below it was greater or equal, or 0 otherwise
================
*/
void x_ge(SCRIPT_TRACK *s)
{
    s->stack[s->sp - 1] = s->stack[s->sp - 1] >= s->stack[s->sp];
    s->sp--;
}

/*
================
x_lt

Pops the top value off the script stack and leaves 1 if the value below it was smaller, or 0 otherwise
================
*/
void x_lt(SCRIPT_TRACK *s)
{
    s->stack[s->sp - 1] = s->stack[s->sp - 1] < s->stack[s->sp];
    s->sp--;
}

/*
================
x_le

Pops the top value off the script stack and leaves 1 if the value below it was smaller or equal, or 0 otherwise
================
*/
void x_le(SCRIPT_TRACK *s)
{
    s->stack[s->sp - 1] = s->stack[s->sp - 1] <= s->stack[s->sp];
    s->sp--;
}

/*
================
x_eq

Replaces the top two values on the script stack with 1 if they are equal, or 0 otherwise
================
*/
void x_eq(SCRIPT_TRACK *s)
{
    s->stack[s->sp - 1] = s->stack[s->sp - 1] == s->stack[s->sp];
    s->sp--;
}

/*
================
x_ne

Replaces the top two values on the script stack with 1 if they differ, or 0 otherwise
================
*/
void x_ne(SCRIPT_TRACK *s)
{
    s->stack[s->sp - 1] = s->stack[s->sp - 1] != s->stack[s->sp];
    s->sp--;
}

/*
================
x_jmp

Jumps by a signed offset measured in words from the jump instruction
================
*/
void x_jmp(SCRIPT_TRACK *s)
{
    s->pc += s->code[s->pc + 1] - 1;
}

/*
================
x_beq

Pops the top value off the script stack and takes the relative branch if the value is zero
================
*/
void x_beq(SCRIPT_TRACK *s)
{
    if (s->stack[s->sp--] == 0) {
        s->pc += s->code[s->pc + 1];
    } else {
        s->pc++;
    }
}

/*
================
x_bne

Pops the top value off the script stack and takes the relative branch if the value is nonzero
================
*/
void x_bne(SCRIPT_TRACK *s)
{
    if (s->stack[s->sp--] != 0) {
        s->pc += s->code[s->pc + 1];
    } else {
        s->pc++;
    }
}

/*
================
x_bra

Branches unconditionally by a signed offset measured from the word that holds it
================
*/
void x_bra(SCRIPT_TRACK *s)
{
    s->pc += s->code[s->pc + 1];
}

/*
================
x_call

Calls the script routine whose address occupies the next two words. The return address on the stack points just past those words.
================
*/
void x_call(SCRIPT_TRACK *s)
{
    s->stack[++s->sp] = s->pc + 3;
    s->pc = ((UINT16) s->code[s->pc + 1] | (s->code[s->pc + 2] << 16)) - 1;
}

/*
================
x_ret

Returns to the calling routine, or marks the track for exit if the stack pointer is below 4
================
*/
void x_ret(SCRIPT_TRACK *s)
{
    if (s->sp >= 4) {
        s->pc = s->stack[s->sp--] - 1;
    } else {
        s->flag |= SCRF_EXIT;
    }
}

/*
================
x_pushi16

Pushes the next script word as a signed 16-bit integer
================
*/
void x_pushi16(SCRIPT_TRACK *s)
{
    s->stack[++s->sp] = s->code[s->pc + 1];
    s->pc++;
}

/*
================
x_pushi32

Pushes the 32-bit integer stored in the next two script words, low word first
================
*/
void x_pushi32(SCRIPT_TRACK *s)
{
    INT32 t;

    t = (UINT16) s->code[s->pc + 1] | (s->code[s->pc + 2] << 16);
    s->stack[++s->sp] = t;
    s->pc += 2;
}

/*
================
x_pushi_eff

Pushes a stack index given by the next word's signed offset from the base of the current frame
================
*/
void x_pushi_eff(SCRIPT_TRACK *s)
{
    s->stack[++s->sp] = s->code[s->pc + 1] + s->bp;
    s->pc++;
}

/*
================
x_pop

Discards the top value on the script stack
================
*/
void x_pop(SCRIPT_TRACK *s)
{
    s->sp--;
}

/*
================
x_popn

Discards as many values from the script stack as the next word specifies
================
*/
void x_popn(SCRIPT_TRACK *s)
{
    s->sp -= s->code[++s->pc];
}

/*
================
x_swap

Exchanges the top two values on the script stack
================
*/
void x_swap(SCRIPT_TRACK *s)
{
    INT32 t;

    t = s->stack[s->sp];
    s->stack[s->sp] = s->stack[s->sp - 1];
    s->stack[s->sp - 1] = t;
}

/*
================
x_enter

Saves the caller's frame base and starts a new stack frame. The next word gives the number of slots to reserve for local variables.
================
*/
void x_enter(SCRIPT_TRACK *s)
{
    s->stack[++s->sp] = s->bp;
    s->bp = s->sp;
    s->sp += s->code[++s->pc];
}

/*
================
x_leave

Discards the current frame's local variables and restores the caller's frame base
================
*/
void x_leave(SCRIPT_TRACK *s)
{
    s->sp = s->bp;
    s->bp = s->stack[s->sp--];
}

/*
================
x_swapsto

Stores the value just below the top of the script stack at the address on top, then pops both
================
*/
void x_swapsto(SCRIPT_TRACK *s)
{
    INT32 t;

    if ((t = s->stack[s->sp]) < 0x1000) {
        s->stack[t] = s->stack[s->sp - 1];
    } else {
        s->pGlobals[t - 0x1000] = s->stack[s->sp - 1];
    }
    s->sp -= 2;
}

/*
================
x_fetch

Replaces the address on top of the script stack with the value stored there. Addresses below 0x1000 select stack slots.
Global variables start at 0x1000.
================
*/
void x_fetch(SCRIPT_TRACK *s)
{
    INT32 t;

    if ((t = s->stack[s->sp]) >= 0x1000) {
        t = s->pGlobals[t - 0x1000];
    } else {
        t = s->stack[t];
    }
    s->stack[s->sp] = t;
}

/*
================
x_sto

Stores the top value on the script stack at the address below it, then pops both
================
*/
void x_sto(SCRIPT_TRACK *s)
{
    INT32 t;

    if ((t = s->stack[s->sp - 1]) < 0x1000) {
        s->stack[t] = s->stack[s->sp];
    } else {
        s->pGlobals[t - 0x1000] = s->stack[s->sp];
    }
    s->sp -= 2;
}

/*
================
x_addsto

Adds the top value on the script stack to the variable whose address is below it, then pops both operands
================
*/
void x_addsto(SCRIPT_TRACK *s)
{
    INT32 t;

    if ((t = s->stack[s->sp - 1]) < 0x1000) {
        s->stack[t] += s->stack[s->sp];
    } else {
        s->pGlobals[t - 0x1000] += s->stack[s->sp];
    }
    s->sp -= 2;
}

/*
================
x_substo

Subtracts the top value on the script stack from the variable whose address is below it, then pops both operands
================
*/
void x_substo(SCRIPT_TRACK *s)
{
    INT32 t;

    if ((t = s->stack[s->sp - 1]) < 0x1000) {
        s->stack[t] -= s->stack[s->sp];
    } else {
        s->pGlobals[t - 0x1000] -= s->stack[s->sp];
    }
    s->sp -= 2;
}

/*
================
x_andsto

Keeps only the bits selected by the mask on top of the script stack. Pops the mask and the variable's address below it.
================
*/
void x_andsto(SCRIPT_TRACK *s)
{
    INT32 t;

    if ((t = s->stack[s->sp - 1]) < 0x1000) {
        s->stack[t] &= s->stack[s->sp];
    } else {
        s->pGlobals[t - 0x1000] &= s->stack[s->sp];
    }
    s->sp -= 2;
}

/*
================
x_orsto

Sets the bits selected by the mask on top of the script stack. Pops the mask and the variable's address below it.
================
*/
void x_orsto(SCRIPT_TRACK *s)
{
    INT32 t;

    if ((t = s->stack[s->sp - 1]) < 0x1000) {
        s->stack[t] |= s->stack[s->sp];
    } else {
        s->pGlobals[t - 0x1000] |= s->stack[s->sp];
    }
    s->sp -= 2;
}

/*
================
x_xorsto

Toggles the bits selected by the mask on top of the script stack. Pops the mask and the variable's address below it.
================
*/
void x_xorsto(SCRIPT_TRACK *s)
{
    INT32 t;

    if ((t = s->stack[s->sp - 1]) < 0x1000) {
        s->stack[t] ^= s->stack[s->sp];
    } else {
        s->pGlobals[t - 0x1000] ^= s->stack[s->sp];
    }
    s->sp -= 2;
}

/*
================
x_offset

Pops an offset from the script stack and adds it to the value below it
================
*/
void x_offset(SCRIPT_TRACK *s)
{
    s->stack[s->sp - 1] += s->stack[s->sp];
    s->sp--;
}

/*
================
x_save_reg

Copies the top value into the track's register without popping it
================
*/
void x_save_reg(SCRIPT_TRACK *s)
{
    s->reg = s->stack[s->sp];
}

/*
================
x_push_reg

Pushes the value of the track's register onto the script stack
================
*/
void x_push_reg(SCRIPT_TRACK *s)
{
    s->stack[++s->sp] = s->reg;
}

/*
================
x_strcmp

Replaces the top two string indices on the script stack with 1 if the strings are equal, or 0 otherwise
================
*/
void x_strcmp(SCRIPT_TRACK *s)
{
    CHAR *str2;
    CHAR *str1;    // our name
    int result;    // our name

    str2 = SCR_get_string(s->pContainer, s->stack[s->sp]);
    str1 = SCR_get_string(s->pContainer, s->stack[s->sp - 1]);
    result = strcmp((const char *) str1, (const char *) str2);

    s->sp--;
    if (result == 0) {
        s->stack[s->sp] = 1;
    } else {
        s->stack[s->sp] = 0;
    }
}

/*
================
x_exit

Marks the current script track for exit
================
*/
void x_exit(SCRIPT_TRACK *s)
{
    s->flag |= SCRF_EXIT;
}

/*
================
x_say

Shows a line of dialogue and waits for a button press. Pops the string index even if the window fails to open.
================
*/
void x_say(SCRIPT_TRACK *s)
{
    WINDOW *w;
    SCRIPT *sp = s->pContainer;

    if ((w = SCR_open_window(sp, 0))) {
        char *text = SCR_get_string(sp, s->stack[s->sp]);    // our name

        s->flag |= SCRF_WINDOW;
        s->state |= SCRS_EVENT | SCRS_WINDOW;
        WND_printf(w, text, NULL);
        FNT_keywait(s->wp->font, &w->fontdef, 1);
    }
    s->sp--;
}

/*
================
x_pushi_fun

Pushes the function address stored in the next two script words, low word first
================
*/
void x_pushi_fun(SCRIPT_TRACK *s)
{
    INT32 t;

    t = (UINT16) s->code[s->pc + 1] | (s->code[s->pc + 2] << 16);
    s->stack[++s->sp] = t;
    s->pc += 2;
}

/*
================
x_pushi_fetchm

Pushes the value of the global variable whose address is in the next script word
================
*/
void x_pushi_fetchm(SCRIPT_TRACK *s)
{
    s->stack[++s->sp] = s->pGlobals[s->code[s->pc + 1] - 0x1000];
    s->pc++;
}

/*
================
x_pushi_eff_fetchm

Pushes the value at the next word's signed offset from the base of the current stack frame
================
*/
void x_pushi_eff_fetchm(SCRIPT_TRACK *s)
{
    s->stack[++s->sp] = s->stack[s->code[s->pc + 1] + s->bp];
    s->pc++;
}

/*
================
x_pushi_eff_fetchm_fetchm

The next word gives the offset from the frame base to a slot that holds an address. Pushes the value at that stack or global address.
================
*/
void x_pushi_eff_fetchm_fetchm(SCRIPT_TRACK *s)
{
    INT32 t;

    if ((t = s->stack[s->code[s->pc + 1] + s->bp]) >= 0x1000) {
        t = s->pGlobals[t - 0x1000];
    } else {
        t = s->stack[t];
    }
    s->stack[++s->sp] = t;

    s->pc++;
}

/*
================
x_bitnot

Flips every bit of the top value on the script stack
================
*/
void x_bitnot(SCRIPT_TRACK *s)
{
    s->stack[s->sp] = ~s->stack[s->sp];
}

/*
================
x_shl

Pops the shift count and shifts the value below it to the left
================
*/
void x_shl(SCRIPT_TRACK *s)
{
    int t;

    t = s->stack[s->sp--];
    s->stack[s->sp] <<= t;
}

/*
================
x_shr

Pops the shift count and shifts the value below it to the right, preserving its sign
================
*/
void x_shr(SCRIPT_TRACK *s)
{
    int t;

    t = s->stack[s->sp--];
    s->stack[s->sp] >>= t;
}

/*
================
x_print

Shows the string selected by the last argument in script window 0. Leaves the track unchanged if the window fails to open.
================
*/
void x_print(SCRIPT_TRACK *s, INT32 *args)
{
    WINDOW *w;

    if ((w = SCR_open_window(s->pContainer, 0))) {
        char *text = SCR_get_string(s->pContainer, args[-1]);    // our name

        s->flag |= SCRF_WINDOW;
        s->state |= SCRS_EVENT | SCRS_WINDOW;
        WND_printf(w, text, NULL);
    }
}

/*
================
x_random

Stores a random integer in the track's register
================
*/
void x_random(SCRIPT_TRACK *s)
{
    s->reg = MT_rand();
}

/*
================
x_test

Tests the flag numbered by the last argument. The track's register gets the bit mask if the flag is set, or 0 if it is clear.
================
*/
void x_test(SCRIPT_TRACK *s, INT32 *args)
{
    int n = args[-1];

    s->reg = s->pFlags[n >> 3] & (1 << (n & 7));
}

/*
================
x_set

Sets the flag numbered by the last argument and leaves the whole updated byte in the track's register
================
*/
void x_set(SCRIPT_TRACK *s, INT32 *args)
{
    int n = args[-1];

    s->reg = (s->pFlags[n >> 3] |= 1 << (n & 7));
}

/*
================
x_event

Ignores the script's event request
================
*/
void x_event(SCRIPT_TRACK *s, INT32 *args)
{
    return;
}

/*
================
x_music

Ignores the script's music request
================
*/
void x_music(SCRIPT_TRACK *s, INT32 *args)
{
    return;
}

/*
================
x_clear

Clears the flag numbered by the last argument and leaves the whole updated byte in the track's register
================
*/
void x_clear(SCRIPT_TRACK *s, INT32 *args)
{
    int n = args[-1];

    s->reg = (s->pFlags[n >> 3] &= ~(1 << (n & 7)));
}

void (*scr_basefunc_tab[])() = {
    x_nop, x_add, x_mul, x_sub, x_div, x_mod, x_or, x_and, x_not, x_neg, x_oror, x_andand, x_xor, x_gt, x_ge, x_lt,
    x_le, x_eq, x_ne, x_jmp, x_beq, x_bne, x_bra, x_call, x_ret, x_pushi16, x_pushi32, x_pushi_eff, x_pop, x_popn,
    x_swap, x_enter, x_leave, x_swapsto, x_fetch, x_sto, x_addsto, x_substo, x_andsto, x_orsto, x_xorsto, x_offset,
    x_nop, x_save_reg, x_push_reg, x_strcmp, x_exit, x_say, x_pushi_fun, x_pushi_fetchm, x_pushi_eff_fetchm,
    x_pushi_eff_fetchm_fetchm, x_bitnot, x_shl, x_shr
};

/*
================
SCR_create

Returns a new script interpreter with room for the requested tracks, or NULL if allocation fails.
The caller supplies the storage for flags and global variables.
================
*/
SCRIPT *SCR_create(WORLD *wp, int num_tracks, void *flags, void *globals)
{
    SCRIPT *sp;
    int size = sizeof(SCRIPT) + num_tracks * sizeof(SCRIPT_TRACK);

    sp = Z_Alloc(size);
    if (sp) {
        memset(sp, 0, size);
        sp->max_tracks = num_tracks;
        sp->wp = wp;
        sp->pFlags = flags;
        sp->pGlobals = globals;
    }
    return sp;
}

/*
================
SCR_close

Frees the interpreter and its tracks. SCR_reset frees the loaded script and closes its windows.
================
*/
void SCR_close(SCRIPT *sp)
{
    Z_Free(sp);
}

/*
================
SCR_reset

Stops all tracks, frees the loaded script and closes its windows.
Restores the default window settings and leaves the flags and global variables intact.
================
*/
void SCR_reset(SCRIPT *sp)
{
    int i;

    if (sp->script_base) {
        Z_Free(sp->script_base);
    }
    sp->script_base = NULL;
    sp->script_code = NULL;
    sp->script_statics = NULL;
    sp->script_publics = NULL;
    sp->num_publics = 0;

    for (i = 0; i < 4; i++) {
        if (sp->win[i]) {
            WND_close(sp->win[i]);
            sp->win[i] = NULL;
        }
    }

    for (i = 0; i < sp->max_tracks; i++) {
        sp->track[i].code = NULL;
    }

    memset(sp->win_param, 0, sizeof(sp->win_param));
    sp->win_id = 0;
    sp->win_param[0].x = 20;
    sp->win_param[0].y = 176;
    sp->win_param[0].w = 30;
    sp->win_param[0].h = 3;
    sp->win_param[0].b = 0;
}

/*
================
SCR_get_string

Returns a pointer into the loaded script. Each string offset counts bytes from the start of the string table.
================
*/
void *SCR_get_string(SCRIPT *sp, int index)
{
    return (CHAR *) sp->script_statics + sp->script_statics[index];
}

/*
================
SCR_update

Runs each active track until it waits or ends. The count it returns includes tracks still waiting and tracks that end this frame.
When a track ends, the player regains control only if no other track still needs the lock.
================
*/
int SCR_update(SCRIPT *sp)
{
    SCRIPT_TRACK *s;
    int i;
    int n;
    BOOL reset_lock_player = FALSE;

    for (s = sp->track, i = 0, n = 0; i < sp->max_tracks; i++, s++) {
        if (s->code) {
            if (s->flag & SCRF_TIME) {
                s->value--;
                if (s->value <= 0) {
                    s->flag &= ~SCRF_TIME;
                }
            }
            if (s->flag & (SCRF_YESNO | SCRF_SELECT)) {
                int i;

                if ((i = sp->win[1]->fontwv.sel) != 0) {
                    // Only positive results are one-based choices.
                    i -= (i > 0);
                    if (s->flag & SCRF_YESNO) {
                        s->reg = i == 0;
                    } else if (i >= 0) {
                        s->reg = sp->menu_xlat[i];
                    } else {
                        s->reg = i;
                    }
                    WND_close(sp->win[1]);
                    sp->win[1] = NULL;
                    s->flag &= ~(SCRF_YESNO | SCRF_SELECT);
                }
            }
            if (s->flag & SCRF_MOVE) {
                if (OBJ_is_move_done((Object *) s->value)) {
                    s->flag &= ~SCRF_MOVE;
                }
            }
            if (s->flag & SCRF_WINDOW) {
                if (!sp->win[0] || (sp->win[0]->fontwv.f & 1)) {
                    s->flag &= ~SCRF_WINDOW;
                }
            }

            while (!s->flag) {
                int code;

                if ((code = s->code[s->pc]) < 0x100) {
                    scr_basefunc_tab[code](s);
                } else {
                    scr_func_tab[code - 0x100](s, &s->stack[s->sp]);
                }
                s->pc++;
            }

            if (s->flag & SCRF_EXIT) {
                s->code = NULL;
                if (s->state & (SCRS_EVENT | SCRS_WINDOW)) {
                    SCR_close_window(sp, 0);
                    reset_lock_player = TRUE;
                }
            }
            n++;
        }
    }

    if (reset_lock_player) {
        Object *p;

        for (s = sp->track, i = 0; i < sp->max_tracks; i++, s++) {
            if (s->code && (s->state & (SCRS_EVENT | SCRS_WINDOW))) {
                return n;
            }
        }
        p = npc[0];
        if (p) {
            ((Actor *) p->pUser)->flags &= ~4;
        }
        lock_player = FALSE;
    }
    return n;
}

/*
================
SCR_init_script

Starts a public script routine on the first free track and skips its entry marker.
Returns the track, or NULL if all tracks are busy or the marker is missing.
================
*/
SCRIPT_TRACK *SCR_init_script(SCRIPT *sp, int index, int arg1, int arg2)
{
    SCRIPT_TRACK *s;
    int i;

    for (s = sp->track, i = 0; i < sp->max_tracks; i++, s++) {
        if (!s->code) {
            s->sp = s->bp = s->reg = 0;
            s->flag = s->state = 0;
            s->pc = sp->script_publics[index];
            s->code = sp->script_code;

            if (s->code[s->pc++] != 42) {
                s->code = NULL;
                return NULL;
            }
            s->pGlobals = sp->pGlobals;
            s->pFlags = sp->pFlags;
            s->pContainer = sp;
            s->wp = sp->wp;

            s->stack[++s->sp] = arg1;
            s->stack[++s->sp] = arg2;
            s->stack[++s->sp] = 2;
            return s;
        }
    }
    return NULL;
}

/*
================
SCR_init_script_pc

Starts a track at the given script word, which must be an entry marker or an enter instruction.
Returns the track number, or -1 if the first word is invalid or all tracks are busy.
================
*/
int SCR_init_script_pc(SCRIPT *sp, int pc, int arg1, int arg2)
{
    int i;
    SCRIPT_TRACK *s;

    for (s = sp->track, i = 0; i < sp->max_tracks; i++, s++) {
        if (!s->code) {
            s->sp = s->bp = s->reg = 0;
            s->flag = s->state = 0;

            s->pc = pc;
            s->code = sp->script_code;

            // A direct call can start at the public marker (42) or at x_enter (31).
            if (s->code[s->pc] != 42 && s->code[s->pc] != 31) {
                s->code = NULL;
                return -1;
            }

            s->pGlobals = sp->pGlobals;
            s->pFlags = sp->pFlags;
            s->pContainer = sp;
            s->wp = sp->wp;

            s->stack[++s->sp] = arg1;
            s->stack[++s->sp] = arg2;
            s->stack[++s->sp] = 2;
            return i;
        }
    }
    return -1;
}

/*
================
SCR_register

Takes ownership of the new script, frees the old one and stops all tracks.
The public entry table, code and strings share the same allocation.
================
*/
void SCR_register(SCRIPT *sp, INT32 *data)
{
    int i;

    if (sp->script_base) {
        Z_Free(sp->script_base);
    }
    sp->script_base = data;

    sp->script_publics = data + 1;
    sp->num_publics = *data;
    data += *data + 1;

    sp->script_code = (inst *) (data + 1);
    // Round the count of 16-bit words up to an even number to keep the next header aligned.
    data = (INT32 *) ((inst *) (data + 1) + ((*data + 1) & ~1));

    sp->script_statics = data + 1;

    for (i = 0; i < sp->max_tracks; i++) {
        sp->track[i].code = NULL;
    }
}

/*
================
SCR_open_window

Reuses the window in the requested slot or opens one with the current settings.
Returns the window, or NULL on failure. Both outcomes lock player control.
================
*/
WINDOW *SCR_open_window(SCRIPT *sp, int index)
{
    if (!sp->win[index]) {
        WINPARAM *t = &sp->win_param[sp->win_id];

        if ((sp->win[index] = WND_open(sp->wp->window, t->x, t->y, t->w, t->h))) {
            sp->win[index]->fontwv.bear = t->b;
        }
    }
    lock_player = TRUE;
    return sp->win[index];
}

/*
================
SCR_set_window

Closes any window in the slot, puts the supplied window in its place and locks player control
================
*/
void SCR_set_window(SCRIPT *sp, int index, WINDOW *wp)
{
    if (sp->win[index]) {
        WND_close(sp->win[index]);
    }
    sp->win[index] = wp;
    lock_player = TRUE;
}

/*
================
SCR_close_window

Closes the window in the slot without changing the player lock
================
*/
void SCR_close_window(SCRIPT *sp, int index)
{
    if (sp->win[index]) {
        WND_close(sp->win[index]);
        sp->win[index] = NULL;
    }
}

/*
================
SCR_set_window_param

Saves the position, size and bear type for one of the script's eight window presets.
Windows already open keep their settings.
================
*/
void SCR_set_window_param(SCRIPT *sp, int win_id, int x, int y, int w, int h, int b)
{
    WINPARAM *t = &sp->win_param[win_id];

    t->x = x;
    t->y = y;
    t->w = w;
    t->h = h;
    t->b = b;
}
