/*
 * MIPS Assembler - COMP 451 Assignment 2
 * Supports: add, and, or, andi, ori, xor, addi, sw, lw, slt, beq, j
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_LINES     1000
#define MAX_LINE_LEN  256
#define MAX_LABELS    200
#define BASE_ADDRESS  0x00400000

/* ─── Label table ─────────────────────────────────────────────── */
typedef struct { char name[64]; int address; } Label;
Label labels[MAX_LABELS];
int   label_count = 0;

/* Store original lines and the address of each real instruction */
char  raw_lines[MAX_LINES][MAX_LINE_LEN];  /* lines from file (verbatim) */
int   instr_addr[MAX_LINES];               /* address for line i, or -1  */
int   total_lines = 0;

/* ─── Register number lookup ──────────────────────────────────── */
int reg_num(const char *r) {
    /* strip leading $ and optional spaces */
    while (*r == ' ' || *r == '\t') r++;
    if (*r == '$') r++;

    /* named registers */
    const char *names[] = {
        "zero","at","v0","v1","a0","a1","a2","a3",
        "t0","t1","t2","t3","t4","t5","t6","t7",
        "s0","s1","s2","s3","s4","s5","s6","s7",
        "t8","t9","k0","k1","gp","sp","fp","ra"
    };
    for (int i = 0; i < 32; i++)
        if (strcmp(r, names[i]) == 0) return i;

    /* numeric */
    if (isdigit((unsigned char)*r)) return atoi(r);
    return -1;
}

/* ─── Label address lookup ────────────────────────────────────── */
int label_addr(const char *name) {
    char buf[64]; int j = 0;
    while (*name && *name != '\n' && *name != '\r' && *name != ' ')
        buf[j++] = *name++;
    buf[j] = '\0';
    for (int i = 0; i < label_count; i++)
        if (strcmp(labels[i].name, buf) == 0) return labels[i].address;
    return -1;
}

/* ─── Trim whitespace ─────────────────────────────────────────── */
void trim(char *s) {
    /* trailing */
    int n = strlen(s);
    while (n > 0 && (s[n-1] == '\n' || s[n-1] == '\r' ||
                     s[n-1] == ' '  || s[n-1] == '\t'))
        s[--n] = '\0';
    /* leading: shift */
    int start = 0;
    while (s[start] == ' ' || s[start] == '\t') start++;
    if (start) memmove(s, s+start, strlen(s)-start+1);
}

/* ─── Is a line just a label? ────────────────────────────────── */
int is_label_only(const char *line) {
    /* returns 1 if the line is "WORD:" with nothing after */
    const char *p = line;
    while (*p && *p != ':' && *p != ' ' && *p != '\t') p++;
    if (*p != ':') return 0;
    p++;
    while (*p == ' ' || *p == '\t') p++;
    return (*p == '\0');
}

/* ─── Parse a single token (register/immediate/label) ────────── */
/* small helper: advance past optional spaces, copy token until delim */
char *next_tok(char *src, char *dst, char delim) {
    while (*src == ' ' || *src == '\t') src++;
    while (*src && *src != delim && *src != '\n' && *src != '\r')
        *dst++ = *src++;
    *dst = '\0';
    if (*src == delim) src++;
    return src;
}

