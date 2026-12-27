// particle.c -- emits particles and prepares their vertices and textures for drawing

#include "common.h"

static float calc_value(float start, float delta, float min, float max);
static int UpdateParticles(LPPARTICLEEMITTER parent, float fTimeDelta);

/*
================
calc_value

Adds a random fraction of delta to start and returns the result limited to the range from min to max.
When delta is zero it uses no random number.
================
*/
static float calc_value(float start, float delta, float min, float max)
{
    float d = start;

    if (delta != 0.0f) {
        d += MT_randf() * delta;
    }
    if (d < min) {
        d = min;
    } else if (d > max) {
        d = max;
    }
    return d;
}

/*
================
ParticleEmitter_Create

Returns an empty emitter at origin, or NULL if allocation fails.
The optional callbacks are e_update(emitter, seconds) and p_update(emitter, particle, seconds).
Each takes the elapsed time as a float and returns FALSE to end the life of its emitter or particle.
================
*/
LPPARTICLEEMITTER ParticleEmitter_Create(ParticleSystem *ps, int nMaxParticle, vec4d *origin, BOOL (*e_update)(), BOOL (*p_update)())
{
    LPPARTICLEEMITTER p;
    int i;
    int size;

    // The vertex array follows the particles in the same allocation.
    size = sizeof(PARTICLEEMITTER) + nMaxParticle * (sizeof(PARTICLE) + sizeof(ParticleVertex));
    p = Z_Alloc(size);
    if (p) {
        memset(p, 0, size);
        p->ps = ps;
        p->UserUpdateEmitter = e_update;
        p->UserUpdateParticle = p_update;
        p->hTexture = 0xFFFFFFFF;

        p->PrevLocation = p->Location = *origin;
        p->nMaxParticle = nMaxParticle;

        // A negative age marks a free slot.
        for (i = 0; i < nMaxParticle; i++) {
            p->pParticles[i].fAge = -1.0f;
        }

        m4_set_identity(&p->RotMat);
        p->pv = (ParticleVertex *) &p->pParticles[nMaxParticle];
    }
    return p;
}

/*
================
ParticleEmitter_Close

Frees the emitter, its particles and their vertices. For an emitter in the system, PS_remove_emitter also clears its slot.
================
*/
void ParticleEmitter_Close(LPPARTICLEEMITTER p)
{
    Z_Free(p);
}

/*
================
ParticleEmitter_Update

Returns FALSE if the emitter's callback asks the caller to remove it.
Otherwise it prepares the surviving particles for drawing and releases new ones along the emitter's path.
New particles can first appear on the next update.
================
*/
BOOL ParticleEmitter_Update(LPPARTICLEEMITTER p, float fTimeDelta)
{
    int i;
    int nParticlesDesired;
    float fParticlesNeeded;
    PARTICLE *q;
    vec4d tv;

    // The callback expects a float. A call without a prototype would pass a double.
    if (p->UserUpdateEmitter) {
        if (!((BOOL (*)(LPPARTICLEEMITTER, float)) p->UserUpdateEmitter)(p, fTimeDelta)) {
            return FALSE;
        }
    }
    p->nParticlesAlive = UpdateParticles(p, fTimeDelta);

    fParticlesNeeded = p->nParticlesPerSec * fTimeDelta + p->fEmissionResidue;
    nParticlesDesired = (int) fParticlesNeeded;
    if (!(p->flags & 0x4)) {
        p->fEmissionResidue = fParticlesNeeded - nParticlesDesired;

        V3D_SUB(&tv, &p->Location, &p->PrevLocation);
        V3D_SCALE2(&tv, 1.0f / fTimeDelta);
    } else {
        // While emission is paused, save the whole amount for later.
        p->fEmissionResidue = fParticlesNeeded;
        nParticlesDesired = 0;
    }

    for (q = p->pParticles, i = 0; nParticlesDesired > 0 && i < p->nMaxParticle; i++, q++) {
        float t;
        float yaw;
        float pitch;

        if (q->fAge >= 0.0f) {
            continue;
        }

        q->fAge = 0.0f;
        q->fLifetime = calc_value(p->fLife, p->fLifeDelta, 0.01f, 10.0f);
        t = 1.0f / q->fLifetime;

        q->Color.r = calc_value(p->ColorStart.r, p->ColorDelta.r, 0.0f, 1.0f);
        q->Color.g = calc_value(p->ColorStart.g, p->ColorDelta.g, 0.0f, 1.0f);
        q->Color.b = calc_value(p->ColorStart.b, p->ColorDelta.b, 0.0f, 1.0f);
        q->Color.a = calc_value(p->ColorStart.a, p->ColorDelta.a, 0.0f, 1.0f);

        // ColorDelta = (ColorTarget - Color) * t, all four parts at once
        __asm__ __volatile__(
                "ctc2 %2, $vi21\n"
                "lqc2 vf1, 0(%1)\n"
                "lqc2 vf2, 0(%0)\n"
                "vmulai.xyzw ACC, vf1, I\n"
                "vmsubi.xyzw vf1, vf2, I\n"
                "sqc2 vf1, 0x10(%0)" : : "r"(&q->Color), "r"(&p->ColorTarget), "r"(t));

        q->fSize = calc_value(p->fSizeStart, p->fSizeDelta, 0.001f, 10.0f);
        q->fSizeDelta = (p->fSizeTarget - q->fSize) * t;

        q->fGravity = calc_value(p->fGravityStart, p->fGravityDelta, -5.0f, 5.0f) * 9.8f;
        q->fGravityDelta = (p->fGravityTarget * 9.8f - q->fGravity) * t;

        // Pick a point along this frame's path before scattering the particle around it.
        V3D_SCALE_ADD(&q->Location, &p->PrevLocation, &tv, MT_randf() * fTimeDelta);
        if (p->fDeviation != 0.0f) {
            q->Location.x += (0.5f - MT_randf()) * p->fDeviation;
            q->Location.y += (0.5f - MT_randf()) * p->fDeviation;
            q->Location.z += (0.5f - MT_randf()) * p->fDeviation;
        }
        q->PrevLocation = p->Location;

        // The cone opens around the positive Y axis. The emitter gives its angle in degrees.
        yaw = MT_randf() * 3.1415927f * 2.0f;
        pitch = MT_randf() * p->fTheta * 3.1415927f / 180.0f;
        {
            float sp;
            float cp;
            float sh;
            float ch;

            f_sincos(pitch, &sp, &cp);
            f_sincos(yaw, &sh, &ch);

            q->Velocity.x = sp * sh;
            q->Velocity.y = cp;
            q->Velocity.z = sp * ch;

            if (p->flags & 0x10) {
                v3d_rotate(&q->Velocity, &q->Velocity, &p->RotMat);
            }
        }

        t = calc_value(p->fSpeed, p->fSpeedDelta, 0.0f, 250.0f);
        V3D_SCALE2(&q->Velocity, t);

        nParticlesDesired--;
    }

    p->PrevLocation = p->Location;
    return TRUE;
}

