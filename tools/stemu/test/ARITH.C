/* ARITH.C - integer arithmetic differential test for stemu.
 *
 * Compiles both with Sozobon hcc (K&R; 16-bit int, 32-bit long) and with a
 * host C compiler (-DHOST makes I32 32-bit there too).  Running it under stemu
 * and natively on the host must produce byte-identical output, exercising
 * DIVU/DIVS/MULU/MULS, the shift group, and the 32-bit long-math helpers.
 *
 * Note: the type names avoid LONG/WORD/BYTE, which Sozobon's own <types.h>
 * (pulled in by <stdio.h>) already defines.
 */
#include <stdio.h>

#ifdef HOST
typedef int I32;
typedef unsigned int U32;
#else
typedef long I32;
typedef unsigned long U32;
#endif

char *F4;
char *F3;

main()
{
    U32 seed;
    I32 i;
    I32 a, b;
    U32 ua, ub;
    short sa, sb;

#ifdef HOST
    F4 = "%d %d %d %d\n";
    F3 = "%u %u %u\n";
#else
    F4 = "%ld %ld %ld %ld\n";
    F3 = "%lu %lu %lu\n";
#endif

    seed = 12345;

    /* signed 32-bit divide / modulo, including negative operands */
    for (i = 0; i < 60; i++) {
        seed = seed * 1103515245UL + 12345UL;
        a = (I32)seed;
        seed = seed * 1103515245UL + 12345UL;
        b = (I32)seed >> 18;
        if (b == 0)
            b = 7;
        printf(F4, a, b, a / b, a % b);
    }

    /* unsigned 32-bit divide / modulo / multiply */
    for (i = 0; i < 60; i++) {
        seed = seed * 1103515245UL + 12345UL;
        ua = seed;
        seed = seed * 1103515245UL + 12345UL;
        ub = seed >> 19;
        if (ub == 0)
            ub = 3;
        printf(F3, ua / ub, ua % ub, ua * ub);
    }

    /* 32-bit multiply and variable shifts */
    for (i = 0; i < 60; i++) {
        seed = seed * 1103515245UL + 12345UL;
        a = (I32)seed;
        seed = seed * 1103515245UL + 12345UL;
        b = (I32)((seed >> 24) & 31);
        printf(F4, a * 3, a << b, a >> b, (I32)((U32)a >> b));
    }

    /* 16-bit signed divide / modulo (native DIVS, no helper call) */
    for (i = 0; i < 60; i++) {
        seed = seed * 1103515245UL + 12345UL;
        sa = (short)(seed >> 8);
        seed = seed * 1103515245UL + 12345UL;
        sb = (short)(seed >> 22);
        if (sb == 0)
            sb = -5;
        printf(F4, (I32)sa, (I32)sb, (I32)(sa / sb), (I32)(sa % sb));
    }

    return 0;
}
