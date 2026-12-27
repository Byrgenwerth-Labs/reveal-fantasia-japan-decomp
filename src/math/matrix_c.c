// matrix_c.c -- 4x4 matrix operations

#include "common.h"

/*
================
m4_invert

Inverts the affine matrix m into d, with translation in the last row and (0, 0, 0, 1) in the last column. d and m must not alias; returns d.
================
*/
matrix *m4_invert(matrix *d, matrix *m)
{
    float fDetInv;

    fDetInv = 1.0f / (m->m00 * (m->m11 * m->m22 - m->m12 * m->m21) - m->m01 * (m->m10 * m->m22 - m->m12 * m->m20)
            + m->m02 * (m->m10 * m->m21 - m->m11 * m->m20));

    d->m00 = fDetInv * (m->m11 * m->m22 - m->m12 * m->m21);
    d->m01 = -fDetInv * (m->m01 * m->m22 - m->m02 * m->m21);
    d->m02 = fDetInv * (m->m01 * m->m12 - m->m02 * m->m11);
    d->m03 = 0.0f;

    d->m10 = -fDetInv * (m->m10 * m->m22 - m->m12 * m->m20);
    d->m11 = fDetInv * (m->m00 * m->m22 - m->m02 * m->m20);
    d->m12 = -fDetInv * (m->m00 * m->m12 - m->m02 * m->m10);
    d->m13 = 0.0f;

    d->m20 = fDetInv * (m->m10 * m->m21 - m->m11 * m->m20);
    d->m21 = -fDetInv * (m->m00 * m->m21 - m->m01 * m->m20);
    d->m22 = fDetInv * (m->m00 * m->m11 - m->m01 * m->m10);
    d->m23 = 0.0f;

    d->m30 = -(m->m30 * d->m00 + m->m31 * d->m10 + m->m32 * d->m20);
    d->m31 = -(m->m30 * d->m01 + m->m31 * d->m11 + m->m32 * d->m21);
    d->m32 = -(m->m30 * d->m02 + m->m31 * d->m12 + m->m32 * d->m22);
    d->m33 = 1.0f;

    return d;
}

/*
================
m4_invert4x4

Inverts the affine matrix m into d, with translation in the last column and the last row copied from m. d and m must not alias; returns d.
================
*/
matrix *m4_invert4x4(matrix *d, matrix *m)
{
    float fDetInv;

    fDetInv = 1.0f / (m->m00 * (m->m11 * m->m22 - m->m12 * m->m21) - m->m01 * (m->m10 * m->m22 - m->m12 * m->m20)
            + m->m02 * (m->m10 * m->m21 - m->m11 * m->m20));

    d->m00 = fDetInv * (m->m11 * m->m22 - m->m12 * m->m21);
    d->m01 = -fDetInv * (m->m01 * m->m22 - m->m02 * m->m21);
    d->m02 = fDetInv * (m->m01 * m->m12 - m->m02 * m->m11);

    d->m10 = -fDetInv * (m->m10 * m->m22 - m->m12 * m->m20);
    d->m11 = fDetInv * (m->m00 * m->m22 - m->m02 * m->m20);
    d->m12 = -fDetInv * (m->m00 * m->m12 - m->m02 * m->m10);

    d->m20 = fDetInv * (m->m10 * m->m21 - m->m11 * m->m20);
    d->m21 = -fDetInv * (m->m00 * m->m21 - m->m01 * m->m20);
    d->m22 = fDetInv * (m->m00 * m->m11 - m->m01 * m->m10);

    d->m03 = -(d->m00 * m->m03 + d->m01 * m->m13 + d->m02 * m->m23);
    d->m13 = -(d->m10 * m->m03 + d->m11 * m->m13 + d->m12 * m->m23);
    d->m23 = -(d->m20 * m->m03 + d->m21 * m->m13 + d->m22 * m->m23);

    d->m30 = m->m30;
    d->m31 = m->m31;
    d->m32 = m->m32;
    d->m33 = m->m33;

    return d;
}

