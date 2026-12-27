// entity.c -- creates and updates particle emitter objects

#include "common.h"

static BOOL OBJ_update_particle(LPPARTICLEEMITTER p, float fTime);

/*
================
SetupParticleParam

Fills an emitter's settings and texture from a script's parameter block, starting at data[1].
The block holds the emission rate, sixteen floats for lifetime, spread, speed, gravity, size and start and end colours, and the texture number.
================
*/
void SetupParticleParam(PARTICLEEMITTER *q, INT32 *data)
{
    q->nParticlesPerSec = data[1];
    q->fLife = *(float *) &data[2];
    q->fLifeDelta = *(float *) &data[3];
    q->fTheta = *(float *) &data[4];
    q->fSpeed = *(float *) &data[5];
    q->fGravityStart = *(float *) &data[6];
    q->fGravityTarget = *(float *) &data[7];

    q->fSizeStart = *(float *) &data[8];
    q->fSizeTarget = *(float *) &data[9];

    q->ColorStart.r = *(float *) &data[10];
    q->ColorStart.g = *(float *) &data[11];
    q->ColorStart.b = *(float *) &data[12];
    q->ColorStart.a = *(float *) &data[13];

    q->ColorTarget.r = *(float *) &data[14];
    q->ColorTarget.g = *(float *) &data[15];
    q->ColorTarget.b = *(float *) &data[16];
    q->ColorTarget.a = *(float *) &data[17];

    ParticleEmitter_SetTexture(q, data[18]);
}

/*
================
OBJ_update_particle

Keeps an emitter's position and orientation in step with its parent object.
Always returns TRUE so the particle system keeps the emitter alive.
================
*/
static BOOL OBJ_update_particle(LPPARTICLEEMITTER p, float fTime)
{
    Object *obj;

    obj = p->pParent;
    if (obj) {
        p->PrevLocation = p->Location;
        p->Location = obj->location;

        // Copies the parent's axes into the emitter's rotation matrix and sets the last row to 0, 0, 0, 1
        __asm__ __volatile__(
                "lq $8, 0x10(%1)\n"
                "lq $9, 0x20(%1)\n"
                "lq $10, 0x30(%1)\n"
                "sq $8, 0(%0)\n"
                "sq $9, 0x10(%0)\n"
                "sq $10, 0x20(%0)\n"
                "sqc2 vf0, 0x30(%0)" : : "r"(&p->RotMat), "r"(&obj->location) : "$8", "$9", "$10");
    }
    return TRUE;
}

/*
================
OBJ_create_particle_object

Creates a particle emitter object at pos, attaches it to the world root and sets its parameters from data.
Returns the new object, or NULL if no object slot is free.
================
*/
Object *OBJ_create_particle_object(WORLD *wp, int max_particle, vec4d *pos, INT32 *data)
{
    Object *p;
    PARTICLEEMITTER *q;

    p = OBJ_add_object(wp->object);
    if (p) {
        p->h.id = 0;
        p->h.type = OBJT_EMITTER;

        p->location = *pos;
        V3D_SET(&p->axis[0], 1.0f, 0.0f, 0.0f);
        V3D_SET(&p->axis[1], 0.0f, 1.0f, 0.0f);
        V3D_SET(&p->axis[2], 0.0f, 0.0f, 1.0f);
        p->scale.x = 1.0f;
        p->scale.y = 1.0f;
        p->scale.z = 1.0f;
        q = PS_add_emitter(wp->particle, max_particle, &p->location, OBJ_update_particle, NULL);
        p->pUser = q;
        q->pParent = p;
        OBJ_attach_to_parent(wp->root_object, p);

        SetupParticleParam(q, data);
    }
    return p;
}
