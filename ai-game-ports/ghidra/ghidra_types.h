/* The only help every contender gets: Ghidra's type names and helper macros as plain C.
   Same file for Ghidra's raw output and for every model's rewrite. */
#ifndef GHIDRA_TYPES_H
#define GHIDRA_TYPES_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>

typedef unsigned char      byte;
typedef unsigned char      uchar;
typedef unsigned short     ushort;
typedef unsigned int       uint;
typedef unsigned long long ulonglong;
typedef long long          longlong;
typedef unsigned char      undefined;
typedef unsigned char      undefined1;
typedef unsigned short     undefined2;
typedef unsigned int       undefined3;
typedef unsigned int       undefined4;
typedef unsigned long long undefined5;
typedef unsigned long long undefined6;
typedef unsigned long long undefined7;
typedef unsigned long long undefined8;
typedef unsigned char      bool1;
typedef long long          code;

#define CONCAT11(a,b) ((ushort)(((ushort)(uchar)(a) << 8) | (uchar)(b)))
#define CONCAT22(a,b) ((uint)(((uint)(ushort)(a) << 16) | (ushort)(b)))
#define CONCAT13(a,b) ((uint)(((uint)(uchar)(a) << 24) | ((uint)(b) & 0xffffffu)))
#define CONCAT31(a,b) ((uint)(((uint)(a) << 8) | (uchar)(b)))
#define CONCAT44(a,b) ((ulonglong)(((ulonglong)(uint)(a) << 32) | (uint)(b)))
#define CONCAT17(a,b) ((ulonglong)(((ulonglong)(uchar)(a) << 56) | ((ulonglong)(b) & 0xffffffffffffffull)))
#define CONCAT26(a,b) ((ulonglong)(((ulonglong)(ushort)(a) << 48) | ((ulonglong)(b) & 0xffffffffffffull)))
#define CONCAT62(a,b) ((ulonglong)(((ulonglong)(a) << 16) | (ushort)(b)))
#define CONCAT71(a,b) ((ulonglong)(((ulonglong)(a) << 8) | (uchar)(b)))
#define SUB41(x,n) ((uchar)((uint)(x) >> ((n)*8)))
#define SUB42(x,n) ((ushort)((uint)(x) >> ((n)*8)))
#define SUB81(x,n) ((uchar)((ulonglong)(x) >> ((n)*8)))
#define SUB82(x,n) ((ushort)((ulonglong)(x) >> ((n)*8)))
#define SUB84(x,n) ((uint)((ulonglong)(x) >> ((n)*8)))
#define ZEXT14(x) ((uint)(uchar)(x))
#define ZEXT24(x) ((uint)(ushort)(x))
#define ZEXT48(x) ((ulonglong)(uint)(x))
#define SEXT14(x) ((int)(signed char)(x))
#define SEXT24(x) ((int)(short)(x))
#define SEXT48(x) ((longlong)(int)(x))
#define CARRY4(a,b) ((uint)((uint)(a) + (uint)(b)) < (uint)(a))
#define CARRY8(a,b) ((ulonglong)((ulonglong)(a) + (ulonglong)(b)) < (ulonglong)(a))
#define SCARRY4(a,b) (((int)(a) > 0 && (int)(b) > 0 && (int)((uint)(a)+(uint)(b)) < 0) || \
                      ((int)(a) < 0 && (int)(b) < 0 && (int)((uint)(a)+(uint)(b)) >= 0))
#define SBORROW4(a,b) (((int)(a) < 0 && (int)(b) > 0 && (int)((uint)(a)-(uint)(b)) >= 0) || \
                       ((int)(a) >= 0 && (int)(b) < 0 && (int)((uint)(a)-(uint)(b)) < 0))
#define POPCOUNT(x) __builtin_popcountll((ulonglong)(x))
#define LZCOUNT(x) __builtin_clzll((ulonglong)(x))
#endif
