// maxtcb.c -- 3ds Max ASE keyframe position and TCB rotation controllers

#include "common.h"

/*
================
FindInterpolation

Finds the two keyframes that bracket time in a key table whose entries are key_size bytes apart, storing their
pointers in pKey and nKey and the blend factor in bSkew. Sets both pointers to NULL when the table has no keys,
and sets bSkew to 1 when both point to the same time.
================
*/
void FindInterpolation(void **pKey, void **nKey, float *bSkew, int time, int num_key, COMMKey *key, int key_size)
{
    int i;
    COMMKey *prevKey = NULL;
    COMMKey *nextKey = NULL;

    *bSkew = 0.0f;

    for (i = 0; i < num_key; i++) {
        int keyTime = key->m_time;

        if (keyTime <= time || i == 0) {
            prevKey = key;
        }
        if (keyTime >= time) {
            nextKey = key;
            break;
        }
        key = (COMMKey *) ((BYTE *) key + key_size);
    }

    if (!nextKey) {
        nextKey = prevKey;
    }
    if (!prevKey) {
        *nKey = NULL;
        *pKey = NULL;
        return;
    }

    if (prevKey != nextKey) {
        DWORD prevTime = prevKey->m_time;
        DWORD nextTime = nextKey->m_time;

        *bSkew = prevTime != nextTime ? (float) (time - prevTime) / (float) (nextTime - prevTime) : 1.0f;
    } else {
        *bSkew = 1.0f;
    }
    *pKey = prevKey;
    *nKey = nextKey;
}

/*
================
AsePosController_Evaluate

Evaluates a position key controller at evalTime by linearly interpolating between the surrounding keys into pos,
or zeroing pos when there are no keys. Returns pos.
================
*/
vec4d *AsePosController_Evaluate(vec4d *pos, KeyController *key, int evalTime)
{
    float bSkew;
    void *prev;
    void *next;

    switch (key->poskey_type) {
    case 1:
        FindInterpolation(&prev, &next, &bSkew, evalTime, key->num_poskey, key->PosKey, sizeof(AseLinearPos));
        if (!prev) {
            pos->x = 0.0f;
            pos->y = 0.0f;
            pos->z = 0.0f;
            pos->w = 0.0f;
        } else {
            AseLinearPos *prevLin = prev;
            AseLinearPos *nextLin = next;

            v3d_lerp(pos, &prevLin->m_pos, &nextLin->m_pos, bSkew);
        }
        break;
    case 2:
        FindInterpolation(&prev, &next, &bSkew, evalTime, key->num_poskey, key->PosKey, sizeof(AseBezierPos));
        if (!prev) {
            pos->x = 0.0f;
            pos->y = 0.0f;
            pos->z = 0.0f;
            pos->w = 0.0f;
        } else {
            AseBezierPos *prevBez = prev;
            AseBezierPos *nextBez = next;

            v3d_lerp(pos, &prevBez->m_pos, &nextBez->m_pos, bSkew);
        }
        break;
    case 3:
        FindInterpolation(&prev, &next, &bSkew, evalTime, key->num_poskey, key->PosKey, sizeof(AseTCBPos));
        if (!prev) {
            V3D_SET(pos, 0.0f, 0.0f, 0.0f);
        } else {
            AseTCBPos *prevTCB = prev;
            AseTCBPos *nextTCB = next;

            v3d_lerp(pos, &prevTCB->m_pos, &nextTCB->m_pos, bSkew);
        }
        break;
    }
    return pos;
}

/*
================
AseRot_Ease

Applies ease-in a and ease-out b to a normalised time u and returns the adjusted blend factor
================
*/
float AseRot_Ease(float u, float a, float b)
{
    float k;
    float s;

    s = a + b;
    if (u == 0.0f || u == 1.0f) {
        return u;
    } else if (s == 0.0f) {
        return u;
    }
    if (s > 1.0f) {
        a /= s;
        b /= s;
    }
    k = 2.0f - s;
    if (u < a) {
        return (u * u) / (a * k);
    } else if (u < 1.0f - b) {
        return (2.0f * u - a) / k;
    }
    u = 1.0f - u;
    return 1.0f - (u * u) / (k * b);
}

