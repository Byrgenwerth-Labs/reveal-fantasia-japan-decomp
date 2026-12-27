// physenv.c -- particles, springs and collisions in the cloth simulation

#include "common.h"

static BOOL test_point_in_plane(tCollisionPlane *plane, vec4d *vp);
static BOOL detect_collision_with_plane(tCollisionPlane *plane, vec4d *p0, vec4d *p1, vec4d *p2, float *t);

/*
================
ClothPhysEnv_create

Returns an empty cloth simulation with gravity and collisions enabled, or NULL if allocation fails
================
*/
ClothPhysEnv *ClothPhysEnv_create(void)
{
    ClothPhysEnv *cp = Z_Alloc(sizeof(ClothPhysEnv));

    if (cp) {
        memset(cp, 0, sizeof(ClothPhysEnv));

        cp->IntegratorType = 0;

        cp->Pick[0] = -1;
        cp->Pick[1] = -1;

        cp->UseGravity = TRUE;
        cp->CollisionActive = TRUE;
        cp->CollisionRootFinding = FALSE;

        V3D_SET(&cp->Gravity, 0.0f, -0.2f, 0.0f);
        cp->UserForceMag = 100.0f;
        cp->UserForceActive = FALSE;
        cp->Kd = 0.04f;
        cp->Kr = 0.1f;
        cp->Ksh = 5.0f;
        cp->Ksd = 0.1f;

        cp->MaxPlane = 0;
        cp->MaxSphere = 0;
    }
    return cp;
}

/*
================
ClothPhysEnv_close

Frees the cloth simulation and its particles, springs and collision shapes
================
*/
void ClothPhysEnv_close(ClothPhysEnv *cp)
{
    FreePtr((void **) &cp->ParticleSys);
    FreePtr((void **) &cp->CollisionPlane);
    FreePtr((void **) &cp->Spring);
    FreePtr((void **) &cp->Sphere);
    Z_Free(cp);
}

/*
================
ClothPhysEnv_SetWorldParticles

Sets the starting shape of the cloth and gives each particle the same mass.
Returns TRUE on success or FALSE if allocation fails after the old particles have been freed.
================
*/
BOOL ClothPhysEnv_SetWorldParticles(ClothPhysEnv *cp, vec4d *coords, int particleCnt, float mass)
{
    int i;
    tParticle *tempParticle;
    float oneOverMass = 1.0f / mass;

    FreePtr((void **) &cp->ParticleSys);

    if ((cp->ParticleSys = Z_Alloc(particleCnt * (7 * sizeof(tParticle) + 5 * sizeof(tContact))))) {
        cp->ParticleCnt = particleCnt;

        memset(cp->ParticleSys, 0, particleCnt * (7 * sizeof(tParticle) + 5 * sizeof(tContact)));

        cp->CurrentSys = &cp->ParticleSys[particleCnt];
        cp->TargetSys = &cp->ParticleSys[particleCnt * 2];
        // The first temporary array shares the target's space.
        for (i = 0; i < 5; i++) {
            cp->TempSys[i] = &cp->ParticleSys[particleCnt * (i + 2)];
        }

        cp->Contact = (tContact *) &cp->ParticleSys[particleCnt * (i + 2)];
        cp->ContactCnt = 0;

        tempParticle = cp->ParticleSys;
        for (i = 0; i < particleCnt; i++, coords++) {
            V3D_COPY3(&tempParticle->pos, coords);
            tempParticle->pos.w = 0.0f;
            tempParticle->oneOverM = oneOverMass;
            tempParticle++;
        }

        ClothPhysEnv_ResetWorld(cp);
        return TRUE;
    }
    return FALSE;
}

/*
================
ClothPhysEnv_FreeSystem

Discards the particles and springs but keeps the collision shapes and simulation settings
================
*/
void ClothPhysEnv_FreeSystem(ClothPhysEnv *cp)
{
    cp->Pick[0] = -1;
    cp->Pick[1] = -1;
    FreePtr((void **) &cp->ParticleSys);
    FreePtr((void **) &cp->Spring);
    cp->SpringCnt = 0;
    cp->ParticleCnt = 0;
}

