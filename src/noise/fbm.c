// fbm.c -- fractal noise: several layers of the noise of perlin.c on top of each other, each finer and weaker than the one before

#include "common.h"

/*
================
PerlinNoise_fBm1d

The sum of octaves layers of noise at x. Each layer is lacunarity times as fine as the one before and half as strong; the first has full strength.
================
*/
float PerlinNoise_fBm1d(float x, float lacunarity, int octaves)
{
    float value;
    float f = 1.0f;
    int i;

    value = PerlinNoise_noise1d(x);

    for (i = 1; i < octaves; i++) {
        f *= 0.5f;
        x *= lacunarity;
        value += PerlinNoise_noise1d(x) * f;
    }

    return value;
}

/*
================
PerlinNoise_fBm2d

The same for a point of the plane
================
*/
float PerlinNoise_fBm2d(float x, float y, float lacunarity, int octaves)
{
    float value;
    float f = 1.0f;
    int i;

    value = PerlinNoise_noise2d(x, y);

    for (i = 1; i < octaves; i++) {
        f *= 0.5f;
        x *= lacunarity;
        y *= lacunarity;
        value += PerlinNoise_noise2d(x, y) * f;
    }

    return value;
}

/*
================
PerlinNoise_fBm3d

The same for a point in space
================
*/
float PerlinNoise_fBm3d(float x, float y, float z, float lacunarity, int octaves)
{
    float value;
    float f = 1.0f;
    int i;

    value = PerlinNoise_noise3d(x, y, z);

    for (i = 1; i < octaves; i++) {
        f *= 0.5f;
        x *= lacunarity;
        y *= lacunarity;
        z *= lacunarity;
        value += PerlinNoise_noise3d(x, y, z) * f;
    }

    return value;
}

/*
================
PerlinNoise_fBm2dV

As PerlinNoise_fBm2d(), but it moves the point *v itself away
================
*/
float PerlinNoise_fBm2dV(vec2d *v, float lacunarity, int octaves)
{
    float value;
    float f = 1.0f;
    int i;

    value = PerlinNoise_noise2d(v->x, v->y);

    for (i = 1; i < octaves; i++) {
        f *= 0.5f;
        V2D_SCALE2(v, lacunarity);
        value += PerlinNoise_noise2d(v->x, v->y) * f;
    }

    return value;
}

/*
================
PerlinNoise_fBm3dV

As PerlinNoise_fBm3d(), but it moves the point *v itself away
================
*/
float PerlinNoise_fBm3dV(vec4d *v, float lacunarity, int octaves)
{
    float value;
    float f = 1.0f;
    int i;

    value = PerlinNoise_noise3d(v->x, v->y, v->z);

    for (i = 1; i < octaves; i++) {
        f *= 0.5f;
        V3D_SCALE2(v, lacunarity);
        value += PerlinNoise_noise3d(v->x, v->y, v->z) * f;
    }

    return value;
}