/*
================
AseRot_ComputeHermiteBasis

Computes the four cubic Hermite basis weights for u and writes them into v
================
*/
void AseRot_ComputeHermiteBasis(float u, float *v)
{
    float u2;
    float u3;
    float a;

    u2 = u * u;
    u3 = u * u2;
    a = 2.0f * u3 - u2 * 3.0f;

    v[0] = a + 1.0f;
    v[1] = -a;
    v[2] = u - 2.0f * u2 + u3;
    v[3] = u3 - u2;
}

/*
================
Interpolate

Interpolates a rotation from p to q at ratio using tangents a and b, handling multi-revolution spans of angle
around axis by stepping in half turns. Writes the result into rot and returns rot.
================
*/
quaternion *Interpolate(quaternion *rot, float angle, vec4d *axis, quaternion *p, quaternion *a, quaternion *b, quaternion *q, float ratio)
{
    float s;
    float omega;
    float nrevs;
    quaternion q0;
    quaternion q1;
    quaternion t;

    omega = angle * 0.5f;
    nrevs = 0.0f;

    if (omega < 3.1415927f - 0.001f) {
        float t = 2.0f * ratio * (1.0f - ratio);

        quat_slerp(&q0, p, q, ratio);
        quat_slerp(&q1, a, b, ratio);
        return quat_slerp(rot, &q0, &q1, t);
    }

    while (omega > 3.1415927f - 0.001f) {
        omega -= 3.1415927f;
        nrevs += 1.0f;
    }
    if (omega < 0.0f) {
        omega = 0.0f;
    }

    s = ratio * angle / 3.1415927f;
    if (s < 1.0f) {
        V3D_COPY3(&t, axis);
        t.w = 0.0f;
        quat_multiply(&t, &t, p);
        quat_slerp(&q0, p, &t, s);
        quat_slerp(&q1, a, &t, s);
        return quat_slerp(rot, &q0, &q1, s);
    } else {
        float v = s + 1.0f - 2.0f * (nrevs + omega / 3.1415927f);

        if (v <= 0.0f) {
            while (s >= 2.0f) {
                s -= 2.0f;
            }
            V3D_COPY3(&t, axis);
            t.w = 0.0f;
            quat_multiply(&t, &t, p);
            return quat_slerp(rot, p, &t, s);
        } else {
            V3D_COPY3(&t, axis);
            t.w = 0.0f;
            quat_multiply(&t, &t, p);
            V3D_NEGATE(&t, &t);
            quat_slerp(&q0, &t, q, v);
            quat_slerp(&q1, &t, b, v);
            return quat_slerp(rot, &q0, &q1, v);
        }
    }
}

/*
================
AseRotController_Evaluate

Evaluates a rotation key controller at evalTime by slerping between the surrounding keys into rot. Writes the
identity quaternion when the controller has no keys.
================
*/
void AseRotController_Evaluate(quaternion *rot, KeyController *key, int evalTime)
{
    float bSkew;
    void *prev;
    void *next;
    quaternion aValue;
    quaternion bValue;

    switch (key->rotkey_type) {
    case 4:
        FindInterpolation(&prev, &next, &bSkew, evalTime, key->num_rotkey, key->RotKey, sizeof(AseLinearRot));
        if (!prev) {
            rot->x = rot->y = rot->z = 0.0f;
            rot->w = 1.0f;
        } else {
            quat_from_axis_angle(&aValue, &((AseLinearRot *) prev)->m_rotAxis.x);
            quat_from_axis_angle(&bValue, &((AseLinearRot *) next)->m_rotAxis.x);
            quat_slerp(rot, &aValue, &bValue, bSkew);
            quat_normalize(rot, rot);
        }
        break;
    case 5:
        FindInterpolation(&prev, &next, &bSkew, evalTime, key->num_rotkey, key->RotKey, sizeof(AseBezierRot));
        if (!prev) {
            rot->x = rot->y = rot->z = 0.0f;
            rot->w = 1.0f;
        } else {
            quat_from_axis_angle(&aValue, &((AseBezierRot *) prev)->m_rotAxis.x);
            quat_from_axis_angle(&bValue, &((AseBezierRot *) next)->m_rotAxis.x);
            quat_slerp(rot, &aValue, &bValue, bSkew);
            quat_normalize(rot, rot);
        }
        break;
    case 6:
        FindInterpolation(&prev, &next, &bSkew, evalTime, key->num_rotkey, key->RotKey, sizeof(AseTCBRot));
        if (!prev) {
            rot->x = rot->y = rot->z = 0.0f;
            rot->w = 1.0f;
        } else {
            quat_slerp(rot, &((AseTCBRot *) prev)->m_rotQuat, &((AseTCBRot *) next)->m_rotQuat, bSkew);
            quat_normalize(rot, rot);
        }
        break;
    }
}

