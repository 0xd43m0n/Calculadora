#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../src/calc_core.h"

static int failures = 0, total = 0;

static void run_keys(Calc *c, const char *keys) {
    for (const char *p = keys; *p; p++) calc_press(c, *p);
}

/* ---------- casos fixos ---------- */
static void check(const char *keys, const char *expected) {
    Calc c;
    calc_init(&c);
    run_keys(&c, keys);
    total++;
    if (strcmp(calc_display(&c), expected) != 0) {
        failures++;
        printf("FALHA: [%s] esperado \"%s\", obtido \"%s\"\n", keys, expected, calc_display(&c));
    }
}

static void fixed_tests(void) {
    /* básicas */
    check("2+3=", "5"); check("9-4=", "5"); check("6x7=", "42"); check("8/2=", "4");
    check("1/4=", "0.25"); check("1/3=", "0.333333333333");
    /* decimais */
    check("1.5+2.25=", "3.75"); check(".5+.5=", "1"); check("0.1+0.2=", "0.3");
    check("1..5", "1.5"); check("1,5+1=", "2.5"); check("0.000001x0.000001=", "1e-12");
    /* subtração */
    check("10-3-2=", "5"); check("5-8=", "-3"); check("3-3=", "0"); check("0-5+2=", "-3");
    /* precedência */
    check("2+3x4=", "14"); check("2x3+4=", "10"); check("10-2x3=", "4");
    check("10/2x5=", "25"); check("2+3x4-6/2=", "11"); check("1+2x3x4+5=", "30");
    check("100/5/4=", "5"); check("2x3x4=", "24"); check("1+2+3+4=", "10");
    /* display mostra acumulado ao digitar operador */
    check("2+3+", "5"); check("2+3x", "3"); check("2x3+", "6");
    /* troca de operador */
    check("5+-3=", "2"); check("5x/5=", "1"); check("5+x2=", "10");
    /* números negativos */
    check("-5+2=", "-3"); check("-5x-2=", "10"); check("5x-3=", "-15");
    check("5/-2=", "-2.5"); check("-", "-"); check("-0.5x2=", "-1");
    /* reaproveitar resultado */
    check("2+3=+4=", "9"); check("2+3=x2=", "10"); check("2+3=x2+1=", "11");
    check("2+3=-10=", "-5"); check("2+3=7", "7"); check("1/3=x3=", "1");
    check("9x9=x9=x9=", "6561"); check("2+3=-", "5");
    /* '=' repetido e atalhos */
    check("2+3==", "8"); check("2+3===", "11"); check("2x3==", "18"); check("10-1==", "8");
    check("5=", "5"); check("=", "0"); check("5+=", "10"); check("5x=", "25");
    check("2+3=7=", "10");
    /* erros */
    check("5/0=", "Erro"); check("5/0=1+1=", "Erro"); check("5/0=C1+1=", "2");
    check("0/5=", "0"); check("1+5/0+", "Erro"); check("1/0+", "Erro"); check("5/0.0=", "Erro");
    check("5-5=/0=", "Erro");
    /* limpar */
    check("12+3C", "0"); check("12+3C4+4=", "8");
    /* zeros */
    check("007", "7"); check("0", "0"); check("00.5+0=", "0.5"); check("0x5-0=", "0");
    /* apagar */
    check("123B", "12"); check("1B", "0"); check("5+B3=", "8"); check("2+3=B", "5");
    /* ± e % */
    check("5N", "-5"); check("5NN", "5"); check("5N+2=", "-3"); check("2+3=N", "-5");
    check("2+3=N+1=", "-4"); check("50%", "0.5"); check("200%x3=", "6"); check("5+N2=", "3");
    /* limites */
    check("1234567890123456789", "123456789012345");
    check("999999999x999999999=", "9.99999998e+17");
    check("999999999999999x999999999999999=", "1e+30");
    check("?+a2=", "2"); check("2?+a3=", "5"); check("2*3=", "6");
}

/* ---------- avaliador de referência (independente do motor) ---------- */
typedef struct { const char *p; bool err; bool has_seed; double seed; } Ref;
static double ref_expr(Ref *r);