/*
================
ClothPhysEnv_ResetWorld

Restores both the current and next states of the cloth from the saved particles
================
*/
void ClothPhysEnv_ResetWorld(ClothPhysEnv *cp)
{
    memcpy(cp->CurrentSys, cp->ParticleSys, cp->ParticleCnt * sizeof(tParticle));
    memcpy(cp->TargetSys, cp->ParticleSys, cp->ParticleCnt * sizeof(tParticle));
}

/*
================
ClothPhysEnv_ApplyUserForce

Scales the supplied force by UserForceMag and activates it for the cloth simulation
================
*/
void ClothPhysEnv_ApplyUserForce(ClothPhysEnv *cp, vec4d *force)
{
    V3D_SCALE(&cp->UserForce, force, cp->UserForceMag);
    cp->UserForceActive = TRUE;
}

/*
================
ClothPhysEnv_AddSpring

Joins two particles with a spring whose rest length is their current distance apart.
Ignores negative indices and requests beyond the spring limit.
================
*/
void ClothPhysEnv_AddSpring(ClothPhysEnv *cp, int v1, int v2, float Ksh, float Ksd)
{
    tSpring *spring;

    if (v1 >= 0 && v2 >= 0) {
        if (cp->SpringCnt < cp->MaxSpring) {
            spring = &cp->Spring[cp->SpringCnt++];

            spring->Ks = Ksh;
            spring->Kd = Ksd;
            spring->p1 = v1;
            spring->p2 = v2;
            spring->restLen = v3d_dist(&cp->CurrentSys[v1].pos, &cp->CurrentSys[v2].pos);
            spring->maxLen = spring->restLen * 1.5f;
        }
    }
}

/*
================
ClothPhysEnv_AllocSpring

Replaces the springs with an empty array and returns TRUE.
Returns FALSE and keeps the old springs if allocation fails.
================
*/
BOOL ClothPhysEnv_AllocSpring(ClothPhysEnv *cp, int num_spring)
{
    tSpring *spring;

    spring = Z_Alloc(num_spring * sizeof(tSpring));
    if (!spring) {
        return FALSE;
    }
    if (cp->Spring) {
        // BUG: the memory came from Z_Alloc(), so Z_Free() would be right
        free(cp->Spring);
    }

    cp->Spring = spring;
    cp->MaxSpring = num_spring;
    cp->SpringCnt = 0;
    return TRUE;
}

/*
================
ClothPhysEnv_AllocCollisionPlane

Replaces the collision planes with an empty array and returns TRUE.
Returns FALSE and keeps the old planes if allocation fails.
================
*/
BOOL ClothPhysEnv_AllocCollisionPlane(ClothPhysEnv *cp, int num_planes)
{
    tCollisionPlane *plane;

    plane = Z_Alloc(num_planes * sizeof(tCollisionPlane));
    if (!plane) {
        return FALSE;
    }
    if (cp->CollisionPlane) {
        // BUG: the memory came from Z_Alloc(), so Z_Free() would be right
        free(cp->CollisionPlane);
    }

    cp->CollisionPlane = plane;
    cp->MaxPlane = num_planes;
    cp->CollisionPlaneCnt = 0;
    return TRUE;
}

/*
================
ClothPhysEnv_ResetPlane

Clears the list of collision planes and keeps the space for the next set
================
*/
void ClothPhysEnv_ResetPlane(ClothPhysEnv *cp)
{
    cp->CollisionPlaneCnt = 0;
}

