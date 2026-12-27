// quat.c -- quaternion conversions, multiplication and spherical interpolation

#include "common.h"

/*
================
quat_from_axis_angle

Builds a rotation quaternion in d from an axis in axisAngle[0..2] and an angle in radians in axisAngle[3]. Returns d.
================
*/
quaternion *quat_from_axis_angle(quaternion *d, float *axisAngle)
{
    float s;
    float c;

    f_sincos(axisAngle[3] * 0.5f, &s, &c);
    d->x = s * axisAngle[0];
    d->y = s * axisAngle[1];
    d->z = s * axisAngle[2];
    d->w = c;
    return d;
}

/*
================
quat_to_axis_angle

Extracts the rotation axis into axisAngle[0..2] and the angle in radians into axisAngle[3] from quat. Sets the axis to zero when the rotation
angle is near zero, and returns axisAngle.
================
*/
float *quat_to_axis_angle(float *axisAngle, quaternion *quat)
{
    float s;
    float theta;

    theta = f_acos(quat->w);
    s = f_sin(theta);
    if (FABS(s) < 0.0000001f) {
        s = 0.0f;
    } else {
        s = 1.0f / s;
    }
    axisAngle[0] = quat->x * s;
    axisAngle[1] = quat->y * s;
    axisAngle[2] = quat->z * s;
    axisAngle[3] = theta * 2.0f;
    return axisAngle;
}

/*
================
quat_from_euler

Builds a rotation quaternion in d from the half-angles in r[0..2] (pitch, heading and bank). Returns d.
================
*/
quaternion *quat_from_euler(quaternion *d, float *r)
{
    float sp;
    float cp;
    float sh;
    float ch;
    float sb;
    float cb;

    f_sincos(r[0], &sp, &cp);
    f_sincos(r[1], &sh, &ch);
    f_sincos(r[2], &sb, &cb);
    d->x = sb * cp * ch - cb * sp * sh;
    d->y = cb * sp * ch + sb * cp * sh;
    d->z = cb * cp * sh - sb * sp * ch;
    d->w = cb * cp * ch + sb * sp * sh;
    return d;
}

/*
================
quat_to_matrix

Converts the rotation quaternion s into a 4x4 rotation matrix in d. Returns d.
================
*/
matrix *quat_to_matrix(matrix *d, quaternion *s)
{
    float xx;
    float yy;
    float zz;
    float xy;
    float yz;
    float zx;
    float wx;
    float wy;
    float wz;

    xx = s->x * s->x;
    yy = s->y * s->y;
    zz = s->z * s->z;
    xy = s->x * s->y;
    yz = s->y * s->z;
    zx = s->z * s->x;
    wx = s->w * s->x;
    wy = s->w * s->y;
    wz = s->w * s->z;

    d->m00 = 1.0f - 2.0f * (yy + zz);
    d->m01 = 2.0f * (xy + wz);
    d->m02 = 2.0f * (zx - wy);

    d->m10 = 2.0f * (xy - wz);
    d->m11 = 1.0f - 2.0f * (xx + zz);
    d->m12 = 2.0f * (yz + wx);

    d->m20 = 2.0f * (zx + wy);
    d->m21 = 2.0f * (yz - wx);
    d->m22 = 1.0f - 2.0f * (xx + yy);

    d->m03 = d->m13 = d->m23 = 0.0f;
    d->m30 = d->m31 = d->m32 = 0.0f;
    d->m33 = 1.0f;
    return d;
}

static BYTE i_next[3] = { 1, 2, 0 };

/*
================
quat_from_matrix

Converts the rotation matrix m into a quaternion in q. Returns q.
================
*/
quaternion *quat_from_matrix(quaternion *q, matrix *m)
{
    float s;

    if (m->m00 + m->m11 + m->m22 > 0.0f) {
        float t = m->m00 + m->m11 + m->m22 + m->m33;

        s = FRSQRT(t) * 0.5f;
        q->x = (m->m12 - m->m21) * s;
        q->y = (m->m20 - m->m02) * s;
        q->z = (m->m01 - m->m10) * s;
        q->w = s * t;
    } else {
        int i = 0;
        int j;
        int k;
        float t[4];

        if (m->m11 > m->m00) {
            i = 1;
        }
        if (m->m22 > ((float *) m)[i * 4 + i]) {
            i = 2;
        }
        j = i_next[i];
        k = i_next[j];

        s = FSQRT(((float *) m)[i * 4 + i] - (((float *) m)[j * 4 + j] + ((float *) m)[k * 4 + k]) + 1.0f);
        t[i] = s * 0.5f;
        if (s != 0.0f) {
            s = 0.5f / s;
        }
        t[3] = (((float *) m)[j * 4 + k] - ((float *) m)[k * 4 + j]) * s;
        t[j] = (((float *) m)[i * 4 + j] + ((float *) m)[j * 4 + i]) * s;
        t[k] = (((float *) m)[i * 4 + k] + ((float *) m)[k * 4 + i]) * s;
        q->x = t[0];
        q->y = t[1];
        q->z = t[2];
        q->w = t[3];
    }
    return q;
}

