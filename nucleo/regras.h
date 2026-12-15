#ifndef REGRAS_H
#define REGRAS_H

#include <stdbool.h>
#include "dinheiro.h"

// Regras de negocio puras: nao leem teclado, nao imprimem e nao acessam arquivos.
// Por isso podem ser testadas isoladamente (ver tests/teste_nucleo.c).

// ---- Pagamento de uma venda ----

typedef struct {
    Centavos total;
    Centavos pagoDinheiro;
    Centavos pagoCartao;
} Pagamento;

typedef enum {
    PAGAMENTO_OK,
    PAGAMENTO_VALOR_INVALIDO,  // valor menor ou igual a zero
    PAGAMENTO_SEM_TROCO,       // o caixa nao tem dinheiro para o troco
    PAGAMENTO_ACIMA_DO_DEVIDO  // cartao nao pode passar do restante
} ResultadoPagamento;

typedef enum {
    FORMA_DINHEIRO,
    FORMA_CARTAO,
    FORMA_MISTO
} FormaPagamento;

Pagamento iniciarPagamento(Centavos total);
Centavos restanteAPagar(const Pagamento *pagamento);
bool pagamentoConcluido(const Pagamento *pagamento);

// Dinheiro: se o valor recebido cobre o restante, calcula o troco e exige que o
// caixa tenha esse troco. Se nao cobre, abate o valor recebido do restante.
ResultadoPagamento pagarEmDinheiro(Pagamento *pagamento, Centavos recebido,
                                   Centavos saldoCaixa, Centavos *troco);

// Cartao: valor zero significa "pagar todo o restante".
ResultadoPagamento pagarNoCartao(Pagamento *pagamento, Centavos valor);

FormaPagamento formaDoPagamento(const Pagamento *pagamento);

// ---- Caixa ----

// A sangria so e permitida se o caixa continuar com pelo menos o saldo minimo.
bool sangriaPermitida(Centavos saldoCaixa, Centavos valorRetirada, Centavos saldoMinimo);

// Dinheiro que deveria estar na gaveta no fechamento.
Centavos saldoEsperadoNoFechamento(Centavos abertura, Centavos recebidoEmDinheiro,
                                   Centavos sangrias);

// ---- Validacoes ----

// CPF com ou sem pontuacao (XXX.XXX.XXX-XX), conferindo os digitos verificadores.
bool validarCPF(const char *cpf);

#endif