/*
================
ClothPhysEnv_AddPlane

Adds a collision plane from four indexed vertices. The first three determine its normal.
Returns TRUE on success or FALSE if the array is full.
================
*/
BOOL ClothPhysEnv_AddPlane(ClothPhysEnv *cp, WORD *indices, vec4d *v)
{
    tCollisionPlane *plane;

    if (cp->CollisionPlaneCnt < cp->MaxPlane) {
        plane = &cp->CollisionPlane[cp->CollisionPlaneCnt++];

        // Copies the four corners, 16 bytes at a time: plane->v[i] = v[indices[i]]
        __asm__ __volatile__(
                "lhu $2, 0(%1)\n"
                "lhu $3, 2(%1)\n"
                "lhu $4, 4(%1)\n"
                "lhu $5, 6(%1)\n"
                "sll $2, $2, 4\n"
                "sll $3, $3, 4\n"
                "sll $4, $4, 4\n"
                "sll $5, $5, 4\n"
                "addu $2, $2, %2\n"
                "addu $3, $3, %2\n"
                "addu $4, $4, %2\n"
                "addu $5, $5, %2\n"
                "lq $2, 0($2)\n"
                "lq $3, 0($3)\n"
                "lq $4, 0($4)\n"
                "lq $5, 0($5)\n"
                "sq $2, 0x10(%0)\n"
                "sq $3, 0x20(%0)\n"
                "sq $4, 0x30(%0)\n"
                "sq $5, 0x40(%0)" : : "r"(plane), "r"(indices), "r"(v) : "$2", "$3", "$4", "$5");

        v3d_normal((vec4d *) &plane->n, &plane->v[0], &plane->v[1], &plane->v[2]);
        plane->d = -V3D_DOT(&plane->n, &plane->v[0]);
        return TRUE;
    }
    return FALSE;
}

/*
================
ClothPhysEnv_AllocSphere

Replaces the collision spheres with an empty array and returns TRUE.
Returns FALSE and keeps the old spheres if allocation fails.
================
*/
BOOL ClothPhysEnv_AllocSphere(ClothPhysEnv *cp, int num_sphere)
{
    tCollisionSphere *sphere;

    sphere = Z_Alloc(num_sphere * sizeof(tCollisionSphere));
    if (!sphere) {
        return FALSE;
    }
    if (cp->Sphere) {
        // BUG: the memory came from Z_Alloc(), so Z_Free() would be right
        free(cp->Sphere);
    }

    cp->Sphere = sphere;
    cp->MaxSphere = num_sphere;
    cp->SphereCnt = 0;
    return TRUE;
}

/*
================
ClothPhysEnv_ResetSphere

Clears the list of collision spheres and keeps the space for the next set
================
*/
void ClothPhysEnv_ResetSphere(ClothPhysEnv *cp)
{
    cp->SphereCnt = 0;
}

/*
================
ClothPhysEnv_AddSphere

Adds a collision sphere with a direction for the front and back test.
Returns TRUE on success or FALSE if the array is full.
================
*/
BOOL ClothPhysEnv_AddSphere(ClothPhysEnv *cp, vec4d *pos, vec4d *dir, float radius)
{
    tCollisionSphere *sphere;

    if (cp->SphereCnt < cp->MaxSphere) {
        sphere = &cp->Sphere[cp->SphereCnt++];
        V3D_COPY3(&sphere->pos, pos);
        V3D_COPY3(&sphere->dir, dir);
        sphere->radius = radius;
        sphere->radius_sq = radius * radius;
        return TRUE;
    }
    return FALSE;
}

