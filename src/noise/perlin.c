// perlin.c -- Perlin's noise in one, two and three dimensions: random numbers that change smoothly from place to place

#include "common.h"

WORD permutationTable[257] = { 0 };
vec4d gradientTable4d[257] = { { 0.0f } };
vec2d gradientTable2d[257] = { { 0.0f } };

/*
================
randNoiseFloat

A random number from -1 to 1
================
*/
float randNoiseFloat(void)
{
    return MT_randf() * 2.0f - 1.0f;
}

/*
================
PerlinNoise_generateLookupTables

Fills the tables: 256 random directions, and the numbers from 0 to 255 in a random order. The first entry of each table stands once more behind
its last one, so that the
functions below can always look at two neighbours.
================
*/
void PerlinNoise_generateLookupTables(void)
{
    INT32 i;
    INT32 j;
    WORD *p = permutationTable;
    vec2d *v2 = gradientTable2d;
    vec4d *v4 = gradientTable4d;

    for (i = 0; i < 256; i++) {
        *p++ = i;

        v2->x = randNoiseFloat();
        v2->y = randNoiseFloat();
        v2d_normalize(v2);
        v2++;

        v4->x = randNoiseFloat();
        v4->y = randNoiseFloat();
        v4->z = randNoiseFloat();
        v3d_normalize(v4);
        v4->w = randNoiseFloat();
        v4++;
    }

    p = permutationTable;
    for (i = 0; i < 256; i++) {
        WORD t;    // our name

        j = MT_rand() & 0xFF;
        t = p[i];
        p[i] = p[j];
        p[j] = t;
    }

    permutationTable[256] = permutationTable[0];
    gradientTable2d[256] = gradientTable2d[0];
    gradientTable4d[256] = gradientTable4d[0];
}

/*
================
PerlinNoise_init

Must be called before the noise is used. The same rSeed always gives the same noise.
================
*/
void PerlinNoise_init(UINT32 rSeed)
{
    MT_seed(rSeed);
    PerlinNoise_generateLookupTables();
}

/*
================
PerlinNoise_noise1d

The noise at x: 0 at every whole number, and smooth in between
================
*/
float PerlinNoise_noise1d(float x)
{
    float t;

    __asm__ __volatile__(
            "li.s $f0, 4096.0\n"                    // so that a negative x is rounded down, too
            "li.s $f1, 1.0\n"
            "add.s $f0, $f0, %1\n"
            "sub.s $f1, $f0, $f1\n"
            "cvt.w.s $f2, $f0\n"
            "mfc1 $2, $f2\n"
            "cvt.s.w $f2, $f2\n"                    // the whole number below x
            "andi $2, $2, 0xFF\n"                   // ... and its place in the table
            "sub.s $f0, $f0, $f2\n"                 // how far x is from it
            "sub.s $f1, $f1, $f2\n"                 // and from the next one, negative
            "sll $2, $2, 1\n"
            "li.s %0, 3.0\n"                        // (3 - 2 * d) * d * d, which begins and ends level
            "add.s $f2, $f0, $f0\n"
            "mul.s $f3, $f0, $f0\n"
            "addu $2, $2, %2\n"
            "sub.s %0, %0, $f2\n"
            "lh $3, 2($2)\n"                        // the numbers of the two gradients
            "lh $2, 0($2)\n"
            "mul.s %0, %0, $f3\n"
            "sll $2, $2, 2\n"
            "sll $3, $3, 2\n"
            "addu $2, $2, %3\n"
            "addu $3, $3, %3\n"
            "lwc1 $f4, 4($2)\n"                     // the gradients, from the second number of the table on
            "lwc1 $f5, 4($3)\n"
            "mul.s $f0, $f0, $f4\n"                 // what each of them gives here
            "mul.s $f1, $f1, $f5\n"
            "sub.s $f2, $f1, $f0\n"                 // the way from one to the other
            "mul.s $f2, $f2, %0\n"
            "add.s %0, $f2, $f0"
            : "=f"(t)
            : "f"(x), "r"(permutationTable), "r"(gradientTable4d)
            : "$2", "$3", "$f0", "$f1", "$f2", "$f3", "$f4", "$f5");
    return t;
}

