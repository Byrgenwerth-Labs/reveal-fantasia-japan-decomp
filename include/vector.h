// vector.h -- our macros for the short calculations that the original has as assembly for vector unit 0 and the floating-point unit
//
// The original's debug info names no header for these instructions, so they came from macros. The names are ours; the assembler files of the game have functions of
// the same kind (v3d_scale_add, v3d_scale, v3d_crossprod), which no C code calls. d, a and b are vectors at addresses that are multiples of 16.

#ifndef HH_VECTOR_H
#define HH_VECTOR_H

// d = a + b
#define V3D_ADD(d, a, b) \
    __asm__ __volatile__( \
            "lqc2 vf1, 0(%1)\n" \
            "lqc2 vf2, 0(%2)\n" \
            "vsub.w vf1, vf0, vf0\n" \
            "vadd.xyz vf1, vf1, vf2\n" \
            "sqc2 vf1, 0(%0)" : : "r"(d), "r"(a), "r"(b))
// d = a - b
#define V3D_SUB(d, a, b) \
    __asm__ __volatile__( \
            "lqc2 vf1, 0(%1)\n" \
            "lqc2 vf2, 0(%2)\n" \
            "vsub.w vf1, vf0, vf0\n" \
            "vsub.xyz vf1, vf1, vf2\n" \
            "sqc2 vf1, 0(%0)" : : "r"(d), "r"(a), "r"(b))
// d = a * t
#define V3D_SCALE(d, a, t) \
    __asm__ __volatile__( \
            "ctc2 %2, $vi21\n" \
            "lqc2 vf1, 0(%1)\n" \
            "vmuli.xyz vf1, vf1, I\n" \
            "sqc2 vf1, 0(%0)" : : "r"(d), "r"(a), "r"(t))
// d = a + b * t
#define V3D_SCALE_ADD(d, a, b, t) \
    __asm__ __volatile__( \
            "ctc2 %3, $vi21\n" \
            "lqc2 vf1, 0(%1)\n" \
            "lqc2 vf2, 0(%2)\n" \
            "vadda.xyz ACC, vf1, vf0\n" \
            "vmaddi.xyz vf1, vf2, I\n" \
            "sqc2 vf1, 0(%0)" : : "r"(d), "r"(a), "r"(b), "r"(t))
// d = a, with w = 0
#define V3D_COPY(d, a) \
    __asm__ __volatile__( \
            "lqc2 vf1, 0(%1)\n" \
            "vsub.w vf1, vf0, vf0\n" \
            "sqc2 vf1, 0(%0)" : : "r"(d), "r"(a))
// d = (a + b) / 2. The instructions take f_half (fconst.c) by its name
#define V3D_MIDPOINT(d, a, b) \
    __asm__ __volatile__( \
            "lw $8, f_half\n" \
            "lqc2 vf1, 0(%1)\n" \
            "lqc2 vf2, 0(%2)\n" \
            "ctc2 $8, $vi21\n" \
            "vadd.xyz vf1, vf1, vf2\n" \
            "vsub.w vf1, vf0, vf0\n" \
            "vmuli.xyz vf1, vf1, I\n" \
            "sqc2 vf1, 0(%0)" : : "r"(d), "r"(a), "r"(b) : "$8")
// d = a x b
#define V3D_CROSS(d, a, b) \
    __asm__ __volatile__( \
            "lqc2 vf1, 0(%1)\n" \
            "lqc2 vf2, 0(%2)\n" \
            "vopmula.xyz ACC, vf1, vf2\n" \
            "vopmsub.xyz vf1, vf2, vf1\n" \
            "sqc2 vf1, 0(%0)" : : "r"(d), "r"(a), "r"(b))
// d = -a
#define V3D_NEGATE(d, a) \
    __asm__ __volatile__( \
            "lqc2 vf1, 0(%1)\n" \
            "vsub.xyz vf1, vf0, vf1\n" \
            "sqc2 vf1, 0(%0)" : : "r"(d), "r"(a))

// The same calculations with the result in the first operand, one operand less, like v4d_scale_add2() of the assembler files. The instructions are the same, but
// the compiler gives them other registers, and those show which one the original has
// d += b
#define V3D_ADD2(d, b) \
    __asm__ __volatile__( \
            "lqc2 vf1, 0(%0)\n" \
            "lqc2 vf2, 0(%1)\n" \
            "vsub.w vf1, vf0, vf0\n" \
            "vadd.xyz vf1, vf1, vf2\n" \
            "sqc2 vf1, 0(%0)" : : "r"(d), "r"(b))
// d *= t
#define V3D_SCALE2(d, t) \
    __asm__ __volatile__( \
            "ctc2 %1, $vi21\n" \
            "lqc2 vf1, 0(%0)\n" \
            "vmuli.xyz vf1, vf1, I\n" \
            "sqc2 vf1, 0(%0)" : : "r"(d), "r"(t))
// d += b * t
#define V3D_SCALE_ADD2(d, b, t) \
    __asm__ __volatile__( \
            "ctc2 %2, $vi21\n" \
            "lqc2 vf1, 0(%0)\n" \
            "lqc2 vf2, 0(%1)\n" \
            "vadda.xyz ACC, vf1, vf0\n" \
            "vmaddi.xyz vf1, vf2, I\n" \
            "sqc2 vf1, 0(%0)" : : "r"(d), "r"(b), "r"(t))