/*
================
m4_from_axisangle

Writes into m a rotation matrix around the unit axis v by angle radians, and returns m
================
*/
matrix *m4_from_axisangle(matrix *m, vec4d *v, float angle)
{
    float c;
    float s;
    float d;
    float xy;
    float yz;
    float zx;
    float xs;
    float ys;
    float zs;

    f_sincos(angle, &s, &c);

    d = 1.0f - c;
    xy = v->x * v->y * d;
    yz = v->y * v->z * d;
    zx = v->z * v->x * d;
    xs = v->x * s;
    ys = v->y * s;
    zs = v->z * s;

    m->m00 = v->x * v->x * d + c;
    m->m01 = xy + zs;
    m->m02 = zx - ys;

    m->m10 = xy - zs;
    m->m11 = v->y * v->y * d + c;
    m->m12 = yz + xs;

    m->m20 = zx + ys;
    m->m21 = yz - xs;
    m->m22 = v->z * v->z * d + c;

    m->m03 = m->m13 = m->m23 = m->m30 = m->m31 = m->m32 = 0.0f;
    m->m33 = 1.0f;
    return m;
}

/*
================
m4_rotation_matrix_YXZ

Writes into mp a rotation matrix applying head (Y), pitch (X), and bank (Z) in that order, and returns mp
================
*/
matrix *m4_rotation_matrix_YXZ(matrix *mp, float pitch, float head, float bank)
{
    float cp;
    float sp;
    float ch;
    float sh;
    float cb;
    float sb;
    float shsb;
    float chcb;
    float shcb;
    float chsb;

    f_sincos(pitch, &sp, &cp);
    f_sincos(head, &sh, &ch);
    f_sincos(bank, &sb, &cb);

    shsb = sh * sb;
    chcb = ch * cb;
    shcb = sh * cb;
    chsb = ch * sb;

    mp->m00 = chcb - sp * shsb;
    mp->m01 = chsb + sp * shcb;
    mp->m02 = -cp * sh;

    mp->m10 = -cp * sb;
    mp->m11 = cp * cb;
    mp->m12 = sp;

    mp->m20 = shcb + sp * chsb;
    mp->m21 = shsb - sp * chcb;
    mp->m22 = cp * ch;

    mp->m03 = mp->m13 = mp->m23 = mp->m30 = mp->m31 = mp->m32 = 0.0f;
    mp->m33 = 1.0f;

    return mp;
}

/*
================
m4_rotation_matrix_ZXY

Writes into mp a rotation matrix applying bank (Z), pitch (X), and head (Y) in that order, and returns mp
================
*/
matrix *m4_rotation_matrix_ZXY(matrix *mp, float pitch, float head, float bank)
{
    float cp;
    float sp;
    float ch;
    float sh;
    float cb;
    float sb;
    float shsb;
    float chcb;
    float shcb;
    float chsb;

    f_sincos(pitch, &sp, &cp);
    f_sincos(head, &sh, &ch);
    f_sincos(bank, &sb, &cb);

    shsb = sh * sb;
    chcb = ch * cb;
    shcb = sh * cb;
    chsb = ch * sb;

    mp->m00 = chcb + sp * shsb;
    mp->m10 = -chsb + sp * shcb;
    mp->m20 = cp * sh;

    mp->m01 = cp * sb;
    mp->m11 = cp * cb;
    mp->m21 = -sp;

    mp->m02 = -shcb + sp * chsb;
    mp->m12 = shsb + sp * chcb;
    mp->m22 = cp * ch;

    mp->m03 = mp->m13 = mp->m23 = mp->m30 = mp->m31 = mp->m32 = 0.0f;
    mp->m33 = 1.0f;

    return mp;
}

/*
================
m4_rotation_matrix_X

Writes into mp a rotation matrix around the X axis by angle radians, and returns mp
================
*/
matrix *m4_rotation_matrix_X(matrix *mp, float angle)
{
    float s;
    float c;

    m4_set_identity(mp);
    f_sincos(angle, &s, &c);
    mp->m11 = c;
    mp->m12 = s;
    mp->m21 = -s;
    mp->m22 = c;
    return mp;
}

