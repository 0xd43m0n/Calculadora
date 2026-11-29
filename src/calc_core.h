#ifndef CALC_CORE_H
#define CALC_CORE_H

#include <stdbool.h>

#define CALC_BUF 64
#define CALC_MAX_DIGITS 15
#define CALC_STACK 16

/*
 * Motor da calculadora (independente de interface gráfica).
 *
 * - Precedência: x e / antes de + e -   (2+3x4 = 14)
 * - Resultado reutilizável: depois de '=', um operador continua a conta com o
 *   resultado; um dígito começa uma conta nova.
 * - '=' repetido repete a última operação (2+3== -> 8).
 * - Erros (divisão por zero, overflow) travam até pressionar 'C'.
 */
typedef struct {
    char entry[CALC_BUF];    /* número sendo digitado (ou último resultado) */
    char display[CALC_BUF];  /* texto mostrado ao usuário */
    double vals[CALC_STACK]; /* operandos pendentes */
    char ops[CALC_STACK];    /* operadores pendentes */
    int nv, nops;
    char last_op;            /* para '=' repetido */
    double last_rhs;
    double result;           /* valor calculado em precisão total (se computed) */
    bool computed;           /* 'entry' é um valor calculado, não digitado */
    bool new_entry;          /* próximo dígito inicia novo número */
    bool fresh;              /* nada foi digitado ainda (permite "-5") */
    bool error;
} Calc;

void calc_init(Calc *c);

/* Teclas: 0-9 . , + - x * / = C B (apagar) N (±) % */
void calc_press(Calc *c, char key);

const char *calc_display(const Calc *c);

#endif
