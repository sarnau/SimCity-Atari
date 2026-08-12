/*
 * protection.c - Manual-lookup copy protection  (Track B reconstruction, Phase 4)
 *
 * Hand-cleaned from the Ghidra decompile (both are C - they open with LINK).  SimCity's
 * documentation ("look up the population in the manual") copy-protection: at startup a
 * task pops a dialog asking for the population of a city on a printed page/row/column,
 * and protection_answer regenerates the expected value with the same keystream cipher
 * the printed table was built from.  Sozobon C: int = 16-bit.
 */
#include "../include/simcity.h"

/* Regenerate the answer for challenge index `challenge`: run the additive keystream
   cipher b = (prev2 + prev + 0x55) ^ seed over protection_seed_table, advancing it one
   block per iteration and keeping the (challenge+1)-th block.  Each block is 4 binary
   bytes (the value, little-endian) followed by the answer as a NUL-terminated decimal
   string - the cipher and table are crafted so the tail comes out as ASCII. */
void protection_answer(challenge, out_str, out_val)
short challenge;
char *out_str;
uint *out_val;
{
    byte  buf[50];                       /* [0..3] = value, [4..] = string (cipher spills over) */
    byte  prev2 = 0;                     /* carries across iterations */
    byte *seed = protection_seed_table;
    int   iter;

    for (iter = 0; iter <= challenge; iter++) {
        byte *out = buf;
        byte  prev = 0;
        int   i = 0;
        while (i < 5 || prev != 0) {      /* >=5 bytes, then run to the NUL */
            byte b = (byte)((prev2 + prev + 0x55) ^ *seed++);
            *out++ = b;
            prev2 = prev;
            prev = b;
            i++;
        }
    }

    *out_val = buf[0] | (buf[1] << 8) | ((ulong)buf[2] << 16) | ((ulong)buf[3] << 24);
    strcpy(out_str, (char *)&buf[4]);
}

/* Startup protection task: after a random delay (and once the budget window is closed),
   ask for the population of a random city, giving up to three tries, then show the
   pass/fail dialog and suspend.  challenge 0..351 decomposes into page/row/column. */
void copy_protection_check_task()
{
    OBJECT *tree = get_tree(TREE_PROTECT_QUERY);
    short challenge, coin;
    int tries;

    task_yield(sim_rand(4000) + 1500);
    while (g_window_table[WIN_BUDGET].is_open != NO)   /* don't interrupt the budget dialog */
        task_yield(30);

    challenge = sim_rand(351);              /* 0..351 = page*88 + row*12 + col */
    coin = sim_rand(255);                    /* bit 7 selects number vs city-name answer */

    for (tries = 0; tries < 3; tries++) {
        char answer_str[40];
        long answer_val;
        char *input;

        protect_failed_flag = PROTECT_FAILED;

        strcpy(obj_get_spec(tree, 1), get_rsc_string((coin & 0x80) ? 9 : 10));   /* the city */
        *(void **)tree[3].ob_spec = *(void **)protection_image_table[challenge / 88];        /* page */
        *(void **)tree[4].ob_spec = *(void **)protection_image_table[(challenge % 88) / 12];  /* row  */
        *(void **)tree[5].ob_spec = *(void **)protection_image_table[(challenge % 88) % 12];  /* col  */

        input = (char *)obj_get_spec(tree, 6);
        strcpy(input, "");               /* clear the answer field */
        obj_deselect(tree, run_centered_dialog(tree, 6, &g_dialog_grow_rect, 7));
        redraw_all_windows();

        protection_answer(challenge, answer_str, (uint *)&answer_val);

        if ((coin & 0x80) == 0) {        /* numeric: the population figure */
            int j = 0, k;
            for (k = 0; input[k] != '\0'; k++)
                if (input[k] != ',' && input[k] != ' ')
                    input[j++] = input[k];       /* strip separators */
            input[j] = '\0';
            if (answer_val == atol(input)) {
                protect_failed_flag = PROTECT_PASSED;
                break;
            }
        } else {                         /* text: the city name (accept two suffix variants) */
            int variant = 0;
            for (;;) {
                if (strnicmp(input, answer_str, strlen(answer_str)) == 0) {
                    protect_failed_flag = PROTECT_PASSED;
                    break;
                }
                if (variant == 0)      { strcat(input, "n"); variant = 1; continue; }
                else if (variant == 1) { input[strlen(input) - 1] = 'a'; variant = 2; continue; }
                break;
            }
            if (protect_failed_flag == PROTECT_PASSED)
                break;
        }
    }

    run_window_dialog(get_tree(protect_failed_flag == PROTECT_FAILED ? TREE_PROTECT_FAILED
                                                                     : TREE_PROTECT_PASSED),
                      0x1e, &g_dialog_grow_rect, 7);
    task_yield(-1);                       /* done: park this task forever */
}
