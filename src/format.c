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
void run_evaluation_dialog(rect)
GRECT *rect;
{
    static char * g_city_class_names[6] = { "VILLAGE", "TOWN", "CITY", "CAPITAL", "METROPOLIS", "MEGALOPOLIS" };
    static char * g_level_names[3] = { "Easy", "Medium", "Hard" };
    static char * g_problem_names[7] = { "CRIME", "POLLUTION", "HOUSING COSTS", "TAXES", "TRAFFIC", "UNEMPLOYMENT", "FIRES" };
    static short eval_problem_obj_idx[4] = {
    29, 30, 31, 32
};

    OBJECT *tree = get_tree(TREE_EVALUATION);
    register int i, prob, ev;
    register TEDINFO *ted;

    int_rjust_format(get_spec_obj(tree, 2), (sim_clock / 48) + 1900, 5);   /* year */
    int_rjust_format(get_spec_obj(tree, 8),  (long)votes_yes, 3);                   /* % approve */
    int_rjust_format(get_spec_obj(tree, 0xd), (long)votes_no, 3);                   /* % disapprove */

    for (i = 0; i < 4; i++) {                            /* the four most-cited problems */
        ted = (TEDINFO *)tree[eval_problem_obj_idx[i]].ob_spec;
        prob = g_problem_order[i];

        if (g_votes_problem[prob] != 0) {
            ted->te_color = (ted->te_color & 0xf0ff)
                            | (g_votes_problem[prob] >= 0x14 ? 0x400 : 0x200);  /* colour by severity */
            int_rjust_format(ted->te_ptext, (long)g_votes_problem[prob], 3);
            strcat(ted->te_ptext, "%  ");
            strcat(ted->te_ptext, g_problem_names[prob]);
        } else {
            ted->te_ptext[0] = 0;                        /* no problem: blank the line */
        }
    }

    money_commas_format(get_spec_obj(tree, 0xf),  city_pop, 0xe, 0);          /* population */
    money_commas_format(get_spec_obj(tree, 0x18), pop_delta_city, 0xe, 0);    /* net migration */
    format_dollars(get_spec_obj(tree, 0x13), city_assessed_value, 0xf, 0);    /* assessed value */
    strcpy(get_spec_obj(tree, 0x15), g_city_class_names[city_class]);         /* Village/Town/... */
    strcpy(get_spec_obj(tree, 0x17), g_level_names[g_game_level]);            /* difficulty */
    money_commas_format(get_spec_obj(tree, 0x1b), (long)city_score, 5, 0);    /* score */
    money_commas_format(get_spec_obj(tree, 0x1c), (long)score_delta_city, 5, 0); /* score change */

    run_window_dialog(tree, 0, rect, 1);                 /* open */
    for (;;) {                                           /* dismiss on click or key */
        short evbuf[8];
        ev = evnt_multi(MU_TIMER | MU_BUTTON | MU_KEYBD, 1, 1, 1,
                        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, evbuf, 0, 0,
                        &g_ev_mouse_x, &g_mouse_y_ev, &g_ev_mbutton,
                        &g_ev_kstate, &g_ev_key, &g_ev_clicks);
        if (ev & (MU_BUTTON | MU_KEYBD)) {
            run_window_dialog(tree, 0, rect, 4);         /* close */
            return;
        }
        task_yield(0);
    }
}

/* Format `value` as "$<amount>" with commas (and a leading '-' for negatives). */
void format_dollars(dest, value, width, flags)
register char *dest;                             /* a3 - walked, no separate cursor */
long value;
short width;
short flags;
{
    if (value < 0) {
        value = -value;
        *dest++ = '-';
        width--;
    }
    width--;
    *dest++ = '$';
    money_commas_format(dest, value, width, flags);
}

/* Format `value` as a plain base-10 number in a `width` field (leading '-' for
   negatives), compacted left.  Returns 0 (the exhausted value). */
void money_commas_format(buf, amount, width, abbreviate)
register char *buf;
register long amount;
int width;
int abbreviate;
{
    register int i;                                   /* d4 */
    register int group;                               /* d5 */
    register char *p;                                 /* a4 */

    /* No separate "start": the original advances buf itself past the sign. */
    if (amount < 0) {
        amount = -amount;
        *buf++ = '-';
        width--;
    }
    p = buf;
    for (i = 0; i < width; i++)
        *p++ = ' ';                                   /* pad the field with spaces */
    *p = '\0';

    if (amount > 999999 && abbreviate) {              /* abbreviate millions as "<n>M" */
        amount = (amount / 1000000);
        *--p = 'M';
    }
    group = 0;
    do {                                             /* write digits + commas right-to-left */
        if (group++ == 3) {                      /* the test post-increments */
            *--p = ',';
            group = 0;
        } else {
            *--p = (char)(amount % 10 + '0');
            amount = (amount / 10);
        }
    } while (amount != 0 && p > buf);    /* this way round - cmp.l a3,a4 / bhi */
    while ((*buf++ = *p++) != '\0')                 /* compact left over the padding */
        ;
}


void int_rjust_format(dest, value, width)
register char *dest;                                  /* a3 */
register long value;                                  /* d3 */
short width;
{
    register int i;                                   /* d4 */
    register char *p;                                 /* a4 */

    /* No separate "start": the original advances dest itself past the sign. */
    if (value < 0) {
        value = -value;
        *dest++ = '-';
        width--;
    }
    p = dest;
    for (i = 0; i < width; i++)
        *p++ = ' ';
    *p = '\0';
    do {
        *--p = (value % 10) + '0';       /* no (char) cast: the original adds
                                            48 to the LONG remainder */
        value = (value / 10);
    } while (value != 0 && p > dest);    /* written this way round - cmp.l a3,a4 / bhi */
    while ((*dest++ = *p++) != '\0')
        ;
}