/*
================
ParticleEmitter_SetTexture

Selects a texture numbered 0 through 15 for all particles from this emitter
================
*/
void ParticleEmitter_SetTexture(LPPARTICLEEMITTER p, int tex)
{
    p->hTexture = PS_GetTexture(p->ps, tex);
}

vec4d GRAVITY = { 0.0f, -9.8f, 0.0f, 0.0f };

/*
================
UpdateParticles

Advances the particles and returns the number of vertices ready to draw.
Only particles that survive both the time step and their callback contribute to the parent object's bounds.
================
*/
static int UpdateParticles(LPPARTICLEEMITTER parent, float fTimeDelta)
{
    LPPARTICLE p;
    int i;
    int NumParticlesAlive = 0;
    ParticleVertex *pv;

    // The smallest and the largest values so far stay in vf30 and vf31 of vector unit 0 through the whole loop
    pv = parent->pv;
    __asm__ __volatile__(
            "lqc2 vf30, 0(%0)\n"
            "lqc2 vf31, 0x10(%0)" : : "r"(PS2_minmax));

    for (p = parent->pParticles, i = 0; i < parent->nMaxParticle; i++, p++) {
        if (p->fAge < 0.0f) {
            continue;
        }
        if ((p->fAge += fTimeDelta) >= p->fLifetime) {
            p->fAge = -1.0f;
            continue;
        }

        p->PrevLocation = p->Location;
        V3D_SCALE_ADD2(&p->Location, &p->Velocity, fTimeDelta);
        V3D_SCALE_ADD2(&p->Velocity, &GRAVITY, fTimeDelta * p->fGravity);

        if (parent->UserUpdateParticle) {
            if (!((BOOL (*)(LPPARTICLEEMITTER, LPPARTICLE, float)) parent->UserUpdateParticle)(parent, p, fTimeDelta)) {
                p->fAge = -1.0f;
                continue;
            }
        }

        v4d_scale_add2((vec4d *) &p->Color, (vec4d *) &p->ColorDelta, fTimeDelta);
        p->fSize += fTimeDelta * p->fSizeDelta;
        p->fGravity += fTimeDelta * p->fGravityDelta;

        // The vertex carries the particle size in w. The box extends that far on either side of the centre.
        __asm__ __volatile__(
                "ctc2 %3, $vi21\n"
                "lqc2 vf1, 0(%1)\n"
                "lq $2, 0(%2)\n"
                "vmuli.w vf1, vf0, I\n"
                "vaddi.xyz vf4, vf1, I\n"
                "vsubi.xyz vf3, vf1, I\n"
                "sqc2 vf1, 0(%0)\n"
                "sq $2, 0x10(%0)\n"
                "vmini.xyz vf30, vf30, vf3\n"
                "vmax.xyz vf31, vf31, vf4" : : "r"(pv), "r"(&p->Location), "r"(&p->Color), "r"(p->fSize) : "$2");

        pv++;
        NumParticlesAlive++;
    }

    {
        Object *p = parent->pParent;

        if (p) {
            // An empty emitter keeps the inverted bounds from PS2_minmax.
            __asm__ __volatile__(
                    "sqc2 vf30, 0(%0)\n"
                    "sqc2 vf31, 0x10(%0)" : : "r"(&p->min));
        }
    }
    return NumParticlesAlive;
}

