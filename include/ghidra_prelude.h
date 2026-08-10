/* ghidra_prelude.h - Ghidra pseudo-C base types (auto-generated) */
#ifndef GHIDRA_PRELUDE_H
#define GHIDRA_PRELUDE_H
typedef unsigned char  byte, undefined1, undefined;
typedef unsigned short ushort, undefined2, word;
typedef unsigned int   uint;
typedef unsigned long  ulong, undefined4, dword;
typedef unsigned long long undefined8, ulonglong;
typedef short BOOL;              /* Sozobon int = 16-bit */
typedef void (*code)(void);
/* NB: Sozobon `int` is 16 bits; treat `int`/`short` accordingly. */
#endif
