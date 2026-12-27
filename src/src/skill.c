// skill.c -- loads, frees and runs the equipped fairies' skills

#include "common.h"

static UINT8 _lastusing = 255;
SKILL skill[30];

/*
================
SKILL_init

Clears the table of fairy skills at startup
================
*/
void SKILL_init(void)
{
    SKILL *t = skill;    // our name

    memset(t, 0, sizeof(skill));
}

/*
================
SKILL_rel

Frees the active figure objects of all thirty fairy skills
================
*/
void SKILL_rel(void)
{
    int i;

    for (i = 0; i < 30; i++) {
        SKILL_free(i);
    }
}

/*
================
SKILL_load

Loads the figure object for fairy skill kind, and an extra figure object for fairies 12 and 27.
If the skill already has an active figure, the new one is queued as the next figure instead.
================
*/
void SKILL_load(int kind)
{
    SKILL *t = &skill[kind];
    GAMECNF *cnf = pWorld->cnf;

    if (!t->object) {
        switch (kind) {
        case 12:
            t->object2 = load_figure_object(pWorld, 357);
            break;
        case 27:
            t->object2 = load_figure_object(pWorld, 356);
            break;
        default:
            t->object2 = NULL;
            break;
        }
        if (t->object2) {
            ((Object *) t->object2)->h.type = OBJT_ACTOR;
            ((Object *) t->object2)->h.flags |= 0x14000000;
        }
        t->object = load_figure_object(pWorld, kind + 256);
        if (t->object) {
            ((Object *) t->object)->h.type = OBJT_ACTOR;
            ((Object *) t->object)->h.flags |= 0x14000000;
            GCNF_SETFLAG(cnf, kind + 822);
            t->f |= 1;
        }
    } else if (!t->nextobj) {
        switch (kind) {
        case 12:
            t->nextobj2 = load_figure_object(pWorld, 357);
            break;
        case 27:
            t->nextobj2 = load_figure_object(pWorld, 356);
            break;
        default:
            t->nextobj2 = NULL;
            break;
        }
        if (t->nextobj2) {
            ((Object *) t->nextobj2)->h.type = OBJT_ACTOR;
            ((Object *) t->nextobj2)->h.flags |= 0x14000000;
        }
        t->nextobj = load_figure_object(pWorld, kind + 256);
        if (t->nextobj) {
            ((Object *) t->nextobj)->h.type = OBJT_ACTOR;
            ((Object *) t->nextobj)->h.flags |= 0x14000000;
        }
    }
}

/*
================
SKILL_free

Removes the active figure objects of fairy skill kind and clears its loaded flag
================
*/
void SKILL_free(int kind)
{
    SKILL *t = &skill[kind];
    GAMECNF *cnf = pWorld->cnf;

    GCNF_CLRFLAG(cnf, kind + 822);
    if (t->object) {
        OBJ_remove_object(pWorld->object, t->object);
        t->object = NULL;
    }
    if (t->object2) {
        OBJ_remove_object(pWorld->object, t->object2);
        t->object2 = NULL;
    }
}

/*
================
SKILL_free_next

Removes any queued replacement figure objects of fairy skill kind
================
*/
void SKILL_free_next(int kind)
{
    SKILL *t = &skill[kind];
    GAMECNF *cnf = pWorld->cnf;    // guess: nothing reads it

    if (t->nextobj) {
        OBJ_remove_object(pWorld->object, t->nextobj);
        t->nextobj = NULL;
    }
    if (t->nextobj2) {
        OBJ_remove_object(pWorld->object, t->nextobj2);
        t->nextobj2 = NULL;
    }
}

/*
================
SKILL_remove

Dismisses an active fairy skill kind by starting its script in removal mode and marking it for cleanup.
Does nothing to the figure if the skill is not loaded or is already being removed.
================
*/
void SKILL_remove(int kind)
{
    GAMECNF *cnf = pWorld->cnf;
    SKILL *t = &skill[kind];

    GCNF_CLRFLAG(cnf, kind + 870);
    if (t->object) {
        if (!(t->f & 2)) {
            if (t->script) {
                npc[31] = t->object;
                npc[30] = t->object2;
                SCR_init_script_pc(pWorld->script, t->script, (int) t->object, 2);
            }
            GCNF_CLRFLAG(cnf, kind + 870);
            t->f &= ~1;
            t->f |= 2;
        }
    }
}