/* ─── Encode one instruction ─────────────────────────────────── */
unsigned int encode(const char *line_in, int cur_addr) {
    char line[MAX_LINE_LEN];
    strncpy(line, line_in, MAX_LINE_LEN-1);
    trim(line);

    /* skip label prefix if present */
    char *p = line;
    char *colon = strchr(p, ':');
    if (colon) p = colon + 1;
    while (*p == ' ' || *p == '\t') p++;

    /* extract mnemonic */
    char mnemonic[32]; int mi = 0;
    while (*p && *p != ' ' && *p != '\t') mnemonic[mi++] = *p++;
    mnemonic[mi] = '\0';

    /* ── R-type: add, and, or, xor, slt ── */
    int funct = -1;
    if      (!strcmp(mnemonic,"add")) funct = 0x20;
    else if (!strcmp(mnemonic,"and")) funct = 0x24;
    else if (!strcmp(mnemonic,"or"))  funct = 0x25;
    else if (!strcmp(mnemonic,"xor")) funct = 0x26;
    else if (!strcmp(mnemonic,"slt")) funct = 0x2A;

    if (funct != -1) {
        /* rd, rs, rt */
        char tok[32];
        p = next_tok(p, tok, ','); int rd = reg_num(tok);
        p = next_tok(p, tok, ','); int rs = reg_num(tok);
        p = next_tok(p, tok, ','); int rt = reg_num(tok);
        return (0 << 26)|(rs << 21)|(rt << 16)|(rd << 11)|(0 << 6)|funct;
    }

    /* ── I-type immediate: addi, andi, ori ── */
    int opcode_i = -1;
    if      (!strcmp(mnemonic,"addi")) opcode_i = 0x08;
    else if (!strcmp(mnemonic,"andi")) opcode_i = 0x0C;
    else if (!strcmp(mnemonic,"ori"))  opcode_i = 0x0D;

    if (opcode_i != -1) {
        /* rt, rs, imm */
        char tok[32];
        p = next_tok(p, tok, ','); int rt = reg_num(tok);
        p = next_tok(p, tok, ','); int rs = reg_num(tok);
        p = next_tok(p, tok, ','); int imm = atoi(tok) & 0xFFFF;
        return (opcode_i << 26)|(rs << 21)|(rt << 16)|imm;
    }

    /* ── sw / lw : rt, offset(rs) ── */
    if (!strcmp(mnemonic,"sw") || !strcmp(mnemonic,"lw")) {
        int op = (!strcmp(mnemonic,"lw")) ? 0x23 : 0x2B;
        char tok[64], reg_part[32]; int offset = 0, rs = 0;
        p = next_tok(p, tok, ','); int rt = reg_num(tok);

        /* rest is: offset($rs) or ($rs) */
        while (*p == ' ' || *p == '\t') p++;

        /* check if starts with '(' => offset = 0 */
        if (*p == '(') {
            offset = 0;
        } else {
            /* read offset digits (possibly negative) */
            char offbuf[32]; int oi = 0;
            if (*p == '-') offbuf[oi++] = *p++;
            while (isdigit((unsigned char)*p)) offbuf[oi++] = *p++;
            offbuf[oi] = '\0';
            offset = atoi(offbuf);
        }
        /* now expect ( */
        if (*p == '(') p++;
        int ri = 0;
        while (*p && *p != ')') reg_part[ri++] = *p++;
        reg_part[ri] = '\0';
        rs = reg_num(reg_part);
        return (op << 26)|(rs << 21)|(rt << 16)|(offset & 0xFFFF);
    }

    /* ── beq: rs, rt, label ── */
    if (!strcmp(mnemonic,"beq")) {
        char tok[64];
        p = next_tok(p, tok, ','); int rs = reg_num(tok);
        p = next_tok(p, tok, ','); int rt = reg_num(tok);
        p = next_tok(p, tok, ',');
        /* tok is label name */
        char lname[64]; int li = 0;
        const char *lp = tok;
        while (*lp && *lp != ' ' && *lp != '\t' && *lp != '\n') lname[li++] = *lp++;
        lname[li] = '\0';
        int target = label_addr(lname);
        int offset = 0;
        if (target != -1)
            offset = (target - (cur_addr + 4)) / 4;
        return (0x04 << 26)|(rs << 21)|(rt << 16)|(offset & 0xFFFF);
    }

    /* ── j: label ── */
    if (!strcmp(mnemonic,"j")) {
        char lname[64]; int li = 0;
        while (*p == ' ' || *p == '\t') p++;
        while (*p && *p != ' ' && *p != '\t' && *p != '\n') lname[li++] = *p++;
        lname[li] = '\0';
        int target = label_addr(lname);
        int index = 0;
        if (target != -1)
            index = (target >> 2) & 0x03FFFFFF;
        return (0x02 << 26)|index;
    }

    return 0xDEADBEEF; /* unknown */
}

/* ══════════════════════════════════════════════════════════════ */
int main(int argc, char *argv[]) {
    if (argc < 2) { fprintf(stderr, "Usage: %s <inputFile>\n", argv[0]); return 1; }

    FILE *fp = fopen(argv[1], "r");
    if (!fp) { perror("Cannot open file"); return 1; }

    /* ── Pass 1: read lines, assign addresses, build label table ── */
    int cur_addr = BASE_ADDRESS;
    while (fgets(raw_lines[total_lines], MAX_LINE_LEN, fp) && total_lines < MAX_LINES) {
        char tmp[MAX_LINE_LEN];
        strncpy(tmp, raw_lines[total_lines], MAX_LINE_LEN-1);
        trim(tmp);

        /* blank line */
        if (strlen(tmp) == 0) { instr_addr[total_lines++] = -1; continue; }

        /* check for label (may have instruction after it on same line) */
        char *colon = strchr(tmp, ':');
        if (colon) {
            /* extract label name */
            char lname[64]; int li = 0;
            char *lp = tmp;
            while (*lp && *lp != ':') lname[li++] = *lp++;
            lname[li] = '\0';

            /* the label's address = address of the NEXT instruction */
            /* we'll fixup after we know whether there's an instruction on this line */
            char *after = colon + 1;
            while (*after == ' ' || *after == '\t') after++;

            if (strlen(after) == 0) {
                /* label-only line */
                labels[label_count].address = cur_addr; /* points to next instr */
                strncpy(labels[label_count].name, lname, 63);
                label_count++;
                instr_addr[total_lines++] = -1;
            } else {
                /* label + instruction on same line */
                labels[label_count].address = cur_addr;
                strncpy(labels[label_count].name, lname, 63);
                label_count++;
                instr_addr[total_lines++] = cur_addr;
                cur_addr += 4;
            }
        } else {
            instr_addr[total_lines++] = cur_addr;
            cur_addr += 4;
        }
    }
    fclose(fp);

    /* ── Print original file ── */
    printf("Assembly language program:\n");
    for (int i = 0; i < total_lines; i++) {
        char tmp[MAX_LINE_LEN];
        strncpy(tmp, raw_lines[i], MAX_LINE_LEN-1);
        trim(tmp);
        if (strlen(tmp) > 0)
            printf("%s\n", tmp);
    }

    /* ── Pass 2: encode and print ── */
    printf("\nMachine Code:\n");
    for (int i = 0; i < total_lines; i++) {
        if (instr_addr[i] == -1) continue; /* blank / label-only */

        char tmp[MAX_LINE_LEN];
        strncpy(tmp, raw_lines[i], MAX_LINE_LEN-1);
        trim(tmp);

        /* skip if label-only (shouldn't reach here but guard) */
        if (is_label_only(tmp)) continue;

        unsigned int code = encode(tmp, instr_addr[i]);

        /* print the assembly cleanly (strip leading label if any) */
        const char *display = tmp;
        char *c = strchr(tmp, ':');
        if (c) { display = c + 1; while (*display == ' ' || *display == '\t') display++; }

        printf("0x%08X 0x%08X %s\n", instr_addr[i], code, display);
    }

    return 0;
}