/*
================
m4_rotation_matrix_Y

Writes into mp a rotation matrix around the Y axis by angle radians, and returns mp
================
*/
matrix *m4_rotation_matrix_Y(matrix *mp, float angle)
{
    float s;
    float c;

    m4_set_identity(mp);
    f_sincos(angle, &s, &c);
    mp->m00 = c;
    mp->m02 = -s;
    mp->m20 = s;
    mp->m22 = c;
    return mp;
}

/*
================
m4_rotation_matrix_Z

Writes into mp a rotation matrix around the Z axis by angle radians, and returns mp
================
*/
matrix *m4_rotation_matrix_Z(matrix *mp, float angle)
{
    float s;
    float c;

    m4_set_identity(mp);
    f_sincos(angle, &s, &c);
    mp->m00 = c;
    mp->m01 = s;
    mp->m10 = -s;
    mp->m11 = c;
    return mp;
}

/*
================
m4_rotation_matrix_XY

Writes into mp a rotation matrix rotating around the X axis by angle_x radians and then the Y axis by angle_y radians, and returns mp
================
*/
matrix *m4_rotation_matrix_XY(matrix *mp, float angle_x, float angle_y)
{
    float sx;
    float cx;
    float sy;
    float cy;

    m4_set_identity(mp);
    f_sincos(angle_x, &sx, &cx);
    f_sincos(angle_y, &sy, &cy);

    mp->m00 = cy;
    mp->m02 = -sy;

    mp->m10 = sx * sy;
    mp->m11 = cx;
    mp->m12 = sx * cy;

    mp->m20 = cx * sy;
    mp->m21 = -sx;
    mp->m22 = cx * cy;

    return mp;
}

/*
================
m4_look_at

Builds into mp a view matrix positioned at from looking toward at, using up as the reference up direction.
Falls back to the Y and then Z axis if the projected up vector is degenerate; returns TRUE on success or FALSE if no valid basis can be formed.
================
*/
BOOL m4_look_at(matrix *mp, vec4d *from, vec4d *at, vec4d *up)
{
    vec4d v;
    vec4d u;
    vec4d r;
    float l;
    float d;    // our name

    l = v3d_normalized_dir(&v, from, at);
    if (l < 0.0000001f) {
        return FALSE;
    }

    d = V3D_DOT(up, &v);
    V3D_SCALE_ADD(&u, up, &v, -d);

    if ((l = v3d_mag(&u)) < 0.0000001f) {
        vec4d t;

        V3D_SET(&t, 0.0f, 1.0f, 0.0f);
        V3D_SCALE_ADD(&u, &t, &v, -v.y);

        if ((l = v3d_mag(&u)) < 0.0000001f) {
            V3D_SET(&t, 0.0f, 0.0f, 1.0f);
            V3D_SCALE_ADD(&u, &t, &v, -v.y);    // BUG: projects onto v.y instead of v.z

            if ((l = v3d_mag(&u)) < 0.0000001f) {
                return FALSE;
            }
        }
    }

    V3D_SCALE2(&u, 1.0f / l);
    V3D_CROSS(&r, &u, &v);

    mp->m00 = r.x;
    mp->m10 = r.y;
    mp->m20 = r.z;

    mp->m01 = u.x;
    mp->m11 = u.y;
    mp->m21 = u.z;

    mp->m02 = v.x;
    mp->m12 = v.y;
    mp->m22 = v.z;

    mp->m03 = mp->m13 = mp->m23 = 0.0f;
    mp->m33 = 1.0f;

    mp->m30 = -V3D_DOT(from, &r);
    mp->m31 = -V3D_DOT(from, &u);
    mp->m32 = -V3D_DOT(from, &v);

    return TRUE;
}

