// spline.c -- Hermite, ease and Bezier basis weights and their derivatives

#include "common.h"

/*
================
Hermite

Writes the four cubic Hermite basis weights at t into h: start point, end point, start tangent and end tangent
================
*/
void Hermite(float *h, float t)
{
    float t2;
    float t3;
    float z;

    t2 = t * t;
    t3 = t * t2;
    z = 3.0f * t2 - t3 - t3;

    h[0] = 1.0f - z;
    h[1] = z;
    h[2] = t3 - t2 - t2 + t;
    h[3] = t3 - t2;
}

/*
================
Ease

Smooth S-curve from 0 to 1 as t goes from 0 to 1, starting and ending level
================
*/
float Ease(float t)
{
    return t * t * (3.0f - 2.0f * t);
}

/*
================
QuadraticBezier

Writes the three quadratic Bezier basis weights at u into B
================
*/
void QuadraticBezier(float *B, float u)
{
    float v;

    v = 1.0f - u;

    B[0] = v * v;
    B[1] = 2.0f * u * v;
    B[2] = u * u;
}

/*
================
QuadraticBezier_Derivative

Writes the derivatives of the three quadratic Bezier basis weights at u into B
================
*/
void QuadraticBezier_Derivative(float *B, float u)
{
    B[0] = -2.0f * (1.0f - u);
    B[1] = 2.0f - 4.0f * u;
    B[2] = 2.0f * u;
}

/*
================
CubicBezier

Writes the four cubic Bezier basis weights at u into B
================
*/
void CubicBezier(float *B, float u)
{
    float v;
    float v2;
    float u2;

    v = 1.0f - u;
    v2 = v * v;
    u2 = u * u;

    B[0] = v2 * v;
    B[1] = 3.0f * u * v2;
    B[2] = 3.0f * u2 * v;
    B[3] = u * u2;
}

/*
================
CubicBezier_Derivative

Writes the derivatives of the four cubic Bezier basis weights at u into D
================
*/
void CubicBezier_Derivative(float *D, float u)
{
    float v;
    float u3;

    v = 1.0f - u;
    u3 = 3.0f * u;

    D[0] = -3.0f * v * v;
    D[1] = (u3 - 1.0f) * (u3 - 3.0f);
    D[2] = u3 * (2.0f - u3);
    D[3] = u3 * u;
}