/*
================
ClothPhysEnv_ComputeForces

Combines gravity, damping and spring forces, using any pending force on the picked particles once.
Overstretched springs also pull their movable ends closer together. The optional user callback runs last.
================
*/
void ClothPhysEnv_ComputeForces(ClothPhysEnv *cp, tParticle *system)
{
    int loop;
    tParticle *curParticle;
    tParticle *p1;
    tParticle *p2;
    tSpring *spring;
    float dist;
    float Hterm;
    float Dterm;
    vec4d deltaV;    // nothing reads it
    vec4d deltaP;    // nothing reads it
    vec4d f;    // nothing reads it

    curParticle = system;
    for (loop = 0; loop < cp->ParticleCnt; loop++) {
        float d;

        __asm__ __volatile__(
                "lqc2 vf3, 0x10(%0)\n"          // v
                "lqc2 vf4, 0x20(%0)" : : "r"(curParticle));

        // The accumulator holds the force from here to the end of the loop: first the weight
        if (cp->UseGravity && curParticle->oneOverM != 0.0f) {
            __asm__ __volatile__(
                    "ctc2 %1, $vi21\n"
                    "lqc2 vf1, 0(%0)\n"
                    "vmulai.xyz ACC, vf1, I" : : "r"(&cp->Gravity), "r"(1.0f / curParticle->oneOverM));
        } else {
            __asm__ __volatile__("vsuba.xyzw ACC, vf0, vf0");
        }

        // ... less the drag of the air
        if (cp->UseDamping) {
            d = cp->Kd;
        } else {
            d = 0.002f;
        }
        __asm__ __volatile__(
                "ctc2 %1, $vi21\n"
                "vnop\n"
                "vmaddi.xyz vf1, vf3, I\n"
                "vmove.w vf1, vf4\n"
                "sqc2 vf1, 0x20(%0)" : : "r"(curParticle), "r"(-d));
        curParticle++;
    }

    if (cp->UserForceActive) {
        __asm__ __volatile__("lqc2 vf2, 0(%0)" : : "r"(&cp->UserForce));
        if (cp->Pick[0] != -1) {
            __asm__ __volatile__(
                    "lqc2 vf1, 0x20(%0)\n"
                    "vadd.xyz vf1, vf1, vf2\n"
                    "sqc2 vf1, 0x20(%0)" : : "r"(&system[cp->Pick[0]]));
        }
        if (cp->Pick[1] != -1) {
            __asm__ __volatile__(
                    "lqc2 vf1, 0x20(%0)\n"
                    "vadd.xyz vf1, vf1, vf2\n"
                    "sqc2 vf1, 0x20(%0)" : : "r"(&system[cp->Pick[1]]));
        }
        V3D_SET(&cp->UserForce, 0.0f, 0.0f, 0.0f);
        cp->UserForceActive = FALSE;
    }

    spring = cp->Spring;
    for (loop = 0; loop < cp->SpringCnt; loop++) {
        p1 = &system[spring->p1];
        p2 = &system[spring->p2];

        // The way from p2 to p1 as a direction in vf3 and a length in dist, the difference of their speeds in vf6, the spring's damping in vf7
        __asm__ __volatile__(
                "lqc2 vf1, 0(%1)\n"                 // the places
                "lqc2 vf2, 0(%2)\n"
                "lqc2 vf6, 0x10(%1)\n"              // and the speeds
                "lqc2 vf7, 0x10(%2)\n"
                "vsub.xyz vf3, vf1, vf2\n"
                "vaddy.x vf4, vf0, vf3y\n"
                "vaddz.x vf5, vf0, vf3z\n"
                "vmula.x ACC, vf3, vf3\n"
                "vmadday.x ACC, vf4, vf3y\n"
                "vmaddz.x vf4, vf5, vf3z\n"
                "vrsqrt Q, vf0w, vf4x\n"
                "vsub.xyz vf6, vf6, vf7\n"
                "lw $2, 0xc(%3)\n"
                "qmtc2 $2, vf7\n"
                "vwaitq\n"
                "vmulq.xyz vf3, vf3, Q\n"
                "vmulq.x vf4, vf4, Q\n"
                "qmfc2 %0, vf4"
                : "=r"(dist) : "r"(p1), "r"(p2), "r"(spring) : "$2");

        if (dist >= 0.0000001f) {
            // A spring that is stretched too far pulls its two ends together at once
            if (dist > spring->maxLen) {
                float l = (dist - spring->restLen) * 0.5f;

                __asm__ __volatile__("qmtc2 %0, vf4" : : "r"(l));
                if (p1->oneOverM != 0.0f) {
                    __asm__ __volatile__(
                            "vadda.xyz ACC, vf1, vf0\n"
                            "vmsubx.xyz vf1, vf3, vf4x\n"
                            "sqc2 vf1, 0(%0)" : : "r"(p1));
                }
                if (p2->oneOverM != 0.0f) {
                    __asm__ __volatile__(
                            "vadda.xyz ACC, vf2, vf0\n"
                            "vmaddx.xyz vf2, vf3, vf4x\n"
                            "sqc2 vf2, 0(%0)" : : "r"(p2));
                }
                dist -= l;
            }

            Hterm = (dist - spring->restLen) * spring->Ks;
            __asm__ __volatile__(
                    "vaddy.x vf4, vf0, vf6y\n"
                    "vaddz.x vf5, vf0, vf6z\n"
                    "vmula.x ACC, vf6, vf3\n"
                    "vmadday.x ACC, vf4, vf3y\n"
                    "vmaddz.x vf4, vf5, vf3z\n"
                    "vmul.x vf4, vf4, vf7\n"
                    "qmfc2 %0, vf4" : "=r"(Dterm));

            // The force along the spring, on each end the other way round
            __asm__ __volatile__(
                    "ctc2 %2, $vi21\n"
                    "lqc2 vf1, 0x20(%0)\n"
                    "lqc2 vf2, 0x20(%1)\n"
                    "vmuli.xyz vf3, vf3, I\n"
                    "vadd.xyz vf1, vf1, vf3\n"
                    "vsub.xyz vf2, vf2, vf3\n"
                    "sqc2 vf1, 0x20(%0)\n"
                    "sqc2 vf2, 0x20(%1)" : : "r"(p1), "r"(p2), "r"(-(Hterm + Dterm)));
        }
        spring++;
    }

    if (cp->UserForceCB) {
        cp->UserForceCB(cp, system);
    }
}

