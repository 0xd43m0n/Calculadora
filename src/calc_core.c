#include "calc_core.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void fmt_number(double v, char *out) {
    snprintf(out, CALC_BUF, "%.12g", v);
    if (strcmp(out, "-0") == 0) strcpy(out, "0");
}

static void fail(Calc *c) {
    c->error = true;
    c->nv = c->nops = 0;
    c->entry[0] = 0;
    snprintf(c->display, CALC_BUF, "Erro");
}

static int prec(char op) { return (op == 'x' || op == '/') ? 2 : 1; }

static double current_value(const Calc *c) {
    if (c->computed) return c->result;
    return c->entry[0] ? atof(c->entry) : 0.0;
}

/* a op b; devolve false em erro (divisão por zero, overflow). */
static bool compute(char op, double a, double b, double *out) {
    double r;
    switch (op) {
    case '+': r = a + b; break;
    case '-': r = a - b; break;
    case 'x': r = a * b; break;
    case '/':
        if (b == 0.0) return false;
        r = a / b;
        break;
    default: return false;
    }
    if (!isfinite(r)) return false;
    *out = r;
    return true;
}

/* [.., a, b] com op no topo -> [.., a op b] */
static bool reduce_top(Calc *c) {
    char op = c->ops[--c->nops];
    double b = c->vals[--c->nv];
    double a = c->vals[--c->nv];
    double r;
    if (!compute(op, a, b, &r)) { fail(c); return false; }
    c->vals[c->nv++] = r;
    return true;
}

void calc_init(Calc *c) {
    memset(c, 0, sizeof *c);
    strcpy(c->display, "0");
    c->new_entry = true;
    c->fresh = true;
}

static void append_char(Calc *c, char ch) {
    size_t len = strlen(c->entry);
    if (len >= CALC_MAX_DIGITS) return;
    c->entry[len] = ch;
    c->entry[len + 1] = 0;
    strcpy(c->display, c->entry);
}

static void put_digit(Calc *c, char key) {
    if (c->new_entry || c->computed) {
        c->entry[0] = 0;
        c->new_entry = false;
        c->computed = false;
    }
    if (strcmp(c->entry, "0") == 0) c->entry[0] = 0;
    else if (strcmp(c->entry, "-0") == 0) strcpy(c->entry, "-");
    append_char(c, key);
}

static void put_dot(Calc *c) {
    if (c->new_entry || c->computed) {
        c->entry[0] = 0;
        c->new_entry = false;
        c->computed = false;
    }
    if (strchr(c->entry, '.')) return;
    if (c->entry[0] == 0) strcpy(c->entry, "0");
    else if (strcmp(c->entry, "-") == 0) strcpy(c->entry, "-0");
    append_char(c, '.');
}

static void put_operator(Calc *c, char key) {
    /* operador logo depois de outro operador, sem número no meio */
    bool dangling = c->new_entry && c->nops > 0 && c->nv == c->nops;

    if (dangling) {
        char top = c->ops[c->nops - 1];
        if (key == '-' && (top == 'x' || top == '/')) {
            strcpy(c->entry, "-");           /* "5x-3": número negativo */
            strcpy(c->display, "-");
            c->new_entry = false;
            return;
        }
        c->nops--;                           /* troca o operador */
    } else {
        if (c->nv >= CALC_STACK - 1) { fail(c); return; }
        c->vals[c->nv++] = current_value(c);
    }

    while (c->nops > 0 && prec(c->ops[c->nops - 1]) >= prec(key))
        if (!reduce_top(c)) return;

    c->ops[c->nops++] = key;
    c->entry[0] = 0;
    c->computed = false;
    c->new_entry = true;
    fmt_number(c->vals[c->nv - 1], c->display);
}

static void put_equals(Calc *c) {
    double result;

    if (c->nops == 0) {
        result = current_value(c);
        if (c->last_op && !compute(c->last_op, result, c->last_rhs, &result)) {
            fail(c);
            return;
        }
    } else {
        if (c->nv >= CALC_STACK) { fail(c); return; }
        double rhs = (c->new_entry && c->nv == c->nops) ? c->vals[c->nv - 1]  /* "5+=" usa 5 */
                                        : current_value(c);
        c->vals[c->nv++] = rhs;
        c->last_op = c->ops[c->nops - 1];
        c->last_rhs = c->vals[c->nv - 1];
        while (c->nops > 0)
            if (!reduce_top(c)) return;
        result = c->vals[0];
    }

    c->nv = c->nops = 0;
    fmt_number(result, c->display);
    strcpy(c->entry, c->display);
    c->result = result;
    c->computed = true;
    c->new_entry = true;
}

static void backspace(Calc *c) {
    if (c->new_entry || c->computed) return;
    size_t len = strlen(c->entry);
    if (len > 0) c->entry[len - 1] = 0;
    if (strcmp(c->entry, "-") == 0) c->entry[0] = 0;
    strcpy(c->display, c->entry[0] ? c->entry : "0");
}

static void negate(Calc *c) {
    if (c->computed) {                       /* nega valor calculado sem perder precisão */
        c->result = -c->result;
        fmt_number(c->result, c->display);
        strcpy(c->entry, c->display);
        return;
    }
    if (c->new_entry) {
        if (c->nops > 0) {                   /* "5+" então ±: começa número negativo */
            strcpy(c->entry, "-");
            strcpy(c->display, "-");
            c->new_entry = false;
            return;
        }
        strcpy(c->entry, "0");               /* nada digitado: nega o zero */
        c->new_entry = false;
    }
    if (c->entry[0] == '-') memmove(c->entry, c->entry + 1, strlen(c->entry));
    else if (strlen(c->entry) < CALC_MAX_DIGITS + 1) {
        memmove(c->entry + 1, c->entry, strlen(c->entry) + 1);
        c->entry[0] = '-';
    }
    strcpy(c->display, c->entry[0] ? c->entry : "0");
}

static void percent(Calc *c) {
    if (c->new_entry || !c->entry[0]) return;
    c->result = current_value(c) / 100.0;
    c->computed = true;
    fmt_number(c->result, c->display);
    strcpy(c->entry, c->display);
}

void calc_press(Calc *c, char key) {
    if (key == 'C') { calc_init(c); return; }
    if (c->error) return;
    if (key == '*') key = 'x';
    if (key == ',') key = '.';

    /* "-5" no início de uma conta */
    if (key == '-' && c->fresh && c->new_entry && c->nv == 0 && !c->entry[0]) {
        strcpy(c->entry, "-");
        strcpy(c->display, "-");
        c->new_entry = false;
        c->fresh = false;
        return;
    }

    if (key >= '0' && key <= '9') put_digit(c, key);
    else if (key == '.') put_dot(c);
    else if (key == '+' || key == '-' || key == 'x' || key == '/') put_operator(c, key);
    else if (key == '=') put_equals(c);
    else if (key == 'B') backspace(c);
    else if (key == 'N') negate(c);
    else if (key == '%') percent(c);
    else return;
    c->fresh = false;
}

const char *calc_display(const Calc *c) {
    return c->display;
}