/*
================
CompQuaternion

Builds the cumulative rotation quaternion of key k from its axis and angle, chained after the previous key kp
when kp is given. Negates k's axis and angle in place when the angle is negative.
================
*/
void CompQuaternion(AseTCBRot *kp, AseTCBRot *k)
{
    vec4d v;

    if (k->m_rotAngle < 0.0f) {
        k->m_rotAngle = -k->m_rotAngle;
        k->m_rotAxis.x = -k->m_rotAxis.x;
        k->m_rotAxis.y = -k->m_rotAxis.y;
        k->m_rotAxis.z = -k->m_rotAxis.z;
    }
    v3d_normalize2(&v, (vec4d *) &k->m_rotAxis);
    v.w = k->m_rotAngle;
    quat_from_axis_angle(&k->m_rotQuat, &v.x);
    if (kp) {
        quat_multiply(&k->m_rotQuat, &kp->m_rotQuat, &k->m_rotQuat);
    }
}

/*
================
CompTangents

Computes the incoming and outgoing TCB quaternion tangents of key k from its neighbouring keys kp and kn.
Either kp or kn may be NULL at the ends of a key array.
================
*/
void CompTangents(AseTCBRot *kp, AseTCBRot *k, AseTCBRot *kn)
{
    quaternion qm;
    quaternion qp;
    quaternion qprev;
    quaternion qnext;

    if (kp) {
        if (k->m_rotAngle > 2.0f * 3.1415927f - 0.00001f) {
            V3D_COPY(&qm, &k->m_rotAxis);
            quat_logN(&qm, &qm);
        } else {
            qprev = kp->m_rotQuat;
            if (V4D_DOT(&qprev, &k->m_rotQuat) < 0.0f) {
                qprev.x = -qprev.x;
                qprev.y = -qprev.y;
                qprev.z = -qprev.z;
                qprev.w = -qprev.w;
            }
            quat_multiply(&qm, quat_inverse(&qprev), &k->m_rotQuat);
            quat_logN(&qm, &qm);
        }
    }

    if (kn) {
        if (kn->m_rotAngle > 2.0f * 3.1415927f - 0.00001f) {
            V3D_COPY(&qp, &kn->m_rotAxis);
            quat_logN(&qp, &qp);
        } else {
            qnext = kn->m_rotQuat;
            if (V4D_DOT(&qnext, &k->m_rotQuat) < 0.0f) {
                qnext.x = -qnext.x;
                qnext.y = -qnext.y;
                qnext.z = -qnext.z;
                qnext.w = -qnext.w;
            }
            qprev = k->m_rotQuat;
            quat_multiply(&qp, quat_inverse(&qprev), &qnext);
            quat_logN(&qp, &qp);
        }
    }

    if (!kp) {
        qm = qp;
    }
    if (!kn) {
        qp = qm;
    }

    {
        float fp;
        float fn;
        float cm;

        fn = 1.0f;
        fp = 1.0f;
        cm = 1.0f - k->m_cont;
        if (kp && kn) {
            float dt;
            float c;    // our name

            dt = (float) (kn->m_time - kp->m_time) * 0.5f;
            fp = (float) (k->m_time - kp->m_time) / dt;
            fn = (float) (kn->m_time - k->m_time) / dt;

            c = FABS(k->m_cont);
            fp += c - c * fp;
            fn += c - c * fn;
        }

        {
            float tm;
            float cp;
            float bm;
            float bp;
            float tmcm;
            float tmcp;
            float ksm;
            float ksp;
            float kdm;
            float kdp;
            quaternion qa;
            quaternion qb;

            tm = (1.0f - k->m_tens) * 0.5f;
            cp = 2.0f - cm;
            bm = 1.0f - k->m_bias;
            bp = 2.0f - bm;
            tmcm = tm * cm;
            tmcp = tm * cp;

            ksm = 1.0f - tmcm * bp * fp;
            ksp = -tmcp * bm * fp;
            kdm = tmcp * bp * fn;
            kdp = tmcm * bm * fn - 1.0f;

            ksm *= 0.5f;
            ksp *= 0.5f;
            kdm *= 0.5f;
            kdp *= 0.5f;

            qa.x = kdm * qm.x + kdp * qp.x;
            qa.y = kdm * qm.y + kdp * qp.y;
            qa.z = kdm * qm.z + kdp * qp.z;
            qa.w = kdm * qm.w + kdp * qp.w;

            qb.x = ksm * qm.x + ksp * qp.x;
            qb.y = ksm * qm.y + ksp * qp.y;
            qb.z = ksm * qm.z + ksp * qp.z;
            qb.w = ksm * qm.w + ksp * qp.w;

            quat_exp(&qa, &qa);
            quat_exp(&qb, &qb);

            quat_multiply(&k->m_intan, &k->m_rotQuat, &qa);
            quat_multiply(&k->m_outtan, &k->m_rotQuat, &qb);
        }
    }
}