// d *= t for the two numbers of a vec2d
#define V2D_SCALE2(d, t) \
    __asm__ __volatile__( \
            "ld $8, 0(%0)\n" \
            "ctc2 %1, $vi21\n" \
            "qmtc2 $8, $vf1\n" \
            "vmuli.xy vf1, vf1, I\n" \
            "qmfc2 $8, $vf1\n" \
            "sd $8, 0(%0)" : : "r"(d), "r"(t) : "$8")

// Calculations with a number as their result, on the floating-point unit. The debug info has the locals of these macros, __f, __u and __v, at most places, in a
// block of their own: they are recorded, the names of the macros are ours
// a . b
#define V3D_DOT(a, b) \
    ({ \
        float __f; \
        __asm__ __volatile__( \
                "lwc1 $f0, 0(%1)\n" \
                "lwc1 $f1, 0(%2)\n" \
                "lwc1 $f2, 4(%1)\n" \
                "lwc1 $f3, 4(%2)\n" \
                "lwc1 $f4, 8(%1)\n" \
                "lwc1 $f5, 8(%2)\n" \
                "mula.s $f0, $f1\n" \
                "madda.s $f2, $f3\n" \
                "madd.s %0, $f4, $f5" : "=f"(__f) : "r"(a), "r"(b) : "$f0", "$f1", "$f2", "$f3", "$f4", "$f5"); \
        __f; \
    })
// a . a
#define V3D_MAG_SQUARED(a) \
    ({ \
        float __f; \
        __asm__ __volatile__( \
                "lwc1 $f0, 0(%1)\n" \
                "lwc1 $f1, 4(%1)\n" \
                "lwc1 $f2, 8(%1)\n" \
                "mula.s $f0, $f0\n" \
                "madda.s $f1, $f1\n" \
                "madd.s %0, $f2, $f2" : "=f"(__f) : "r"(a) : "$f0", "$f1", "$f2"); \
        __f; \
    })
// a . b with all four parts
#define V4D_DOT(a, b) \
    ({ \
        float __f; \
        __asm__ __volatile__( \
                "lwc1 $f0, 0(%1)\n" \
                "lwc1 $f4, 0(%2)\n" \
                "lwc1 $f1, 4(%1)\n" \
                "lwc1 $f5, 4(%2)\n" \
                "lwc1 $f2, 8(%1)\n" \
                "lwc1 $f6, 8(%2)\n" \
                "lwc1 $f3, 12(%1)\n" \
                "lwc1 $f7, 12(%2)\n" \
                "mula.s $f0, $f4\n" \
                "madda.s $f1, $f5\n" \
                "madda.s $f2, $f6\n" \
                "madd.s %0, $f3, $f7" : "=f"(__f) : "r"(a), "r"(b) : "$f0", "$f1", "$f2", "$f3", "$f4", "$f5", "$f6", "$f7"); \
        __f; \
    })
// a . a with all four parts
#define V4D_MAG_SQUARED(a) \
    ({ \
        float __f; \
        __asm__ __volatile__( \
                "lwc1 $f0, 0(%1)\n" \
                "lwc1 $f1, 4(%1)\n" \
                "lwc1 $f2, 8(%1)\n" \
                "lwc1 $f3, 12(%1)\n" \
                "mula.s $f0, $f0\n" \
                "madda.s $f1, $f1\n" \
                "madda.s $f2, $f2\n" \
                "madd.s %0, $f3, $f3" : "=f"(__f) : "r"(a) : "$f0", "$f1", "$f2", "$f3"); \
        __f; \
    })
// |x|
#define FABS(x) \
    ({ \
        float __u, __v = (x); \
        __asm__ __volatile__("abs.s %0, %1" : "=f"(__u) : "f"(__v)); \
        __u; \
    })
// The square root of x
#define FSQRT(x) \
    ({ \
        float __u = (x), __v; \
        __asm__ __volatile__("sqrt.s %0, %1" : "=f"(__v) : "f"(__u)); \
        __v; \
    })
// 1 / the square root of x
#define FRSQRT(x) \
    ({ \
        float __u = (x), __v; \
        __asm__ __volatile__( \
                "li.s $f1, 1.0\n" \
                "rsqrt.s %0, $f1, %1" : "=f"(__v) : "f"(__u) : "$f1"); \
        __v; \
    })
// d = a for x, y and z alone. No assembly: the original has each of these copies on a single line
#define V3D_COPY3(d, a) \
    ((d)->x = (a)->x, (d)->y = (a)->y, (d)->z = (a)->z)
// d = the vector of these three numbers, with w = 0. On a single line, too
#define V3D_SET(d, a, b, c) \
    ((d)->x = (a), (d)->y = (b), (d)->z = (c), (d)->w = 0.0f)
// d = a, 32 bytes: a ModelVertex
#define VERTEX_COPY(d, a) \
    __asm__ __volatile__( \
            "lq $2, 0(%1)\n" \
            "lq $3, 0x10(%1)\n" \
            "sq $2, 0(%0)\n" \
            "sq $3, 0x10(%0)" : : "r"(d), "r"(a) : "$2", "$3")

#endif
