// fog.c -- a ball of fog somewhere in the world, drawn with the fog of the graphics hardware

#include "common.h"

/*
================
FOG_create

Returns NULL if there is no memory.
================
*/
FOG *FOG_create(void)
{
    FOG *p = Z_Alloc(sizeof(FOG));

    if (p) {
        memset(p, 0, sizeof(FOG));
        p->noiseHandle = -1;
    }
    return p;
}

/*
================
FOG_close
================
*/
void FOG_close(FOG *fp)
{
    Z_Free(fp);
}

/*
================
FOG_reset

Switches the fog off and frees its picture, if it has one
================
*/
void FOG_reset(FOG *fp)
{
    if (fp->pData) {
        Z_Free(fp->pData);
    }
    memset(fp, 0, sizeof(FOG));
    fp->noiseHandle = -1;
}

/*
================
FOG_set_attribute

Puts the ball of fog at pos. ReferenceDistance is how far the camera looks into it when it stands inside the ball itself. VolumeRadius mustn't be 0.
================
*/
void FOG_set_attribute(FOG *fp, vec4d *pos, DWORD col, float VolumeRadius, float ReferenceDistance)
{
    fp->Pos = *pos;
    fp->Color = col;

    fp->VolumeRadius = VolumeRadius;
    fp->VolumeRadiusSquared = VolumeRadius * VolumeRadius;
    fp->OneOverRadius = 1.0f / VolumeRadius;
    fp->ReferenceDistance = ReferenceDistance;
}

/*
================
FOG_set_volume_radius
================
*/
void FOG_set_volume_radius(FOG *fp, float radius)
{
    fp->VolumeRadius = radius;
    fp->VolumeRadiusSquared = radius * radius;
    fp->OneOverRadius = 1.0f / radius;
}

/*
================
FOG_update

Works out where the fog of the whole picture begins and ends, from the way that the camera looks through the ball. The fog is thickest at the ball's
centre and thins out evenly to its surface.
================
*/
void FOG_update(WORLD *wp, FOG *fp)
{
    float start_density;
    float end_density;
    float start_z;
    float end_z;

    if (fp->VolumeRadius > 0.0f) {
        Camera *cam = wp->active_camera;
        vec4d a;
        vec4d b;
        float t;

        end_density = start_z = end_z = 0.0f;

        a = cam->axis[2];

        t = v3d_dist(&cam->location, &fp->Pos);
        if (t >= fp->VolumeRadius) {
            // The camera is outside: where does its line of sight enter the ball?
            float A;    // our name
            float B;
            float C;

            start_density = 0.0f;
            V3D_SUB(&b, &cam->location, &fp->Pos);

            A = V3D_MAG_SQUARED(&a);
            B = V3D_DOT(&a, &b) * 2.0f;

            C = V3D_MAG_SQUARED(&b) - fp->VolumeRadiusSquared;

            t = B * B - 4.0f * A * C;
            if (t >= 0.0f) {
                t = (-B - FSQRT(t)) / (2.0f * A);
                if (t > 0.0f) {
                    start_z = t;

                    // The point of the line that is nearest to the centre
                    t = -V3D_DOT(&a, &b);
                    V3D_SCALE2(&a, t);
                    V3D_ADD2(&a, &b);
                    t = v3d_mag(&a);
                    end_density = 1.0f - t * fp->OneOverRadius;

                    end_z = start_z + FRSQRT(end_density) * fp->VolumeRadius;
                }
            }
        } else {
            vec4d v;

            V3D_SCALE_ADD(&v, &cam->location, &a, fp->ReferenceDistance);
            t = v3d_dist(&v, &fp->Pos);
            start_density = 1.0f - t * fp->OneOverRadius;

            V3D_SUB(&b, &fp->Pos, &cam->location);
            t = V3D_DOT(&a, &b);
            if (t > 0.0f) {
                V3D_SCALE2(&a, t);
                end_density = 1.0f - v3d_dist(&a, &b) * fp->OneOverRadius;

                if (end_density <= start_density || t < fp->ReferenceDistance) {
                    if (start_density < end_density) {
                        start_density = end_density * 1.01f;
                    } else {
                        end_density = start_density * 1.01f;
                    }
                }
                end_z = (t - fp->ReferenceDistance) / (end_density - start_density);
                start_z = fp->ReferenceDistance - (t - fp->ReferenceDistance) * start_density / (end_density - start_density);
            } else {
                end_density = start_density;
                if (end_density > 0.0f) {
                    start_density = 1.0f - v3d_mag(&b) * fp->OneOverRadius;
                    if (end_density <= start_density) {
                        end_density = start_density * 1.01f;
                    }
                    end_z = fp->ReferenceDistance / (end_density - start_density);
                    start_z = -fp->ReferenceDistance * start_density / (end_density - start_density);
                } else {
                    start_density = 1.0f - v3d_mag(&b) * fp->OneOverRadius;
                    end_z = fp->ReferenceDistance / start_density;
                }
            }
        }

        fp->FogNearZ = start_z;
        fp->FogFarZ = end_z;
        fp->NearDensity = start_density;
        fp->FarDensity = end_density;
    }

    if (fp->noiseHandle != -1) {
        fp->cycle += wp->fTime;
    }
}