/*
================
ClothPhysEnv_IntegrateSysOverTime

Advances the initial particles by deltaTime using the forces in source and the new velocity for each move.
Only the velocities and positions in target change.
================
*/
void ClothPhysEnv_IntegrateSysOverTime(ClothPhysEnv *cp, tParticle *initial, tParticle *source, tParticle *target, float deltaTime)
{
    __asm__ __volatile__(
            ".set noreorder\n"
            "lw $2, 0x6C(%0)\n"
            "mfc1 $3, %4\n"                       // deltaTime
            "blez $2, 2f\n"
            "qmtc2 $3, vf7\n"
            "1: lqc2 vf6, 0x20(%1)\n"
            "lqc2 vf1, 0x10(%1)\n"
            "lqc2 vf2, 0x20(%2)\n"
            "lqc2 vf3, 0(%1)\n"
            "addiu $2, $2, -1\n"
            "vmulx.w vf6, vf6, vf7x\n"            // oneOverM * deltaTime
            "vadda.xyz ACC, vf1, vf0\n"
            "vmaddw.xyz vf1, vf2, vf6w\n"         // the new speed ...
            "vadda.xyz ACC, vf3, vf0\n"
            "vmaddx.xyz vf3, vf1, vf7x\n"         // ... and with it the new place
            "addiu %1, %1, 0x30\n"
            "addiu %2, %2, 0x30\n"
            "sqc2 vf1, 0x10(%3)\n"
            "sqc2 vf3, 0(%3)\n"
            "bgtz $2, 1b\n"
            "addiu %3, %3, 0x30\n"
            "2:\n"
            ".set reorder" : : "r"(cp), "r"(initial), "r"(source), "r"(target), "f"(deltaTime) : "$2", "$3");
}

/*
================
ClothPhysEnv_EulerIntegrate

Advances the cloth one step using the forces already in CurrentSys
================
*/
void ClothPhysEnv_EulerIntegrate(ClothPhysEnv *cp, float DeltaTime)
{
    ClothPhysEnv_IntegrateSysOverTime(cp, cp->CurrentSys, cp->CurrentSys, cp->TargetSys, DeltaTime);
}

/*
================
ClothPhysEnv_MidPointIntegrate

Estimates the forces halfway through the step and uses them for the full step
================
*/
void ClothPhysEnv_MidPointIntegrate(ClothPhysEnv *cp, float DeltaTime)
{
    float halfDeltaT;    // our name

    halfDeltaT = DeltaTime * 0.5f;
    ClothPhysEnv_IntegrateSysOverTime(cp, cp->CurrentSys, cp->CurrentSys, cp->TempSys[0], halfDeltaT);
    ClothPhysEnv_ComputeForces(cp, cp->TempSys[0]);
    ClothPhysEnv_IntegrateSysOverTime(cp, cp->CurrentSys, cp->TempSys[0], cp->TargetSys, DeltaTime);
}