/*
================
ParticleEmitter_SetRotation

Rotates the initial direction of new particles about axis. Pass NULL for axis to turn rotation off.
================
*/
void ParticleEmitter_SetRotation(LPPARTICLEEMITTER p, vec4d *axis, float angle)
{
    if (axis) {
        m4_from_axisangle(&p->RotMat, axis, angle);
        p->flags |= 0x10;
    } else {
        p->flags &= ~0x10;
    }
}

/*
================
PS_create

Loads all 16 texture files and returns an empty system with room for num_emitter emitters.
Returns NULL if the system cannot be allocated.
================
*/
ParticleSystem *PS_create(WORLD *wp, int num_emitter)
{
    ParticleSystem *ps;
    int i;

    ps = Z_Alloc(sizeof(ParticleSystem) + num_emitter * sizeof(PARTICLEEMITTER *));
    if (ps) {
        memset(ps, 0, sizeof(ParticleSystem) + num_emitter * sizeof(PARTICLEEMITTER *));
        ps->wp = wp;
        ps->num_emitter = num_emitter;

        for (i = 0; i < 16; i++) {
            ps->TexHandles[i] = -1;
            ps->Textures[i] = FS_load_file(&bm_particle[i], NULL);
        }
    }
    return ps;
}

/*
================
PS_close

Frees the system and its emitters. The loaded texture files stay in memory.
================
*/
void PS_close(ParticleSystem *ps)
{
    int i;
    PARTICLEEMITTER *ep;

    for (i = 0; i < ps->num_emitter; i++) {
        if ((ep = ps->emitter[i])) {
            ParticleEmitter_Close(ep);
        }
    }
    Z_Free(ps);
}

/*
================
PS_reset

Frees the emitters and clears the cached handles when the world resets its texture table.
The loaded files remain available for the next request.
================
*/
void PS_reset(ParticleSystem *ps)
{
    int i;
    PARTICLEEMITTER *ep;

    for (i = 0; i < ps->num_emitter; i++) {
        if ((ep = ps->emitter[i])) {
            ParticleEmitter_Close(ep);
            ps->emitter[i] = NULL;
        }
    }

    for (i = 0; i < 16; i++) {
        ps->TexHandles[i] = -1;
    }
}

/*
================
PS_add_emitter

Returns a new emitter at origin in the first free slot, or NULL if the system is full or allocation fails
================
*/
PARTICLEEMITTER *PS_add_emitter(ParticleSystem *ps, int max_particle, vec4d *origin, BOOL (*e_update)(), BOOL (*p_update)())
{
    int i;

    for (i = 0; i < ps->num_emitter; i++) {
        if (!ps->emitter[i]) {
            ps->emitter[i] = ParticleEmitter_Create(ps, max_particle, origin, e_update, p_update);
            return ps->emitter[i];
        }
    }
    return NULL;
}

/*
================
PS_remove_emitter

Returns TRUE if it finds and frees the emitter, or FALSE if the emitter is absent from its system
================
*/
BOOL PS_remove_emitter(PARTICLEEMITTER *ep)
{
    int i;
    ParticleSystem *ps = ep->ps;

    for (i = 0; i < ps->num_emitter; i++) {
        if (ep == ps->emitter[i]) {
            ParticleEmitter_Close(ep);
            ps->emitter[i] = NULL;
            return TRUE;
        }
    }
    return FALSE;
}

/*
================
PS_update

Advances the emitters by one frame and frees any whose callback returns FALSE.
Writes back the data cache when there are particle vertices to draw.
================
*/
void PS_update(WORLD *wp, ParticleSystem *ps)
{
    int i;
    int n;
    PARTICLEEMITTER *ep;

    for (i = 0, n = 0; i < ps->num_emitter; i++) {
        if ((ep = ps->emitter[i])) {
            if (!ParticleEmitter_Update(ep, wp->fTime)) {
                ParticleEmitter_Close(ep);
                ps->emitter[i] = NULL;
            } else {
                n += ep->nParticlesAlive;
            }
        }
    }

    if (n > 0) {
        FlushCache(WRITEBACK_DCACHE);
    }
}

/*
================
PS_GetTexture

Returns the handle for a texture numbered 0 through 15, registering it with the world on first use.
If the texture table is full, it returns 0xFFFFFFFF and tries again on the next request.
================
*/
DWORD PS_GetTexture(ParticleSystem *ps, int tex)
{
    if (ps->TexHandles[tex] < 0) {
        ps->TexHandles[tex] = TEX_add_texture_ps2(ps->wp->texture, (PS2BMPHEADER *) ps->Textures[tex] + 1, ps->Textures[tex]);
    }
    return ps->TexHandles[tex];
}