/*
================
FOG_set

Tells the drawing about the fog that FOG_update() has worked out, or switches it off
================
*/
void FOG_set(WORLD *wp, FOG *fp)
{
    if (fp->VolumeRadius > 0.0f && fp->FarDensity > 0.0f) {
        RenderEngine_set_state(RS_FOGSTART, *(DWORD *) &fp->FogNearZ);
        RenderEngine_set_state(RS_FOGEND, *(DWORD *) &fp->FogFarZ);
        RenderEngine_set_state(RS_FOGCOLOR, fp->Color);
        RenderEngine_set_state(RS_FOGENABLE, TRUE);
    } else {
        RenderEngine_set_state(RS_FOGENABLE, FALSE);
    }
}

/*
================
FOG_add_noise

Does nothing
================
*/
void FOG_add_noise(WORLD *wp, FOG *fp, float xScale, float yScale, float zScale)
{
}

// Where the dots of a row stand in the memory of the graphics hardware, for the first and the second half of a block of eight rows
BYTE PSMT8_PSMCT32[] = {
    0, 4, 8, 12, 16, 20, 24, 28, 2, 6, 10, 14, 18, 22, 26, 30, 17, 21, 25, 29, 1, 5, 9, 13, 19, 23, 27, 31, 3, 7, 11, 15,
    16, 20, 24, 28, 0, 4, 8, 12, 18, 22, 26, 30, 2, 6, 10, 14, 1, 5, 9, 13, 17, 21, 25, 29, 3, 7, 11, 15, 19, 23, 27, 31
};

/*
================
FOG_update_noise

Fills the fog's picture of 64 x 64 dots with noise that changes with the time. Nothing calls it, and nothing gives the fog a picture.
================
*/
void FOG_update_noise(FOG *fp)
{
    int x;
    int y;
    int t;
    vec4d v;
    float dx;
    float dy;
    BYTE *data;
    int w32;

    v.z = fp->cycle * 1000.0f / fp->noiseScale.z;

    dx = fp->noiseScale.x / 64.0f;
    dy = fp->noiseScale.y / 64.0f;

    data = (BYTE *) fp->pData + (sizeof(PS2BMPHEADER) + ((PS2BMPHEADER *) fp->pData)->palsize);
    w32 = ((PS2BMPHEADER *) fp->pData)->width32;

    v.y = 0.0f;
    for (y = 0; y < 64; y++) {
        BYTE *q;
        BYTE *xlat = PSMT8_PSMCT32;

        q = data + (y >> 2) * w32 * 8;
        if (y & 1) {
            q += w32 * 4;
        }
        if (y & 2) {
            xlat += 16;
        }
        if (y & 4) {
            xlat += 32;
        }

        v.x = 0.0f;
        for (x = 0; x < 64; x++) {
            int offs = (x & ~0xF) * 2;

            v.x = x * fp->noiseScale.x / 64.0f;
            v.y = y * fp->noiseScale.y / 64.0f;

            t = (int) (PerlinNoise_fBm3dV(&v, 2.0f, 5) * 128.0f) + 128;
            if (t < 0) {
                t = 0;
            } else if (t > 255) {
                t = 255;
            }
            q[offs + xlat[x & 0xF]] = t;
            v.x += dx;
        }
        v.y += dy;
    }
}
