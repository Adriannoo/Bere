#ifndef TESTE_H
#define TESTE_H

// Mini framework de testes: cada CHECAR conta uma falha e mostra a linha.
// O main termina com FIM_DOS_TESTES(), que devolve 1 se algo falhou
// (e o que o CTest e a CI conferem).

#include <stdio.h>

static int falhas = 0;
static int checagens = 0;

#define CHECAR(condicao)                                                    \
    do {                                                                    \
        checagens++;                                                        \
        if (!(condicao)) {                                                  \
            falhas++;                                                       \
            fprintf(stderr, "FALHOU %s:%d: %s\n", __FILE__, __LINE__, #condicao); \
        }                                                                   \
    } while (0)

#define FIM_DOS_TESTES()                                                    \
    (printf("%d checagens, %d falhas\n", checagens, falhas), falhas == 0 ? 0 : 1)

#endif
