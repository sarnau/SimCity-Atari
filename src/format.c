/*
 * format.c - Number / money formatters  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (all are C - they open with LINK).  SimCity's
 * own number-to-string routines (NOT dLibs itoa/ltoa): used all over the UI to fill
 * TEDINFO fields.  They format a long right-aligned into a `width`-char field (space
 * padded) then compact it left, using ldiv/lrem for the 32-bit divides.
 * Sozobon C: int = 16-bit.
 */
#include "../include/simcity.h"

/* Format `amount` into `buf` with thousands commas (and, when abbreviate is set, an "M"
   suffix for millions); negatives get a leading '-'. */
/* Format `value` as "$<amount>" with commas (and a leading '-' for negatives). */
void format_dollars(dest, value, width, flags)
char *dest;
long value;
short width;
short flags;
{
    register char *p = dest;

    if (value < 0) {
        value = -value;
        *dest = '-';
        p = dest + 1;
        width--;
    }
    *p = '$';
    money_commas_format(p + 1, value, width - 1, flags);
}

void money_commas_format(buf, amount, width, abbreviate)
register char *buf;
register long amount;
int width;
int abbreviate;
{
    char *start = buf, *p;
    int group = 0;

    if (amount < 0) {
        amount = -amount;
        *buf = '-';
        start = buf + 1;
        width--;
    }
    p = start;
    while (width-- > 0) *p++ = ' ';                   /* pad the field with spaces */
    *p = '\0';

    if (amount > 999999 && abbreviate) {              /* abbreviate millions as "<n>M" */
        amount = (amount / 1000000);
        *--p = 'M';
    }
    do {                                             /* write digits + commas right-to-left */
        if (group == 3) {
            *--p = ',';
            group = 0;
        } else {
            *--p = (char)(amount % 10) + '0';
            amount = (amount / 10);
            group++;
        }
    } while (amount != 0 && start < p);
    while ((*start++ = *p++) != '\0')                 /* compact left over the padding */
        ;
}

/* Format `value` as a plain base-10 number in a `width` field (leading '-' for
   negatives), compacted left.  Returns 0 (the exhausted value). */
char *int_rjust_format(dest, value, width)
register char *dest;
register long value;
short width;
{
    char *start = dest, *p;

    if (value < 0) {
        value = -value;
        *dest = '-';
        start = dest + 1;
        width--;
    }
    p = start;
    while (width-- > 0) *p++ = ' ';
    *p = '\0';
    do {
        *--p = (char)(value % 10) + '0';
        value = (value / 10);
    } while (value != 0 && start < p);
    while ((*start++ = *p++) != '\0')
        ;
    return (char *)value;
}
