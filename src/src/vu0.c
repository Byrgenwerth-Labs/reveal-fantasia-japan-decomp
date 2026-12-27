// vu0.c -- small calculations that leave their results in the registers of vector unit 0
//
// Matrix 0 is in vf24 to vf27 and matrix 1 in vf28 to vf31, a row in each. The eight corners of a box are in vf16 to vf23. Nothing in the game
// calls these functions

#include "common.h"

/*
================
vu0_aabb_from_minmax

Puts the eight corners of the box from min to max into vf16 to vf23, moved by offset.
================
*/
void vu0_aabb_from_minmax(vec4d *min, vec4d *max, vec4d *offset)
{
    __asm__ __volatile__(
            "lqc2 vf1, 0(%2)\n"
            "lqc2 vf23, 0(%0)\n"
            "lqc2 vf17, 0(%1)\n"
            "vadd.xyz vf23, vf23, vf1\n"                // both corners move by offset
            "vadd.xyz vf17, vf17, vf1\n"
            "vsub.w vf23, vf0, vf0\n"                   // w = 0
            "vmove.xyz vf16, vf23\n"                    // each corner first gets the smallest values ...
            "vmove.xyz vf18, vf23\n"
            "vsub.w vf17, vf0, vf0\n"
            "vmove.xyz vf19, vf23\n"
            "vmove.xyz vf20, vf23\n"
            "vmove.xyz vf21, vf23\n"
            "vmove.xyz vf22, vf23\n"
            "vmove.yzw vf16, vf17\n"                    // ... and then the largest in one or two of the three directions
            "vmove.xyw vf18, vf17\n"
            "vmove.yw vf19, vf17\n"
            "vmove.zw vf20, vf17\n"
            "vmove.xzw vf21, vf17\n"
            "vmove.xw vf22, vf17" : : "r"(min), "r"(max), "r"(offset));
}

/*
================
OBJ_world2local_vu0_mtx1

Makes matrix 1 the one that takes a point of the world into the object's own space. It doesn't undo the object's scale.
================
*/
void OBJ_world2local_vu0_mtx1(Object *p)
{
    __asm__ __volatile__(
            "lqc2 vf1, 0x40(%0)\n"                    // location
            "lq $4, 0x50(%0)\n"                       // axis[0] to axis[2]
            "lq $5, 0x60(%0)\n"
            "lq $6, 0x70(%0)\n"
            "vsub.xyz vf1, vf0, vf1\n"
            "vmove.w vf1, vf0\n"
            "pextlw $7, $5, $4\n"                     // exchanges rows and columns
            "pextuw $8, $5, $4\n"
            "pextlw $9, $0, $6\n"
            "move $6, $0\n"
            "pcpyld $4, $9, $7\n"
            "pcpyud $5, $7, $9\n"
            "por $6, $6, $8\n"
            "qmtc2 $4, vf28\n"
            "qmtc2 $5, vf29\n"
            "qmtc2 $6, vf30\n"
            "vmulax.xyz ACC, vf28, vf1x\n"            // the last row is the place, turned and negative
            "vmadday.xyz ACC, vf29, vf1y\n"
            "vmaddz.xyz vf31, vf30, vf1z"
            : : "r"(p) : "$4", "$5", "$6", "$7", "$8", "$9");
}

/*
================
OBJ_local2world_vu0_mtx0

Makes matrix 0 the one that takes a point of the object into the world. An actor is also tilted by its elevation, and turned round unless its
motion is 6.
================
*/
void OBJ_local2world_vu0_mtx0(Object *p)
{
    __asm__ __volatile__(
            "lqc2 vf1, 0x80(%0)\n"                   // scale
            "lqc2 vf27, 0x40(%0)\n"                  // location
            "vmove.w vf27, vf0\n"
            "lqc2 vf24, 0x50(%0)\n"                  // axis[0] to axis[2]
            "lqc2 vf25, 0x60(%0)\n"
            "lqc2 vf26, 0x70(%0)" : : "r"(p));

    // The object has a scale of its own
    if (p->h.flags & 0x80000000) {
        __asm__ __volatile__(
                "vmulx.xyz vf24, vf24, vf1x\n"
                "vmuly.xyz vf25, vf25, vf1y\n"
                "vmulz.xyz vf26, vf26, vf1z");
    }

    if (p->h.type == OBJT_ACTOR) {
        if (p->pUser) {
            __asm__ __volatile__(
                    "qmtc2 %0, vf1\n"
                    "vaddx.y vf26, vf26, vf1x" : : "r"(((Actor *) p->pUser)->elevation));
        }
        if (p->h.motion != 6) {
            __asm__ __volatile__(
                    "vsub.xz vf24, vf0, vf24\n"
                    "vsub.xz vf25, vf0, vf25\n"
                    "vsub.xz vf26, vf0, vf26");
        }
    }
}