/*
================
PerlinNoise_noise2d

The noise at a point of the plane: 0 wherever both numbers are whole
================
*/
float PerlinNoise_noise2d(float x, float y)
{
    float t;    // our name

    __asm__ __volatile__(
            "mfc1 $8, %1\n"
            "mfc1 $9, %2\n"
            "lui $2, 0x4580\n"
            "pextlw $9, $9, $8\n"                   // both numbers in one register
            "vaddw.xy vf5, vf0, vf0w\n"             // 3, one by one
            "ctc2 $2, $vi21\n"
            "qmtc2 $9, vf1\n"
            "vaddw.xy vf5, vf5, vf0w\n"
            "vaddi.xy vf1, vf1, I\n"                // 4096, so that negative numbers are rounded down, too
            "vaddw.xy vf5, vf5, vf0w\n"
            "vftoi0.xy vf2, vf1\n"                  // the corner of the square below
            "qmfc2 $2, vf2\n"
            "vitof0.xy vf2, vf2\n"
            "dsrl32 $3, $2, 0\n"
            "andi $2, $2, 0xFF\n"
            "vsub.xy vf1, vf1, vf2\n"               // how far the point is from it
            "sll $2, $2, 1\n"
            "andi $3, $3, 0xFF\n"
            "vmul.xy vf2, vf1, vf1\n"
            "vadd.xy vf3, vf1, vf1\n"
            "addu $2, $2, %3\n"
            "vadd.xy vf4, vf1, vf0\n"
            "vsub.xy vf5, vf5, vf3\n"               // (3 - 2 * d) * d * d, which begins and ends level
            "lhu $4, 0($2)\n"                       // through the table for x, and then for y
            "lhu $5, 2($2)\n"
            "vsubw.xy vf4, vf4, vf0w\n"
            "vmul.xy vf5, vf5, vf2\n"
            "addu $4, $4, $3\n"
            "addu $5, $5, $3\n"
            "vadd.xy vf2, vf1, vf0\n"
            "vadd.xy vf3, vf1, vf0\n"
            "andi $4, $4, 0xFF\n"
            "andi $5, $5, 0xFF\n"
            "vsubw.x vf2, vf2, vf0w\n"              // how far it is from the other three corners
            "vsubw.y vf3, vf3, vf0w\n"
            "sll $4, $4, 1\n"
            "sll $5, $5, 1\n"
            "addu $4, $4, %3\n"
            "addu $5, $5, %3\n"
            "lhu $2, 0($4)\n"                       // the numbers of the four gradients
            "lhu $3, 0($5)\n"
            "lhu $4, 2($4)\n"
            "lhu $5, 2($5)\n"
            "sll $2, $2, 3\n"
            "sll $3, $3, 3\n"
            "sll $4, $4, 3\n"
            "sll $5, $5, 3\n"
            "addu $2, $2, %4\n"
            "addu $3, $3, %4\n"
            "addu $4, $4, %4\n"
            "addu $5, $5, %4\n"
            "ld $2, 0($2)\n"                        // the gradients
            "ld $3, 0($3)\n"
            "ld $4, 0($4)\n"
            "ld $5, 0($5)\n"
            "qmtc2 $2, vf6\n"
            "qmtc2 $3, vf7\n"
            "qmtc2 $4, vf8\n"
            "qmtc2 $5, vf9\n"
            "vmul.xy vf6, vf6, vf1\n"               // each times the way from its corner
            "vmul.xy vf7, vf7, vf2\n"
            "vmul.xy vf8, vf8, vf3\n"
            "vmul.xy vf9, vf9, vf4\n"
            "vaddy.x vf6, vf6, vf6y\n"
            "vaddy.x vf7, vf7, vf7y\n"
            "vaddy.x vf8, vf8, vf8y\n"
            "vaddy.x vf9, vf9, vf9y\n"
            "vmulaw.x ACC, vf6, vf0w\n"             // between the corners in x, on both sides
            "vmadda.x ACC, vf7, vf5\n"
            "vmsub.x vf6, vf6, vf5\n"
            "vmulaw.x ACC, vf8, vf0w\n"
            "vmaddax.x ACC, vf9, vf5x\n"
            "vmsubx.x vf8, vf8, vf5x\n"
            "vmulaw.x ACC, vf6, vf0w\n"             // and then in y
            "vmadday.x ACC, vf8, vf5y\n"
            "vmsuby.x vf6, vf6, vf5y\n"
            "qmfc2 $2, vf6\n"
            "mtc1 $2, %0"
            : "=f"(t)
            : "f"(x), "f"(y), "r"(permutationTable), "r"(gradientTable2d)
            : "$2", "$3", "$4", "$5", "$8", "$9");
    return t;
}

