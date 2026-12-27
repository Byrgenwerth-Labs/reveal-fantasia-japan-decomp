// camera.c -- camera position, orientation and projection

#include "common.h"

vec4d orth_axis[3] = {
    { 1.0f, 0.0f, 0.0f, 0.0f },
    { 0.0f, 1.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 1.0f, 0.0f }
};
Camera camera[4] = { { { NULL } } };

/*
================
CAM_set_viewport

Sets the screen size and centre and the vertical field of view in radians.
The aspect ratio counts each screen line twice.
================
*/
void CAM_set_viewport(Camera *cam, float fov, int w, int h, int cx, int cy)
{
    cam->fov = fov;
    cam->aspect = h * 2.0f / w;

    cam->ScreenWidth = w;
    cam->ScreenHeight = h;
    cam->ScreenCenterX = cx;
    cam->ScreenCenterY = cy;
}

/*
================
CAM_set_depth

Sets the near and far clipping distances and the range of values in the depth buffer
================
*/
void CAM_set_depth(Camera *cam, float Zn, float Zf, UINT32 Zmin, UINT32 Zmax)
{
    cam->Zn = Zn;
    cam->Zf = Zf;
    cam->Zmin = Zmin;
    cam->Zmax = Zmax;
}

/*
================
CAM_set_volume

Sets the width and height of the clipping region in screen units
================
*/
void CAM_set_volume(Camera *cam, float vw, float vh)
{
    cam->clip_vw = vw;
    cam->clip_vh = vh;
}

/*
================
CAM_init_viewport

Builds the six planes that bound the view and the matrices for projection and clipping.
Call this after changing the viewport, depth range or clipping region.
================
*/
void CAM_init_viewport(Camera *cam)
{
    float s;
    float c;
    float half_horizontal_fov;    // our name

    f_sincos(cam->fov * 0.5f, &s, &c);

    cam->frustum[1].n.x = 0.0f;
    cam->frustum[1].n.y = -c;
    cam->frustum[1].n.z = s;
    cam->frustum[1].d = -0.0000001f;

    cam->frustum[3].n.x = 0.0f;
    cam->frustum[3].n.y = c;
    cam->frustum[3].n.z = s;
    cam->frustum[3].d = -0.0000001f;

    half_horizontal_fov = f_atan(s / (cam->aspect * c));
    f_sincos(half_horizontal_fov, &s, &c);

    cam->frustum[0].n.x = -c;
    cam->frustum[0].n.y = 0.0f;
    cam->frustum[0].n.z = s;
    cam->frustum[0].d = -0.0000001f;

    cam->frustum[2].n.x = c;
    cam->frustum[2].n.y = 0.0f;
    cam->frustum[2].n.z = s;
    cam->frustum[2].d = -0.0000001f;

    cam->frustum[4].n.x = 0.0f;
    cam->frustum[4].n.y = 0.0f;
    cam->frustum[4].n.z = 1.0f;
    cam->frustum[4].d = -cam->Zn;

    cam->frustum[5].n.x = 0.0f;
    cam->frustum[5].n.y = 0.0f;
    cam->frustum[5].n.z = -1.0f;
    cam->frustum[5].d = cam->Zf;

    set_projection_matrix(&cam->m_view_screen, cam->fov, cam->aspect,
            cam->ScreenCenterX, cam->ScreenCenterY, cam->Zmin, cam->Zmax,
            cam->ScreenWidth, cam->ScreenHeight, cam->Zn, cam->Zf);
    set_view_clip_matrix(&cam->m_view_clip, cam->fov, cam->aspect, cam->Zn, cam->Zf,
            cam->clip_vw / cam->ScreenWidth, cam->clip_vh / cam->ScreenHeight);
}

/*
================
CAM_set_z

Changes the depth buffer range without moving the clipping planes
================
*/
void CAM_set_z(Camera *cam, UINT32 z_min, UINT32 z_max)
{
    cam->Zmin = z_min;
    cam->Zmax = z_max;
}