/*
================
ClothPhysEnv_RK4Integrate

Combines four estimates of the change in velocity and position over one step.
The first estimate uses the forces already in CurrentSys.
================
*/
void ClothPhysEnv_RK4Integrate(ClothPhysEnv *cp, float DeltaTime)
{
    int loop;
    float halfDeltaT;
    float sixthDeltaT;
    tParticle *source;
    tParticle *target;
    tParticle *accum1;
    tParticle *accum2;
    tParticle *accum3;
    tParticle *accum4;

    halfDeltaT = DeltaTime * 0.5f;
    sixthDeltaT = 1.0f / 6.0f;

    // TempSys[0] holds the trial particles. The other four arrays keep the changes for each stage.
    source = cp->CurrentSys;
    target = cp->TempSys[0];
    accum1 = cp->TempSys[1];
    for (loop = 0; loop < cp->ParticleCnt; loop++) {
        V3D_SCALE(&accum1->f, &source->f, halfDeltaT * source->oneOverM);
        V3D_SCALE(&accum1->v, &source->v, halfDeltaT);

        V3D_ADD(&target->v, &source->v, &accum1->f);
        target->oneOverM = source->oneOverM;
        V3D_ADD(&target->pos, &source->pos, &accum1->v);

        source++;
        target++;
        accum1++;
    }
    ClothPhysEnv_ComputeForces(cp, cp->TempSys[0]);

    source = cp->CurrentSys;
    target = cp->TempSys[0];
    accum1 = cp->TempSys[2];
    for (loop = 0; loop < cp->ParticleCnt; loop++) {
        V3D_SCALE(&accum1->f, &target->f, halfDeltaT * source->oneOverM);
        V3D_SCALE(&accum1->v, &target->v, halfDeltaT);

        V3D_ADD(&target->v, &source->v, &accum1->f);
        target->oneOverM = source->oneOverM;
        V3D_ADD(&target->pos, &source->pos, &accum1->v);

        source++;
        target++;
        accum1++;
    }
    ClothPhysEnv_ComputeForces(cp, cp->TempSys[0]);

    source = cp->CurrentSys;
    target = cp->TempSys[0];
    accum1 = cp->TempSys[3];
    for (loop = 0; loop < cp->ParticleCnt; loop++) {
        V3D_SCALE(&accum1->f, &target->f, DeltaTime * source->oneOverM);
        V3D_SCALE(&accum1->v, &target->v, DeltaTime);

        V3D_ADD(&target->v, &source->v, &accum1->f);
        target->oneOverM = source->oneOverM;
        V3D_ADD(&target->pos, &source->pos, &accum1->v);

        source++;
        target++;
        accum1++;
    }
    ClothPhysEnv_ComputeForces(cp, cp->TempSys[0]);

    source = cp->CurrentSys;
    target = cp->TempSys[0];
    accum1 = cp->TempSys[4];
    for (loop = 0; loop < cp->ParticleCnt; loop++) {
        V3D_SCALE(&accum1->f, &target->f, DeltaTime * source->oneOverM);
        V3D_SCALE(&accum1->v, &target->v, DeltaTime);

        source++;
        target++;
        accum1++;
    }

    source = cp->CurrentSys;
    target = cp->TargetSys;
    accum1 = cp->TempSys[1];
    accum2 = cp->TempSys[2];
    accum3 = cp->TempSys[3];
    accum4 = cp->TempSys[4];
    for (loop = 0; loop < cp->ParticleCnt; loop++) {
        target->v.x = ((accum2->f.x + accum3->f.x) * 2.0f + accum1->f.x + accum4->f.x) * sixthDeltaT + source->v.x;
        target->v.y = ((accum2->f.y + accum3->f.y) * 2.0f + accum1->f.y + accum4->f.y) * sixthDeltaT + source->v.y;
        target->v.z = ((accum2->f.z + accum3->f.z) * 2.0f + accum1->f.z + accum4->f.z) * sixthDeltaT + source->v.z;

        target->pos.x = ((accum2->v.x + accum3->v.x) * 2.0f + accum1->v.x + accum4->v.x) * sixthDeltaT + source->pos.x;
        target->pos.y = ((accum2->v.y + accum3->v.y) * 2.0f + accum1->v.y + accum4->v.y) * sixthDeltaT + source->pos.y;
        target->pos.z = ((accum2->v.z + accum3->v.z) * 2.0f + accum1->v.z + accum4->v.z) * sixthDeltaT + source->pos.z;

        source++;
        target++;
        accum1++;
        accum2++;
        accum3++;
        accum4++;
    }
}