/*
================
vu0_xform_bbox

Takes the corners in vf16 to vf23 through matrix 1 and writes all eight to bbox.
================
*/
void vu0_xform_bbox(vec4d *bbox)
{
    __asm__ __volatile__(
            "vmulax.xyzw ACC, vf28, vf16x\n"            // the first corner
            "vmadday.xyzw ACC, vf29, vf16y\n"
            "vmaddaz.xyzw ACC, vf30, vf16z\n"
            "vmaddw.xyzw vf16, vf31, vf0w\n"
            "vmulax.xyzw ACC, vf28, vf17x\n"            // the second one, and so on
            "vmadday.xyzw ACC, vf29, vf17y\n"
            "vmaddaz.xyzw ACC, vf30, vf17z\n"
            "vmaddw.xyzw vf17, vf31, vf0w\n"
            "vmulax.xyzw ACC, vf28, vf18x\n"
            "vmadday.xyzw ACC, vf29, vf18y\n"
            "vmaddaz.xyzw ACC, vf30, vf18z\n"
            "vmaddw.xyzw vf18, vf31, vf0w\n"
            "vmulax.xyzw ACC, vf28, vf19x\n"
            "vmadday.xyzw ACC, vf29, vf19y\n"
            "vmaddaz.xyzw ACC, vf30, vf19z\n"
            "vmaddw.xyzw vf19, vf31, vf0w\n"
            "vmulax.xyzw ACC, vf28, vf20x\n"
            "vmadday.xyzw ACC, vf29, vf20y\n"
            "vmaddaz.xyzw ACC, vf30, vf20z\n"
            "vmaddw.xyzw vf20, vf31, vf0w\n"
            "vmulax.xyzw ACC, vf28, vf21x\n"
            "vmadday.xyzw ACC, vf29, vf21y\n"
            "vmaddaz.xyzw ACC, vf30, vf21z\n"
            "vmaddw.xyzw vf21, vf31, vf0w\n"
            "vmulax.xyzw ACC, vf28, vf22x\n"
            "vmadday.xyzw ACC, vf29, vf22y\n"
            "vmaddaz.xyzw ACC, vf30, vf22z\n"
            "vmaddw.xyzw vf22, vf31, vf0w\n"
            "vmulax.xyzw ACC, vf28, vf23x\n"
            "vmadday.xyzw ACC, vf29, vf23y\n"
            "vmaddaz.xyzw ACC, vf30, vf23z\n"
            "vmaddw.xyzw vf23, vf31, vf0w\n"
            "sqc2 vf16, 0(%0)\n"                        // back into memory
            "sqc2 vf17, 0x10(%0)\n"
            "sqc2 vf18, 0x20(%0)\n"
            "sqc2 vf19, 0x30(%0)\n"
            "sqc2 vf20, 0x40(%0)\n"
            "sqc2 vf21, 0x50(%0)\n"
            "sqc2 vf22, 0x60(%0)\n"
            "sqc2 vf23, 0x70(%0)" : : "r"(bbox));
}

/*
================
vu0_mul_mtx01

Makes matrix 1 the product of the two: a point goes through matrix 1 first and then through matrix 0.
================
*/
void vu0_mul_mtx01(void)
{
    __asm__ __volatile__(
            "vmulax.xyzw ACC, vf24, vf28x\n"            // the first row
            "vmadday.xyzw ACC, vf25, vf28y\n"
            "vmaddaz.xyzw ACC, vf26, vf28z\n"
            "vmaddw.xyzw vf28, vf27, vf28w\n"
            "vmulax.xyzw ACC, vf24, vf29x\n"            // the second one, and so on
            "vmadday.xyzw ACC, vf25, vf29y\n"
            "vmaddaz.xyzw ACC, vf26, vf29z\n"
            "vmaddw.xyzw vf29, vf27, vf29w\n"
            "vmulax.xyzw ACC, vf24, vf30x\n"
            "vmadday.xyzw ACC, vf25, vf30y\n"
            "vmaddaz.xyzw ACC, vf26, vf30z\n"
            "vmaddw.xyzw vf30, vf27, vf30w\n"
            "vmulax.xyzw ACC, vf24, vf31x\n"
            "vmadday.xyzw ACC, vf25, vf31y\n"
            "vmaddaz.xyzw ACC, vf26, vf31z\n"
            "vmaddw.xyzw vf31, vf27, vf31w");
}

/*
================
vu0_mul_mtx10

Makes matrix 0 the product of the two: a point goes through matrix 0 first and then through matrix 1.
================
*/
void vu0_mul_mtx10(void)
{
    __asm__ __volatile__(
            "vmulax.xyzw ACC, vf28, vf24x\n"            // the first row
            "vmadday.xyzw ACC, vf29, vf24y\n"
            "vmaddaz.xyzw ACC, vf30, vf24z\n"
            "vmaddw.xyzw vf24, vf31, vf24w\n"
            "vmulax.xyzw ACC, vf28, vf25x\n"            // the second one, and so on
            "vmadday.xyzw ACC, vf29, vf25y\n"
            "vmaddaz.xyzw ACC, vf30, vf25z\n"
            "vmaddw.xyzw vf25, vf31, vf25w\n"
            "vmulax.xyzw ACC, vf28, vf26x\n"
            "vmadday.xyzw ACC, vf29, vf26y\n"
            "vmaddaz.xyzw ACC, vf30, vf26z\n"
            "vmaddw.xyzw vf26, vf31, vf26w\n"
            "vmulax.xyzw ACC, vf28, vf27x\n"
            "vmadday.xyzw ACC, vf29, vf27y\n"
            "vmaddaz.xyzw ACC, vf30, vf27z\n"
            "vmaddw.xyzw vf27, vf31, vf27w");
}