/*
================
axis_look_at

Builds an orthonormal right, up, and forward basis into axis[0..2] looking from the point from toward at, using up as the reference up direction.
Falls back to the Y and then Z axis if the projected up vector is degenerate; returns TRUE on success or FALSE if no valid basis can be formed.
================
*/
BOOL axis_look_at(vec4d *axis, vec4d *from, vec4d *at, vec4d *up)
{
    vec4d v;
    vec4d u;
    float l;
    float d;    // our name

    l = v3d_normalized_dir(&v, from, at);
    if (l < 0.0000001f) {
        return FALSE;
    }

    d = V3D_DOT(up, &v);
    V3D_SCALE_ADD(&u, up, &v, -d);

    if ((l = v3d_mag(&u)) < 0.0000001f) {
        vec4d t;

        V3D_SET(&t, 0.0f, 1.0f, 0.0f);
        V3D_SCALE_ADD(&u, &t, &v, -v.y);

        if ((l = v3d_mag(&u)) < 0.0000001f) {
            V3D_SET(&t, 0.0f, 0.0f, 1.0f);
            V3D_SCALE_ADD(&u, &t, &v, -v.y);    // BUG: projects onto v.y instead of v.z

            if ((l = v3d_mag(&u)) < 0.0000001f) {
                return FALSE;
            }
        }
    }

    V3D_SCALE(&axis[1], &u, 1.0f / l);
    V3D_CROSS(&axis[0], &axis[1], &v);
    V3D_SET(&axis[2], v.x, v.y, v.z);

    return TRUE;
}

/*
================
m4_from_to

Writes into m a rotation matrix that maps the unit column vector from onto to, and returns m.
Sets the full 4x4 matrix to identity when the vectors are nearly aligned, and otherwise writes only the upper 3x3 rotation.
================
*/
matrix *m4_from_to(matrix *m, vec4d *from, vec4d *to)
{
    vec4d v;
    float e;    // our name
    float h;

    V3D_CROSS(&v, from, to);
    e = V3D_DOT(from, to);

    if (e > 0.9999999f) {
        m4_set_identity(m);
        return m;
    } else if (e < -0.9999999f) {
        vec4d up;
        vec4d left;
        float fxx;
        float fyy;
        float fzz;
        float fxy;
        float fxz;
        float fyz;
        float uxx;
        float uyy;
        float uzz;
        float uxy;
        float uxz;
        float uyz;
        float lxx;
        float lyy;
        float lzz;
        float lxy;
        float lxz;
        float lyz;

        V3D_SET(&left, 0.0f, from->z, -from->y);
        if (V3D_DOT(&left, &left) < 0.0000001f) {
            V3D_SET(&left, -from->z, 0.0f, from->x);
        }

        v3d_normalize(&left);
        V3D_CROSS(&up, &left, from);

        fxx = -from->x * from->x;
        fyy = -from->y * from->y;
        fzz = -from->z * from->z;
        fxy = -from->x * from->y;
        fxz = -from->x * from->z;
        fyz = -from->y * from->z;

        uxx = up.x * up.x;
        uyy = up.y * up.y;
        uzz = up.z * up.z;
        uxy = up.x * up.y;
        uxz = up.x * up.z;
        uyz = up.y * up.z;

        lxx = -left.x * left.x;
        lyy = -left.y * left.y;
        lzz = -left.z * left.z;
        lxy = -left.x * left.y;
        lxz = -left.x * left.z;
        lyz = -left.y * left.z;

        m->m00 = fxx + uxx + lxx;
        m->m01 = fxy + uxy + lxy;
        m->m02 = fxz + uxz + lxz;

        m->m10 = m->m01;
        m->m11 = fyy + uyy + lyy;
        m->m12 = fyz + uyz + lyz;

        m->m20 = m->m02;
        m->m21 = m->m12;
        m->m22 = fzz + uzz + lzz;
    } else {
        float hvx;
        float hvz;
        float hvxy;
        float hvxz;
        float hvyz;

        h = (1.0f - e) / V3D_DOT(&v, &v);
        hvx = h * v.x;
        hvz = h * v.z;
        hvxy = hvx * v.y;
        hvxz = hvx * v.z;
        hvyz = hvz * v.y;

        m->m00 = e + hvx * v.x;
        m->m01 = hvxy - v.z;
        m->m02 = hvxz + v.y;

        m->m10 = hvxy + v.z;
        m->m11 = e + h * v.y * v.y;
        m->m12 = hvyz - v.x;

        m->m20 = hvxz - v.y;
        m->m21 = hvyz + v.x;
        m->m22 = e + hvz * v.z;
    }

    return m;
}