/*
================
test_point_in_plane

Returns TRUE if a point on the plane lies strictly inside its four edges
================
*/
static BOOL test_point_in_plane(tCollisionPlane *plane, vec4d *vp)
{
    static BYTE ij_table[3][2] = {
        { 2, 1 },
        { 0, 2 },
        { 1, 0 }
    };
    int j;
    int m;
    int n;
    vec4d t;
    float x;
    float y;
    vec4d *p0;
    vec4d *p1;
    int biggest;

    // Drop the largest component of the normal and keep the winding of the four corners.
    t.x = FABS(plane->n.x);
    t.y = FABS(plane->n.y);
    t.z = FABS(plane->n.z);

    if (t.x > t.y) {
        biggest = t.x > t.z ? 0 : 2;
    } else {
        biggest = t.y > t.z ? 1 : 2;
    }
    if ((&plane->n.x)[biggest] > 0.0f) {
        m = ij_table[biggest][0];
        n = ij_table[biggest][1];
    } else {
        m = ij_table[biggest][1];
        n = ij_table[biggest][0];
    }

    x = (&vp->x)[m];
    y = (&vp->x)[n];
    p1 = &plane->v[3];

    for (j = 0; j < 4; j++) {
        float edge_x;
        float edge_y;
        float tx;
        float ty;

        p0 = p1;
        p1 = &plane->v[j];

        tx = (&p0->x)[m];
        ty = (&p0->x)[n];
        edge_x = (&p1->x)[m] - tx;
        edge_y = (&p1->x)[n] - ty;
        tx = x - tx;
        ty = y - ty;

        if (-tx * edge_y + ty * edge_x >= 0.0f) {
            return FALSE;
        }
    }
    return TRUE;
}

/*
================
detect_collision_with_plane

Returns FALSE if the step from p0 to p1 has almost no motion along the plane normal.
Otherwise it returns TRUE and gives the intersection in p2. The fraction t can fall outside the step.
================
*/
static BOOL detect_collision_with_plane(tCollisionPlane *plane, vec4d *p0, vec4d *p1, vec4d *p2, float *t)
{
    vec4d v;
    float denom;    // our name

    V3D_SUB(&v, p1, p0);
    denom = V3D_DOT(&plane->n, &v);

    if (FABS(denom) > 0.0000001f) {
        float d = -(V3D_DOT(&plane->n, p0) + plane->d) / denom;

        V3D_SCALE_ADD(p2, p0, &v, d);
        *t = d;
        return TRUE;
    }
    return FALSE;
}

/*
================
ClothPhysEnv_CheckForCollisions

Pushes movable particles out of spheres and records contacts where a particle is moving into the surface.
Returns 2 if there are contacts to resolve or 0 otherwise. Leaves t untouched.
================
*/
int ClothPhysEnv_CheckForCollisions(ClothPhysEnv *cp, tParticle *system, tParticle *source, float *t)
{
    int collisionState = 0;
    int i;
    int j;
    tParticle *curParticle;

    cp->ContactCnt = 0;
    curParticle = system;
    for (i = 0; i < cp->ParticleCnt; i++, curParticle++) {
        if (curParticle->oneOverM != 0.0f) {
            float dist_min = 3.4028235e+38f;
            tCollisionSphere *sphere_n = NULL;
            BOOL collide = FALSE;

            for (j = 0; j < cp->SphereCnt; j++) {
                tCollisionSphere *sphere = &cp->Sphere[j];
                vec4d distVect;
                float radius_sq;
                float dist;

                V3D_SUB(&distVect, &curParticle->pos, &sphere->pos);
                radius_sq = V3D_MAG_SQUARED(&distVect);
                dist = radius_sq - sphere->radius_sq;

                // Of the spheres facing away from the particle, keep the one with the nearest centre.
                if (V3D_DOT(&distVect, &sphere->dir) < 0.0f && radius_sq < dist_min) {
                    dist_min = radius_sq;
                    sphere_n = sphere;
                }

                if (dist < 0.001f) {
                    float r_dist = FRSQRT(radius_sq);

                    if (dist < -0.001f) {
                        V3D_SCALE_ADD(&curParticle->pos, &sphere->pos, &distVect, r_dist * sphere->radius);
                        V3D_SET(&curParticle->v, 0.0f, 0.0f, 0.0f);
                    } else {
                        float d;    // our name

                        V3D_SCALE2(&distVect, r_dist);
                        d = V3D_DOT(&distVect, &curParticle->v);
                        if (d < 0.0f) {
                            collisionState = 2;
                            cp->Contact[cp->ContactCnt].particle = i;
                            cp->Contact[cp->ContactCnt].normal = *(vec3d *) &distVect;
                            cp->ContactCnt++;
                            collide = TRUE;
                        }
                    }
                }
            }

            if (cp->NeedFrontBackTest && !collide && sphere_n) {
                vec4d distVect;
                float l;    // our name
                float d;    // our name

                V3D_SUB(&distVect, &curParticle->pos, &sphere_n->pos);
                l = FRSQRT(V3D_MAG_SQUARED(&distVect));

                // For a unit direction the cutoff is 30 degrees from straight back.
                d = V3D_DOT(&distVect, &sphere_n->dir);
                if (d * l < -0.8660254f) {
                    V3D_SCALE_ADD2(&curParticle->pos, &sphere_n->dir, d * -2.0f);
                    V3D_SET(&curParticle->v, 0.0f, 0.0f, 0.0f);
                }
            }
        }
    }
    return collisionState;
}

