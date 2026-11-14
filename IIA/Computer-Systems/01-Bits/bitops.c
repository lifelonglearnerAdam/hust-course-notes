#include "lab.h"

#include <limits.h>
#include <stdint.h>

_Static_assert(CHAR_BIT == 8 && sizeof(int) == 4 && sizeof(unsigned int) == 4,
               "This experiment requires 8-bit bytes and 32-bit int");
_Static_assert(INT_MIN == (-2147483647 - 1) && INT_MAX == 2147483647,
               "This experiment requires a two's-complement int range");

/* Restricted functions: unsigned intermediates avoid signed overflow/shift UB.
 * Out-of-range unsigned-to-int conversions use the documented GCC behavior.
 * Mathematical absVal/negate contracts exclude INT_MIN.
 */
int absVal(int x)
{
    unsigned int u = x;
    unsigned int sign = u >> 31;
    unsigned int mask = ~sign + 1u;
    return ((u ^ mask) + sign);
}

int negate(int x)
{
    return (~x + 1u);
}

int bitAnd(int x, int y)
{
    return ~(~x | ~y);
}

int bitOr(int x, int y)
{
    return ~(~x & ~y);
}

int bitXor(int x, int y)
{
    return ~(x & y) & ~(~x & ~y);
}

int isTmax(int x)
{
    unsigned int u = x;
    unsigned int next = u + 1u;
    return !(next ^ ~u) & !!next;
}

int bitCount(int x)
{
    unsigned int u = x;
    unsigned int m1 = 0x55u | (0x55u << 8);
    unsigned int m2 = 0x33u | (0x33u << 8);
    unsigned int m4 = 0x0Fu | (0x0Fu << 8);
    m1 = m1 | (m1 << 16);
    m2 = m2 | (m2 << 16);
    m4 = m4 | (m4 << 16);
    u = (u & m1) + ((u >> 1) & m1);
    u = (u & m2) + ((u >> 2) & m2);
    u = (u + (u >> 4)) & m4;
    u = u + (u >> 8);
    u = u + (u >> 16);
    return (u & 0x3Fu);
}

int bitMask(int highbit, int lowbit)
{
    unsigned int from_low = ~0u << lowbit;
    unsigned int through_high = ~((~1u) << highbit);
    return (from_low & through_high);
}

int addOK(int x, int y)
{
    unsigned int u = x;
    unsigned int v = y;
    unsigned int sum = u + v;
    return ((~(u ^ v) & (u ^ sum)) >> 31);
}

int byteSwap(int x, int n, int m)
{
    unsigned int u = x;
    unsigned int a = n << 3;
    unsigned int b = m << 3;
    unsigned int diff = ((u >> a) ^ (u >> b)) & 0xFFu;
    return (u ^ (diff << a) ^ (diff << b));
}

int bang(int x)
{
    unsigned int u = x;
    return (((u | (~u + 1u)) >> 31) ^ 1u);
}

int bitParity(int x)
{
    unsigned int u = x;
    u = u ^ (u >> 16);
    u = u ^ (u >> 8);
    u = u ^ (u >> 4);
    u = u ^ (u >> 2);
    u = u ^ (u >> 1);
    return (u & 1u);
}
