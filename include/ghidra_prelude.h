/* ghidra_prelude.h - Ghidra pseudo-C base types (auto-generated) */
#ifndef GHIDRA_PRELUDE_H
#define GHIDRA_PRELUDE_H
typedef unsigned char  byte, undefined1, undefined;
typedef unsigned short ushort, undefined2, word;
typedef unsigned int   uint;
typedef unsigned long  ulong, undefined4, dword;
typedef unsigned long long undefined8, ulonglong;
/* BOOL is defined as an enum { NO, YES } in simcity_types.h. */
typedef void (*code)();
#ifndef NULL
#define NULL 0
#endif
/* NB: Sozobon `int` is 16 bits; treat `int`/`short` accordingly. */
#endif