/*
================
CAM_set_zplane

Changes the near and far clipping distances without changing the depth buffer range
================
*/
void CAM_set_zplane(Camera *cam, float Zn, float Zf)
{
    cam->Zn = Zn;
    cam->Zf = Zf;
}

/*
================
CAM_reset_axis

Points the camera along the world's positive Z axis with positive Y up
================
*/
void CAM_reset_axis(Camera *cam)
{
    V3D_SET(&cam->axis[0], 1.0f, 0.0f, 0.0f);
    V3D_SET(&cam->axis[1], 0.0f, 1.0f, 0.0f);
    V3D_SET(&cam->axis[2], 0.0f, 0.0f, 1.0f);
}

/*
================
CAM_set_position

Places the camera at a point in the world without turning it
================
*/
void CAM_set_position(Camera *cam, FLOAT x, FLOAT y, FLOAT z)
{
    V3D_SET(&cam->location, x, y, z);
}

/*
================
CAM_calc_view_matrix

Fills m with the matrix that converts world coordinates to camera coordinates and returns m
================
*/
matrix *CAM_calc_view_matrix(Camera *cam, matrix *m)
{
    m->m00 = cam->axis[0].x;
    m->m01 = cam->axis[1].x;
    m->m02 = cam->axis[2].x;
    m->m03 = 0.0f;

    m->m10 = cam->axis[0].y;
    m->m11 = cam->axis[1].y;
    m->m12 = cam->axis[2].y;
    m->m13 = 0.0f;

    m->m20 = cam->axis[0].z;
    m->m21 = cam->axis[1].z;
    m->m22 = cam->axis[2].z;
    m->m23 = 0.0f;

    // The camera's own position must map to the origin.
    m->m30 = -V3D_DOT(&cam->location, &cam->axis[0]);
    m->m31 = -V3D_DOT(&cam->location, &cam->axis[1]);
    m->m32 = -V3D_DOT(&cam->location, &cam->axis[2]);
    m->m33 = 1.0f;
    return m;
}

/*
================
CAM_new_frustum

Puts the six clipping planes in world coordinates so objects can be tested against the current view
================
*/
void CAM_new_frustum(Camera *cam)
{
    int i;
    PLANE *s = cam->frustum;
    PLANE *d = cam->w_frus;

    for (i = 0; i < 6; i++, s++, d++) {
        // The normal is turned by the camera's axes, and the distance gets smaller by the new normal times the camera's position.
        __asm__ __volatile__(
                "lqc2 vf4, 0(%1)\n"
                "lqc2 vf1, 0(%2)\n"
                "lqc2 vf2, 16(%2)\n"
                "lqc2 vf3, 32(%2)\n"
                "lqc2 vf5, 0(%3)\n"
                "vmulax.xyz ACC, vf1, vf4x\n"
                "vmadday.xyz ACC, vf2, vf4y\n"
                "vmaddz.xyz vf1, vf3, vf4z\n"
                "vaddy.x vf6, vf0, vf5y\n"
                "vaddz.x vf7, vf0, vf5z\n"
                "vmove.w vf1, vf4\n"
                "vmulax.x ACC, vf5, vf1x\n"
                "vmadday.x ACC, vf6, vf1y\n"
                "vmaddz.x vf4, vf7, vf1z\n"
                "vsubx.w vf1, vf1, vf4x\n"
                "sqc2 vf1, 0(%0)"
                : : "r"(d), "r"(s), "r"(cam->axis), "r"(&cam->location));
    }
}

/*
================
CAM_rotate

Turns the camera in place about the given axis and keeps all three camera axes at unit length
================
*/
void CAM_rotate(Camera *cam, vec4d *axis, float angle)
{
    matrix mat;

    m4_from_axisangle(&mat, axis, angle);
    m4_rotate_vector_normalize(&mat, cam->axis, cam->axis, 3);
}