/*
================
PerlinNoise_noise3d

The noise at a point in space: 0 wherever all three numbers are whole
================
*/
float PerlinNoise_noise3d(float x, float y, float z)
{
    float t;    // our name

    __asm__ __volatile__(
            "mfc1 $9, %1\n"
            "mfc1 $10, %2\n"
            "mfc1 $11, %3\n"
            "lui $2, 0x4580\n"
            "pextlw $10, $10, $9\n"
            "vaddw.xyz vf29, vf0, vf0w\n"           // 3, one by one
            "pcpyld $11, $11, $10\n"                // all three numbers in one register
            "ctc2 $2, $vi21\n"
            "qmtc2 $11, vf1\n"
            "vaddw.xyz vf29, vf29, vf0w\n"
            "vaddi.xyz vf1, vf1, I\n"               // 4096, so that negative numbers are rounded down, too
            "vaddw.xyz vf29, vf29, vf0w\n"
            "vftoi0.xyz vf2, vf1\n"                 // the corner of the cube below
            "qmfc2 $2, vf2\n"
            "vitof0.xyz vf2, vf2\n"
            "dsrl32 $3, $2, 0\n"
            "pcpyud $6, $2, $0\n"
            "andi $2, $2, 0xFF\n"
            "vsub.xyz vf1, vf1, vf2\n"              // how far the point is from it
            "sll $2, $2, 1\n"
            "andi $3, $3, 0xFF\n"
            "andi $6, $6, 0xFF\n"
            "vadd.xyz vf2, vf1, vf0\n"
            "addu $2, $2, %4\n"
            "vadd.xyz vf3, vf1, vf0\n"
            "vmul.xyz vf30, vf1, vf1\n"
            "vadd.xyz vf31, vf1, vf1\n"
            "lhu $4, 0($2)\n"                       // through the table for x, then for y
            "lhu $5, 2($2)\n"
            "vsub.xyz vf31, vf29, vf31\n"           // (3 - 2 * d) * d * d, which begins and ends level
            "vadd.xyz vf4, vf1, vf0\n"
            "addu $4, $4, $3\n"
            "addu $5, $5, $3\n"
            "vmul.xyz vf31, vf31, vf30\n"
            "vadd.xyz vf5, vf1, vf0\n"
            "andi $4, $4, 0xFF\n"
            "andi $5, $5, 0xFF\n"
            "vadd.xyz vf6, vf1, vf0\n"
            "vsubw.x vf2, vf2, vf0w\n"              // how far it is from the other seven corners
            "sll $4, $4, 1\n"
            "sll $5, $5, 1\n"
            "vadd.xyz vf7, vf1, vf0\n"
            "vsubw.y vf3, vf3, vf0w\n"
            "addu $4, $4, %4\n"
            "addu $5, $5, %4\n"
            "vadd.xyz vf8, vf1, vf0\n"
            "vsubw.xy vf4, vf4, vf0w\n"
            "lhu $2, 0($4)\n"                       // ... and for z
            "lhu $3, 0($5)\n"
            "lhu $4, 2($4)\n"
            "lhu $5, 2($5)\n"
            "vsubw.z vf5, vf5, vf0w\n"
            "addu $2, $2, $6\n"
            "addu $3, $3, $6\n"
            "addu $4, $4, $6\n"
            "addu $5, $5, $6\n"
            "vsubw.xz vf6, vf6, vf0w\n"
            "andi $2, $2, 0xFF\n"
            "andi $3, $3, 0xFF\n"
            "andi $4, $4, 0xFF\n"
            "andi $5, $5, 0xFF\n"
            "vsubw.yz vf7, vf7, vf0w\n"
            "sll $2, $2, 4\n"
            "sll $3, $3, 4\n"
            "sll $4, $4, 4\n"
            "sll $5, $5, 4\n"
            "vsubw.xyz vf8, vf8, vf0w\n"
            "addu $2, $2, %5\n"
            "addu $3, $3, %5\n"
            "addu $4, $4, %5\n"
            "addu $5, $5, %5\n"
            "lqc2 vf9, 0($2)\n"                     // the gradients of the eight corners
            "lqc2 vf10, 0($3)\n"
            "lqc2 vf11, 0($4)\n"
            "lqc2 vf12, 0($5)\n"
            "lqc2 vf13, 0x10($2)\n"
            "lqc2 vf14, 0x10($3)\n"
            "lqc2 vf15, 0x10($4)\n"
            "lqc2 vf16, 0x10($5)\n"
            "vmul.xyz vf9, vf9, vf1\n"              // each times the way from its corner
            "vmul.xyz vf10, vf10, vf2\n"
            "vmul.xyz vf11, vf11, vf3\n"
            "vmul.xyz vf12, vf12, vf4\n"
            "vmul.xyz vf13, vf13, vf5\n"
            "vmul.xyz vf14, vf14, vf6\n"
            "vmul.xyz vf15, vf15, vf7\n"
            "vmul.xyz vf16, vf16, vf8\n"
            "vaddy.x vf9, vf9, vf9y\n"
            "vaddy.x vf10, vf10, vf10y\n"
            "vaddy.x vf11, vf11, vf11y\n"
            "vaddy.x vf12, vf12, vf12y\n"
            "vaddy.x vf13, vf13, vf13y\n"
            "vaddy.x vf14, vf14, vf14y\n"
            "vaddy.x vf15, vf15, vf15y\n"
            "vaddy.x vf16, vf16, vf16y\n"
            "vaddz.x vf9, vf9, vf9z\n"
            "vaddz.x vf10, vf10, vf10z\n"
            "vaddz.x vf11, vf11, vf11z\n"
            "vaddz.x vf12, vf12, vf12z\n"
            "vaddz.x vf13, vf13, vf13z\n"
            "vaddz.x vf14, vf14, vf14z\n"
            "vaddz.x vf15, vf15, vf15z\n"
            "vaddz.x vf16, vf16, vf16z\n"
            "vmulaw.x ACC, vf9, vf0w\n"             // between the corners in x, on the four edges
            "vmadda.x ACC, vf10, vf31\n"
            "vmsub.x vf9, vf9, vf31\n"
            "vmulaw.x ACC, vf11, vf0w\n"
            "vmadda.x ACC, vf12, vf31\n"
            "vmsub.x vf11, vf11, vf31\n"
            "vmulaw.x ACC, vf13, vf0w\n"
            "vmadda.x ACC, vf14, vf31\n"
            "vmsub.x vf13, vf13, vf31\n"
            "vmulaw.x ACC, vf15, vf0w\n"
            "vmadda.x ACC, vf16, vf31\n"
            "vmsub.x vf15, vf15, vf31\n"
            "vmulaw.x ACC, vf9, vf0w\n"             // then in y
            "vmadday.x ACC, vf11, vf31y\n"
            "vmsuby.x vf9, vf9, vf31y\n"
            "vmulaw.x ACC, vf13, vf0w\n"
            "vmadday.x ACC, vf15, vf31y\n"
            "vmsuby.x vf13, vf13, vf31y\n"
            "vmulaw.x ACC, vf9, vf0w\n"             // and in z
            "vmaddaz.x ACC, vf13, vf31z\n"
            "vmsubz.x vf9, vf9, vf31z\n"
            "qmfc2 $2, vf9\n"
            "mtc1 $2, %0"
            : "=f"(t)
            : "f"(x), "f"(y), "f"(z), "r"(permutationTable), "r"(gradientTable4d)
            : "$2", "$3", "$4", "$5", "$6", "$9", "$10", "$11");
    return t;
}