static double ref_factor(Ref *r) {
    if (r->has_seed) { r->has_seed = false; return r->seed; }
    if (*r->p == '-') { r->p++; return -ref_factor(r); }
    char buf[64]; size_t n = 0;
    while ((isdigit((unsigned char)*r->p) || *r->p == '.') && n < 60) buf[n++] = *r->p++;
    if (*r->p == 'e' && (r->p[1] == '+' || r->p[1] == '-' || isdigit((unsigned char)r->p[1]))) {
        buf[n++] = *r->p++;
        if (*r->p == '+' || *r->p == '-') buf[n++] = *r->p++;
        while (isdigit((unsigned char)*r->p) && n < 60) buf[n++] = *r->p++;
    }
    buf[n] = 0;
    return strtod(buf, NULL);
}

static double ref_term(Ref *r) {
    double v = ref_factor(r);
    while (*r->p == 'x' || *r->p == '/') {
        char op = *r->p++;
        double b = ref_factor(r);
        if (op == '/' && b == 0) r->err = true;
        else v = (op == 'x') ? v * b : v / b;
        if (!isfinite(v)) r->err = true;
    }
    return v;
}

static double ref_expr(Ref *r) {
    double v = ref_term(r);
    while (*r->p == '+' || *r->p == '-') {
        char op = *r->p++;
        double b = ref_term(r);
        v = (op == '+') ? v + b : v - b;
        if (!isfinite(v)) r->err = true;
    }
    return v;
}

/* ---------- gerador de expressões ---------- */
static unsigned long long rng = 88172645463325252ULL;
static unsigned rnd(unsigned n) {
    rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17;
    return (unsigned)(rng % n);
}

static void gen_number(char *out) {
    int kind = rnd(6), n = 0;
    int digits = 1 + rnd(kind == 5 ? 14 : 5);
    if (kind == 0) { out[n++] = '0'; if (rnd(2)) { out[n++] = '.'; out[n++] = '0' + rnd(10); } }
    else {
        for (int i = 0; i < digits; i++) out[n++] = '0' + rnd(10);
        if (kind >= 3 && n < 14) { out[n++] = '.'; out[n++] = '0' + rnd(10); }
    }
    out[n] = 0;
}

static const char *OPS = "+-x/";

/* Monta expressão (com '-' unário após x ou /) */
static void gen_expr(char *out, int terms, bool allow_zero_div) {
    int n = 0;
    out[0] = 0;
    for (int t = 0; t < terms; t++) {
        char num[32];
        if (t > 0) {
            char op = OPS[rnd(4)];
            out[n++] = op;
            if ((op == 'x' || op == '/') && rnd(4) == 0) out[n++] = '-';
        } else if (rnd(5) == 0) out[n++] = '-';
        gen_number(num);
        if (!allow_zero_div && n > 0 && out[n - 1] == '/' ) { if (atof(num) == 0) strcpy(num, "7"); }
        strcpy(out + n, num);
        n += (int)strlen(num);
    }
    out[n] = 0;
}

static bool close_enough(double got, double want) {
    if (got == want) return true;
    double scale = fmax(fabs(got), fabs(want));
    return fabs(got - want) <= scale * 1e-10 + 1e-300;
}

static void stress_random_expressions(int iterations) {
    char expr[256], keys[300];
    for (int it = 0; it < iterations; it++) {
        gen_expr(expr, 1 + rnd(12), true);
        snprintf(keys, sizeof keys, "%s=", expr);

        Calc c; calc_init(&c);
        run_keys(&c, keys);

        Ref r = { expr, false, false, 0 };
        double want = ref_expr(&r);
        total++;
        const char *d = calc_display(&c);
        if (r.err) {
            if (strcmp(d, "Erro") != 0) {
                failures++; printf("FALHA estresse: [%s] esperado Erro, obtido \"%s\"\n", keys, d);
            }
        } else if (strcmp(d, "Erro") == 0 || !close_enough(strtod(d, NULL), want)) {
            failures++; printf("FALHA estresse: [%s] esperado %.12g, obtido \"%s\"\n", keys, want, d);
        }
    }
}

/* Usa o resultado de uma conta como início da próxima, várias vezes.
 * A referência carrega o valor exato (a calculadora não perde precisão
 * ao reaproveitar o resultado). */