/*
================
CAM_move

Moves the camera forward along its line of sight, or backward for a negative speed
================
*/
void CAM_move(Camera *cam, float speed)
{
    V3D_SCALE_ADD2(&cam->location, &cam->axis[2], speed);
}

/*
================
CAM_look_at

Turns the camera in place to look along the line from the given viewpoint to pos.
If up gives no usable direction, the camera tries the world's Y and Z axes in turn.
Returns TRUE on success or FALSE with the camera unchanged if either direction is too short.
================
*/
BOOL CAM_look_at(Camera *cam, vec4d *from, vec4d *pos, vec4d *up)
{
    vec4d vz;
    vec4d vy;
    float l;
    float d;    // our name

    l = v3d_normalized_dir(&vz, from, pos);
    if (l < 0.000001f) {
        return FALSE;
    }

    d = V3D_DOT(up, &vz);
    V3D_SCALE_ADD(&vy, up, &vz, -d);

    if ((l = v3d_mag(&vy)) < 0.000001f) {
        vec4d t;

        V3D_SET(&t, 0.0f, 1.0f, 0.0f);
        V3D_SCALE_ADD(&vy, &t, &vz, -vz.y);

        if ((l = v3d_mag(&vy)) < 0.000001f) {
            V3D_SET(&t, 0.0f, 0.0f, 1.0f);
            // BUG: The Z fallback also uses vz.y, so vy need not be perpendicular to vz.
            V3D_SCALE_ADD(&vy, &t, &vz, -vz.y);

            if ((l = v3d_mag(&vy)) < 0.000001f) {
                return FALSE;
            }
        }
    }

    V3D_SCALE(&cam->axis[1], &vy, 1.0f / l);
    V3D_CROSS(&cam->axis[0], &cam->axis[1], &vz);
    V3D_COPY3(&cam->axis[2], &vz);
    cam->axis[2].w = 0.0f;
    return TRUE;
}

/*
================
clip_with_frustum

Returns zero for a point inside the view. Each set bit marks a plane the point lies outside,
starting with the low bit for the first plane. Pass at least one plane.
================
*/
int clip_with_frustum(vec4d *v, int n_frus, PLANE *pf)
{
    int code;    // our name

    // One pass for each plane: x of vf1 is the normal times the point, plus the distance. If it is negative, the plane's bit is set.
    __asm__ __volatile__(
            ".set noreorder\n"
            "lqc2 vf2, 0(%1)\n"
            "lqc2 vf1, 0(%3)\n"
            "move %0, $0\n"
            "addiu $9, $0, 1\n"
            "vaddy.x vf3, vf0, vf2y\n"
            "vaddz.x vf4, vf0, vf2z\n"
            "1:\n"
            "vmulax.x ACC, vf2, vf1x\n"
            "vmadday.x ACC, vf3, vf1y\n"
            "vmaddz.x vf1, vf4, vf1z\n"
            "vaddx.yz vf1, vf0, vf0x\n"
            "vaddw.x vf1, vf1, vf1w\n"
            "qmfc2 $8, $vf1\n"
            "addiu %2, %2, -1\n"
            "dsll32 $8, $8, 0\n"
            "lqc2 vf1, 16(%3)\n"
            "bgez $8, 2f\n"
            "addiu %3, %3, 16\n"
            "or %0, %0, $9\n"
            "2:\n"
            "bgtz %2, 1b\n"
            "sll $9, $9, 1\n"
            ".set reorder"
            : "=&r"(code)
            : "r"(v), "r"(n_frus), "r"(pf)
            : "$8", "$9");
    return code;
}