/*
================
quat_from_orientation

Converts three orientation basis vectors in axis[0..2] into a rotation quaternion in q. Returns q.
================
*/
quaternion *quat_from_orientation(quaternion *q, vec4d *axis)
{
    matrix m;

    m.m00 = axis[0].x;
    m.m01 = axis[0].y;
    m.m02 = axis[0].z;
    m.m03 = 0.0f;
    m.m10 = axis[1].x;
    m.m11 = axis[1].y;
    m.m12 = axis[1].z;
    m.m13 = 0.0f;
    m.m20 = axis[2].x;
    m.m21 = axis[2].y;
    m.m22 = axis[2].z;
    m.m23 = 0.0f;
    m.m30 = 0.0f;
    m.m31 = 0.0f;
    m.m32 = 0.0f;
    m.m33 = 1.0f;
    return quat_from_matrix(q, &m);
}

/*
================
quat_multiply

Multiplies quaternions a and b into q; safe when q aliases a or b. Returns q.
================
*/
quaternion *quat_multiply(quaternion *q, quaternion *a, quaternion *b)
{
    quaternion c;

    c.x = a->x * b->w + a->w * b->x + a->y * b->z - a->z * b->y;
    c.y = a->y * b->w + a->w * b->y + a->z * b->x - a->x * b->z;
    c.z = a->z * b->w + a->w * b->z + a->x * b->y - a->y * b->x;
    c.w = a->w * b->w - a->x * b->x - a->y * b->y - a->z * b->z;
    *q = c;
    return q;
}

/*
================
quat_slerp

Spherically interpolates between unit quaternions a and b by alpha into q, taking the shorter arc and falling back to linear interpolation when
they are nearly aligned. Returns q.
================
*/
quaternion *quat_slerp(quaternion *q, quaternion *a, quaternion *b, float alpha)
{
    float c;
    float beta;
    int neg;

    c = a->x * b->x + a->y * b->y + a->z * b->z + a->w * b->w;
    neg = 0;
    if (c < 0.0f) {
        c = -c;
        neg = 1;
    }
    beta = 1.0f - alpha;
    if (1.0f - c > 0.001f) {
        float t;
        float theta;

        theta = f_acos(c);
        t = 1.0f / f_sin(theta);
        beta = f_sin(theta * beta) * t;
        alpha = f_sin(theta * alpha) * t;
    }
    if (neg) {
        alpha = -alpha;
    }
    q->x = beta * a->x + alpha * b->x;
    q->y = beta * a->y + alpha * b->y;
    q->z = beta * a->z + alpha * b->z;
    q->w = beta * a->w + alpha * b->w;
    return q;
}

/*
================
quat_mag

Returns the length of quaternion q
================
*/
float quat_mag(quaternion *q)
{
    return FSQRT(V4D_MAG_SQUARED(q));
}

/*
================
quat_normalize

Stores the unit-length copy of quaternion s in d, or the identity quaternion (0, 0, 0, 1) if s has zero length. Returns d.
================
*/
quaternion *quat_normalize(quaternion *d, quaternion *s)
{
    float len;

    len = FSQRT(s->x * s->x + s->y * s->y + s->z * s->z + s->w * s->w);
    if (len == 0.0f) {
        d->w = 1.0f;
        d->y = d->z = d->x = 0.0f;
    } else {
        float rcp = 1.0f / len;

        d->x = s->x * rcp;
        d->y = s->y * rcp;
        d->z = s->z * rcp;
        d->w = s->w * rcp;
    }
    return d;
}

/*
================
quat_inverse

Inverts quaternion q in place, avoiding division by zero when q has zero length. Returns q.
================
*/
quaternion *quat_inverse(quaternion *q)
{
    float norminv;
    float len;

    len = q->x * q->x + q->y * q->y + q->z * q->z + q->w * q->w;
    if (len == 0.0f) {
        len = 1.0f;
    }
    norminv = -1.0f / len;
    q->x *= norminv;
    q->y *= norminv;
    q->z *= norminv;
    q->w *= -norminv;
    return q;
}

/*
================
quat_logN

Computes the natural logarithm of unit quaternion a into pure quaternion q (with w = 0). Returns q.
================
*/
quaternion *quat_logN(quaternion *q, quaternion *a)
{
    float scale;
    float theta;

    scale = FSQRT(a->x * a->x + a->y * a->y + a->z * a->z);
    theta = f_atan2(scale, a->w);
    if (scale > 0.0f) {
        scale = theta / scale;
    }
    q->x = a->x * scale;
    q->y = a->y * scale;
    q->z = a->z * scale;
    q->w = 0.0f;
    return q;
}

/*
================
quat_exp

Computes the exponential of pure quaternion a (using its x, y and z components) into unit quaternion q. Returns q.
================
*/
quaternion *quat_exp(quaternion *q, quaternion *a)
{
    float theta;
    float scale;

    theta = FSQRT(a->x * a->x + a->y * a->y + a->z * a->z);
    if (theta > 0.000001f) {
        scale = f_sin(theta) / theta;
    } else {
        scale = 1.0f;
    }
    q->x = a->x * scale;
    q->y = a->y * scale;
    q->z = a->z * scale;
    q->w = f_cos(theta);
    return q;
}