/*
================
ClothPhysEnv_ResolveCollisions

Makes each particle bounce away from the contact surface.
Kr scales the rebound speed and motion along the surface stays the same.
================
*/
void ClothPhysEnv_ResolveCollisions(ClothPhysEnv *cp, tParticle *system)
{
    tContact *contact;
    tParticle *particle;
    float VdotN;
    vec4d Vn;
    vec4d Vt;
    int i;

    contact = cp->Contact;
    for (i = 0; i < cp->ContactCnt; i++, contact++) {
        particle = &system[contact->particle];

        VdotN = V3D_DOT(&contact->normal, &particle->v);
        V3D_SCALE(&Vn, &contact->normal, VdotN);
        V3D_SUB(&Vt, &particle->v, &Vn);
        V3D_SCALE2(&Vn, cp->Kr);
        V3D_SUB(&particle->v, &Vt, &Vn);
    }
}

/*
================
ClothPhysEnv_Simulate

Advances the cloth by DeltaTime and resolves contacts before making the target particles current.
When paused, it still checks for collisions and swaps the two sets of particles.
================
*/
void ClothPhysEnv_Simulate(ClothPhysEnv *cp, float DeltaTime, BOOL running)
{
    float CurrentTime = 0.0f;
    float TargetTime = DeltaTime;
    tParticle *tempSys;
    int collisionState;
    float t;
    BOOL bNeedUpdateForce = TRUE;

    cp->CollisionRootFinding = FALSE;
    while (CurrentTime < DeltaTime) {
        if (running) {
            if (bNeedUpdateForce) {
                ClothPhysEnv_ComputeForces(cp, cp->CurrentSys);
                bNeedUpdateForce = FALSE;
            }

            if (cp->CollisionRootFinding) {
                ClothPhysEnv_EulerIntegrate(cp, TargetTime - CurrentTime);
            } else {
                switch (cp->IntegratorType) {
                case 0:
                    ClothPhysEnv_EulerIntegrate(cp, TargetTime - CurrentTime);
                    break;
                case 1:
                    ClothPhysEnv_MidPointIntegrate(cp, TargetTime - CurrentTime);
                    break;
                case 2:
                    ClothPhysEnv_RK4Integrate(cp, TargetTime - CurrentTime);
                    break;
                }
            }
        }

        collisionState = ClothPhysEnv_CheckForCollisions(cp, cp->TargetSys, cp->CurrentSys, &t);
        if (collisionState == 1) {
            // Retry up to the time of impact. The sphere tests never return this state.
            cp->CollisionRootFinding = TRUE;
            TargetTime = (TargetTime - CurrentTime) * t + CurrentTime;
            if (FABS(TargetTime - CurrentTime) <= 0.0000001f) {
                CurrentTime = DeltaTime;
            } else {
                continue;
            }
        } else {
            if (collisionState == 2) {
                ClothPhysEnv_ResolveCollisions(cp, cp->TargetSys);
                cp->CollisionRootFinding = FALSE;
            }

            CurrentTime = TargetTime;
            TargetTime = DeltaTime;
            bNeedUpdateForce = TRUE;
        }

        tempSys = cp->CurrentSys;
        cp->CurrentSys = cp->TargetSys;
        cp->TargetSys = tempSys;
    }
}