/*
================
SKILL_reset

Resets all thirty fairy skills, clearing their state and scripts and freeing both active and queued figures
================
*/
void SKILL_reset(void)
{
    SKILL *t = skill;
    int i;

    for (i = 0; i < 30; t++, i++) {
        t->f = 0;
        t->script = 0;
        SKILL_free(i);
        SKILL_free_next(i);
    }
}

/*
================
SKILL_reload

Loads the figures for the two currently equipped fairies
================
*/
void SKILL_reload(void)
{
    GAMECNF *cnf = pWorld->cnf;

    if (cnf->eqfairy[0] != 0) {
        SKILL_load(cnf->eqfairy[0] - 1);
    }
    if (cnf->eqfairy[1] != 0) {
        SKILL_load(cnf->eqfairy[1] - 1);
    }
}

/*
================
SKILL_attach

Registers the script entry point pc for fairy skill kind
================
*/
void SKILL_attach(SCRIPT *sp, int kind, int pc)
{
    SKILL *t = &skill[kind];

    t->script = pc;
}

/*
================
SKILL_update

Finishes dismissing fairy skills whose removal script has cleared their loaded flag.
Frees the old figure objects and promotes any queued replacement figure to active.
================
*/
void SKILL_update(void)
{
    SKILL *t = skill;
    GAMECNF *cnf = pWorld->cnf;
    int i;

    for (i = 0; i < 30; t++, i++) {
        if (t->f & 2) {
            if (!GCNF_FLAG(cnf, i + 822)) {
                SKILL_free(i);
                t->f &= ~2;
                if (t->nextobj) {
                    t->object = t->nextobj;
                    t->object2 = t->nextobj2;
                    t->nextobj = NULL;
                    t->nextobj2 = NULL;
                    GCNF_SETFLAG(cnf, i + 822);
                    t->f |= 1;
                }
            }
        }
    }
}

/*
================
SKILL_proc

Activates or cancels fairy skill kind when triggered, playing a rejection sound if it is unavailable,
blocked by the player's current action, or short on AP. Deducts the skill's AP cost when activating it,
records kind as the last used skill, and starts its script.
================
*/
void SKILL_proc(int kind)
{
    SKILL *t = &skill[kind];
    GAMECNF *cnf = pWorld->cnf;

    if (!t->script) {
        SND_sfxplay2d_inst(0x103, 0, 256, 0);
    } else if (!t->object) {
        SND_sfxplay2d_inst(0x135, 0, 256, 0);
    } else {
        int mode = GCNF_FLAG(cnf, kind + 870);

        switch (((Actor *) npc[0]->pUser)->action) {
        case 14:
            if (kind != 19) {
                SND_sfxplay2d_inst(0x103, 0, 256, 0);
                return;
            }
            break;
        case 15:
            if (kind != 19) {
                SND_sfxplay2d_inst(0x103, 0, 256, 0);
                return;
            }
            if (!mode) {
                SND_sfxplay2d_inst(0x103, 0, 256, 0);
                return;
            }
            break;
        }

        if (!mode) {
            if (cnf->ap < (int) eqfairy[kind].ap) {
                SND_sfxplay2d_inst(0x103, 0, 256, 0);
                return;
            }
            cnf->ap -= eqfairy[kind].ap;
        }

        npc[31] = t->object;
        npc[30] = t->object2;
        _lastusing = kind;
        SCR_init_script_pc(pWorld->script, t->script, (int) t->object, mode);
    }
}

/*
================
SKILL_lastusing

Returns the kind index of the most recently triggered fairy skill, or 255 if none has been used yet
================
*/
int SKILL_lastusing(void)
{
    return _lastusing;
}