/*
================
set_projection_matrix

Builds the perspective projection around the screen centre (Cx, Cy).
The near plane maps to Zmax and the far plane to Zmin.
================
*/
void set_projection_matrix(matrix *m, FLOAT fFOV, FLOAT fAspect, FLOAT Cx, FLOAT Cy, UINT32 Zmin, UINT32 Zmax,
        INT32 ScreenWidth, INT32 ScreenHeight, FLOAT fNearPlane, FLOAT fFarPlane)
{
    FLOAT w;
    FLOAT h;
    FLOAT Cz;
    FLOAT Az;
    FLOAT Dz;

    // The original works out both values and uses them for nothing. guess: the limit
    if (FABS(fFarPlane - fNearPlane) < 0.01f) {
        // nothing under this test in the release
    }
    if (FABS(f_sin(fFOV * 0.5f)) < 0.01f) {
        // nothing under this test in the release
    }

    memset(m, 0, sizeof(matrix));

    Dz = 1.0f / (fFarPlane - fNearPlane);
    Cz = (Zmin * fFarPlane - Zmax * fNearPlane) * Dz;
    Az = fFarPlane * fNearPlane * (Zmax - Zmin) * Dz;

    h = 1.0f / f_tan(fFOV * 0.5f);
    w = fAspect * h;

    m->m00 = w * ScreenWidth * 0.5f;
    m->m11 = -h * ScreenHeight * 0.5f;
    m->m20 = Cx;
    m->m21 = Cy;
    m->m22 = Cz;
    m->m23 = 1.0f;
    m->m32 = Az;
}

/*
================
set_view_clip_matrix

Builds the matrix that takes camera coordinates into clip space.
Give the width of the clipping region in screen widths and its height in screen heights.
================
*/
void set_view_clip_matrix(matrix *m, FLOAT fFOV, FLOAT fAspect, FLOAT fNearPlane, FLOAT fFarPlane, FLOAT fVolX, FLOAT fVolY)
{
    float f;
    float t;

    memset(m, 0, sizeof(matrix));

    f = 1.0f / (fFarPlane - fNearPlane);
    t = 1.0f / f_tan(fFOV * 0.5f);
    m->m00 = fAspect * t / fVolX;
    m->m11 = t / fVolY;
    m->m22 = (fFarPlane + fNearPlane) * f;
    m->m23 = 1.0f;
    m->m32 = fFarPlane * fNearPlane * -2.0f * f;
}

/*
================
CAM_build_frusum

Builds a clipping plane through the camera and each edge of the polygon in p.
Pass the nv vertices in order and leave room for nv planes in f.
================
*/
void CAM_build_frusum(Camera *cam, int nv, vec4d *p, PLANE *f)
{
    int i;
    int j;

    for (i = 0; i < nv; i++, f++) {
        j = i + 1;
        if (j >= nv) {
            j = 0;
        }

        v3d_normal((vec4d *) f, &p[i], &cam->location, &p[j]);
        f->d = -V3D_DOT(&f->n, &cam->location);
    }
}

/*
================
CAM_get_camera

Returns a pointer to the camera numbered id, from 0 to 3
================
*/
Camera *CAM_get_camera(int id)
{
    return &camera[id];
}

/*
================
CAM_init_camera

Resets the camera to the origin with a 640 by 480 viewport and a vertical field of view of 22.5 degrees.
Call CAM_init_viewport after choosing the final screen and clipping settings.
================
*/
void CAM_init_camera(int id)
{
    Camera *cp;

    cp = &camera[id];
    memset(cp, 0, sizeof(Camera));

    cp->next_mode = cp->area = cp->next_area = -1;
    CAM_reset_axis(cp);

    CAM_set_viewport(cp, 0.3926991f, 640, 480, 320, 240);
    CAM_set_depth(cp, 0.1f, 1000.0f, 16, 0xFFFF28);
    CAM_set_volume(cp, 4000.0f, 4000.0f);
    cp->follow_tangent = 0.2679492f;    // tangent of 15 degrees
}

/*
================
CAM_init_camera_all

Resets all four cameras to their starting settings
================
*/
void CAM_init_camera_all(void)
{
    int i;

    for (i = 0; i < 4; i++) {
        CAM_init_camera(i);
    }
}