static void stress_chaining(int iterations) {
    char seg[200], keys[400];
    for (int it = 0; it < iterations; it++) {
        Calc c; calc_init(&c);
        gen_expr(seg, 1 + rnd(5), false);
        snprintf(keys, sizeof keys, "%s=", seg);
        run_keys(&c, keys);
        Ref r0 = { seg, false, false, 0 };
        double exact = ref_expr(&r0);
        if (r0.err) continue;

        for (int step = 0; step < 4 && strcmp(calc_display(&c), "Erro") != 0; step++) {
            char op = OPS[rnd(4)];
            char tail[200];
            gen_expr(tail, 1 + rnd(4), false);
            if (tail[0] == '-') memmove(tail, tail + 1, strlen(tail));   /* sem '-' inicial */
            snprintf(keys, sizeof keys, "%c%s=", op, tail);
            char refexpr[400];
            snprintf(refexpr, sizeof refexpr, "%c%s", op, tail);

            double prev = exact;
            run_keys(&c, keys);
            Ref f = { refexpr, false, true, prev };   /* 1º operando = valor exato anterior */
            exact = ref_expr(&f);
            total++;
            const char *d = calc_display(&c);
            if (f.err) {
                if (strcmp(d, "Erro") != 0) {
                    failures++; printf("FALHA encadeamento: [%s] (anterior %.12g) esperado Erro, obtido \"%s\"\n", keys, prev, d);
                }
                break;
            }
            if (strcmp(d, "Erro") == 0 || !close_enough(strtod(d, NULL), exact)) {
                failures++; printf("FALHA encadeamento: %.12g %s => esperado %.12g, obtido \"%s\"\n", prev, refexpr, exact, d);
                break;
            }
        }
    }
}

/* Teclas totalmente aleatórias: sem crash, invariantes sempre válidos. */
static void fuzz_keys(int iterations) {
    static const char KEYS[] = "0123456789.,+-x*/=CBN%?aZ \n";
    for (int it = 0; it < iterations; it++) {
        Calc c; calc_init(&c);
        int len = 1 + rnd(200);
        for (int i = 0; i < len; i++) {
            calc_press(&c, KEYS[rnd(sizeof KEYS - 1)]);
            const char *d = calc_display(&c);
            total++;
            bool ok = d[0] && strlen(d) < CALC_BUF && c.nv >= 0 && c.nv <= CALC_STACK
                      && c.nops >= 0 && c.nops <= c.nv && strlen(c.entry) < CALC_BUF;
            if (ok && strcmp(d, "Erro") != 0 && strcmp(d, "-") != 0) {
                char *end; strtod(d, &end);
                ok = (*end == 0);
                if (strstr(d, "nan") || strstr(d, "inf")) ok = false;
            }
            if (c.error && strcmp(d, "Erro") != 0) ok = false;
            if (!ok) { failures++; printf("FALHA fuzz: display inválido \"%s\"\n", d); return; }
        }
    }
}

static void extreme_tests(void) {
    /* multiplicação encadeada até estourar */
    Calc c; calc_init(&c);
    for (int i = 0; i < 60; i++) run_keys(&c, "999999999999999x");
    run_keys(&c, "=");
    total++;
    if (strcmp(calc_display(&c), "Erro") != 0) { failures++; printf("FALHA: overflow não gerou Erro (%s)\n", calc_display(&c)); }

    /* 100 mil operações seguidas com resultado reaproveitado */
    calc_init(&c);
    run_keys(&c, "0=");
    for (int i = 0; i < 100000; i++) run_keys(&c, "+1=");
    total++;
    if (strcmp(calc_display(&c), "100000") != 0) { failures++; printf("FALHA: 100000x +1 deu %s\n", calc_display(&c)); }

    /* soma de 5000 termos em uma única expressão */
    calc_init(&c);
    for (int i = 0; i < 5000; i++) run_keys(&c, "3+");
    run_keys(&c, "3=");
    total++;
    if (strcmp(calc_display(&c), "15003") != 0) { failures++; printf("FALHA: 5001 termos deu %s\n", calc_display(&c)); }

    /* '=' repetido muitas vezes (dobra a cada vez: 2x2==...) */
    calc_init(&c);
    run_keys(&c, "1+1");
    for (int i = 0; i < 1000; i++) run_keys(&c, "=");
    total++;
    if (strcmp(calc_display(&c), "1001") != 0) { failures++; printf("FALHA: = repetido deu %s\n", calc_display(&c)); }

    /* dobrar até estourar com '=' repetido */
    calc_init(&c);
    run_keys(&c, "9x999999999999999");
    for (int i = 0; i < 40; i++) run_keys(&c, "=");
    total++;
    if (strcmp(calc_display(&c), "Erro") != 0) { failures++; printf("FALHA: = repetido não estourou (%s)\n", calc_display(&c)); }
}

int main(void) {
    fixed_tests();
    extreme_tests();
    stress_random_expressions(300000);
    stress_chaining(100000);
    fuzz_keys(20000);

    printf("%d/%d testes passaram\n", total - failures, total);
    return failures ? 1 : 0;
}