/*
================
AseRotController_InitTCBData

Builds the cumulative quaternions and TCB tangents for an array of n rotation keys. Does nothing when there
are fewer than two keys.
================
*/
void AseRotController_InitTCBData(int n, AseTCBRot *p)
{
    int i;

    if (n < 2) {
        return;
    }

    CompQuaternion(NULL, &p[0]);

    for (i = 1; i < n; i++) {
        CompQuaternion(&p[i - 1], &p[i]);
    }

    CompTangents(NULL, &p[0], &p[1]);
    for (i = 1; i < n - 1; i++) {
        CompTangents(&p[i - 1], &p[i], &p[i + 1]);
    }

    // BUG: after the loop i is n - 1, so this passes p[n - 3] and p[n - 2] instead of the last two keys (and reads before p when n == 2)
    CompTangents(&p[i - 2], &p[i - 1], NULL);
}

/*
================
AddAseKey

Allocates and populates an array of num_key position or rotation keys of key_type from packed 32-bit key data,
initialising TCB rotation tangents for type 6. Returns the new key array, or NULL when key_type is unknown or
allocation fails.
================
*/
void *AddAseKey(int num_key, int key_type, float *data)
{
    switch (key_type) {
    case 1:
        {
            AseLinearPos *p = Z_Alloc(num_key * sizeof(AseLinearPos));

            if (p) {
                int i;

                for (i = 0; i < num_key; i++) {
                    p[i].m_time = *(INT32 *) data;
                    V3D_COPY3(&p[i].m_pos, (vec3d *) &data[1]);
                    data += 4;
                }
            }
            return p;
        }
    case 4:
        {
            AseLinearRot *p = Z_Alloc(num_key * sizeof(AseLinearRot));

            if (p) {
                int i;

                for (i = 0; i < num_key; i++) {
                    p[i].m_time = *(INT32 *) data;
                    V3D_COPY3(&p[i].m_rotAxis, (vec3d *) &data[1]);
                    p[i].m_rotAngle = data[4];
                    data += 5;
                }
            }
            return p;
        }
    case 2:
        {
            AseBezierPos *p = Z_Alloc(num_key * sizeof(AseBezierPos));

            if (p) {
                int i;

                for (i = 0; i < num_key; i++) {
                    p[i].m_time = *(INT32 *) data;
                    V3D_SET(&p[i].m_pos, data[1], data[2], data[3]);
                    V3D_SET(&p[i].m_inTan, data[4], data[5], data[6]);
                    V3D_SET(&p[i].m_outTan, data[7], data[8], data[9]);
                    p[i].m_flags = *(INT32 *) &data[10];
                    data += 11;
                }
            }
            return p;
        }
    case 5:
        {
            AseBezierRot *p = Z_Alloc(num_key * sizeof(AseBezierRot));

            if (p) {
                int i;

                for (i = 0; i < num_key; i++) {
                    p[i].m_time = *(INT32 *) data;
                    V3D_COPY3(&p[i].m_rotAxis, (vec3d *) &data[1]);
                    p[i].m_rotAngle = data[4];
                    data += 5;
                }
            }
            return p;
        }
    case 3:
        {
            AseTCBPos *p = Z_Alloc(num_key * sizeof(AseTCBPos));

            if (p) {
                int i;

                for (i = 0; i < num_key; i++) {
                    p[i].m_time = *(INT32 *) data;
                    V3D_COPY3(&p[i].m_pos, (vec3d *) &data[1]);
                    p[i].m_tens = data[4];
                    p[i].m_cont = data[5];
                    p[i].m_bias = data[6];
                    p[i].m_easeIn = data[7];
                    p[i].m_easeOut = data[8];
                    data += 9;
                }
            }
            return p;
        }
    case 6:
        {
            AseTCBRot *p = Z_Alloc(num_key * sizeof(AseTCBRot));

            if (p) {
                int i;

                for (i = 0; i < num_key; i++) {
                    p[i].m_time = *(INT32 *) data;
                    V3D_COPY3(&p[i].m_rotAxis, (vec3d *) &data[1]);
                    p[i].m_rotAngle = data[4];
                    p[i].m_tens = data[5];
                    p[i].m_cont = data[6];
                    p[i].m_bias = data[7];
                    p[i].m_easeIn = data[8];
                    p[i].m_easeOut = data[9];
                    data += 10;
                }
                AseRotController_InitTCBData(num_key, p);
            }
            return p;
        }
    }
    return NULL;
}

/*
================
AseRotKey_create

Replaces the rotation keys of controller kp from a packed key stream whose first two words hold the key type
and count. Clears the rotation keys when data is NULL.
================
*/
void AseRotKey_create(KeyController *kp, INT32 *data)
{
    if (kp->RotKey) {
        Z_Free(kp->RotKey);
    }

    if (!data) {
        kp->num_rotkey = kp->rotkey_type = 0;
        kp->RotKey = NULL;
    } else {
        kp->num_rotkey = data[1];
        kp->rotkey_type = data[0];
        kp->RotKey = AddAseKey(kp->num_rotkey, kp->rotkey_type, (float *) &data[2]);
    }
}

/*
================
AsePosKey_create

Replaces the position keys of controller kp from a packed key stream whose first two words hold the key type
and count. Clears the position keys when data is NULL.
================
*/
void AsePosKey_create(KeyController *kp, INT32 *data)
{
    if (kp->PosKey) {
        Z_Free(kp->PosKey);
    }

    if (!data) {
        kp->num_poskey = kp->poskey_type = 0;
        kp->PosKey = NULL;
    } else {
        kp->num_poskey = data[1];
        kp->poskey_type = data[0];
        kp->PosKey = AddAseKey(kp->num_poskey, kp->poskey_type, (float *) &data[2]);
    }
}

/*
================
AseRotKey_GetLastTime

Returns the timestamp of the last rotation key in controller kp, or 0 when there are no keys or the key type is unknown
================
*/
int AseRotKey_GetLastTime(KeyController *kp)
{
    if (kp->num_rotkey) {
        switch (kp->rotkey_type) {
        case 4:
            return ((AseLinearRot *) kp->RotKey)[kp->num_rotkey - 1].m_time;
        case 5:
            return ((AseBezierRot *) kp->RotKey)[kp->num_rotkey - 1].m_time;
        case 6:
            return ((AseTCBRot *) kp->RotKey)[kp->num_rotkey - 1].m_time;
        }
    }
    return 0;
}

/*
================
AsePosKey_GetLastTime

Returns the timestamp of the last position key in controller kp, or 0 when there are no keys or the key type is unknown
================
*/
int AsePosKey_GetLastTime(KeyController *kp)
{
    if (kp->num_poskey) {
        switch (kp->poskey_type) {
        case 1:
            return ((AseLinearPos *) kp->PosKey)[kp->num_poskey - 1].m_time;
        case 2:
            return ((AseBezierPos *) kp->PosKey)[kp->num_poskey - 1].m_time;
        case 3:
            return ((AseTCBPos *) kp->PosKey)[kp->num_poskey - 1].m_time;
        }
    }
    return 0;
}
