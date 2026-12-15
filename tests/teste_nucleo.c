// Testes das regras puras do nucleo (dinheiro e regras de negocio).
// Sem framework: cada CHECAR conta uma falha e mostra a linha. O processo
// termina com codigo 1 se algo falhou, que e o que o CTest e a CI conferem.

#include <stdio.h>
#include <string.h>

#include "dinheiro.h"
#include "regras.h"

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

static bool leValor(const char *texto, int64_t esperado) {
    int64_t lido = -1;
    return lerValorDecimal(texto, &lido) && lido == esperado;
}

static bool recusaValor(const char *texto) {
    int64_t lido = 0;
    return !lerValorDecimal(texto, &lido);
}

static bool formataComo(Centavos valor, const char *esperado) {
    char texto[TAMANHO_TEXTO_CENTAVOS];
    return strcmp(formatarCentavos(valor, texto, sizeof texto), esperado) == 0;
}

static void testarLeituraDeValores(void) {
    CHECAR(leValor("49,80", 4980));
    CHECAR(leValor("49.80", 4980));
    CHECAR(leValor("49", 4900));
    CHECAR(leValor("0,5", 50));
    CHECAR(leValor(",05", 5));
    CHECAR(leValor("  100,00 \n", 10000));
    CHECAR(leValor("0", 0));
    CHECAR(leValor("99999999999,99", 9999999999999));

    CHECAR(recusaValor(""));
    CHECAR(recusaValor("   "));
    CHECAR(recusaValor("abc"));
    CHECAR(recusaValor("10,"));
    CHECAR(recusaValor("10,999"));   // mais de duas casas
    CHECAR(recusaValor("-5"));       // sem sinal: valores negativos nao sao digitados
    CHECAR(recusaValor("1.234,56")); // separador de milhar nao e aceito
    CHECAR(recusaValor("12a"));
    CHECAR(recusaValor("100000000000")); // 12 digitos inteiros: grande demais
}

static void testarFormatacao(void) {
    CHECAR(formataComo(4980, "49.80"));
    CHECAR(formataComo(5, "0.05"));
    CHECAR(formataComo(0, "0.00"));
    CHECAR(formataComo(-1230, "-12.30"));
    CHECAR(formataComo(INT64_MIN, "-92233720368547758.08"));
}

static void testarPrecoDeVenda(void) {
    CHECAR(calcularPrecoVenda(1000, 3000) == 1300);  // R$ 10,00 + 30%
    CHECAR(calcularPrecoVenda(999, 3550) == 1354);   // 13,5364... arredonda para 13,54
    CHECAR(calcularPrecoVenda(1, 5000) == 2);        // 1,5 centavo arredonda para cima
    CHECAR(calcularPrecoVenda(1000, 0) == 1000);
    CHECAR(calcularPrecoVenda(0, 3000) == 0);
}

static void testarConversaoLegada(void) {
    CHECAR(centavosDeFloatLegado(49.8f) == 4980);
    CHECAR(centavosDeFloatLegado(0.1f + 0.2f) == 30);
    CHECAR(centavosDeFloatLegado(35.5f) == 3550);
    CHECAR(centavosDeFloatLegado(0.0f) == 0);
}

static void testarPagamentoEmDinheiro(void) {
    Centavos troco;

    Pagamento exato = iniciarPagamento(4980);
    CHECAR(pagarEmDinheiro(&exato, 4980, 0, &troco) == PAGAMENTO_OK);
    CHECAR(troco == 0);
    CHECAR(pagamentoConcluido(&exato));

    Pagamento comTroco = iniciarPagamento(4980);
    CHECAR(pagarEmDinheiro(&comTroco, 5000, 10000, &troco) == PAGAMENTO_OK);
    CHECAR(troco == 20);
    CHECAR(comTroco.pagoDinheiro == 4980); // no caixa fica so o devido

    Pagamento semTroco = iniciarPagamento(4980);
    CHECAR(pagarEmDinheiro(&semTroco, 10000, 1000, &troco) == PAGAMENTO_SEM_TROCO);
    CHECAR(semTroco.pagoDinheiro == 0);    // nada muda quando recusa
    CHECAR(!pagamentoConcluido(&semTroco));

    Pagamento parcial = iniciarPagamento(4980);
    CHECAR(pagarEmDinheiro(&parcial, 2000, 0, &troco) == PAGAMENTO_OK);
    CHECAR(restanteAPagar(&parcial) == 2980);
    CHECAR(!pagamentoConcluido(&parcial));

    Pagamento invalido = iniciarPagamento(4980);
    CHECAR(pagarEmDinheiro(&invalido, 0, 10000, &troco) == PAGAMENTO_VALOR_INVALIDO);
}

static void testarPagamentoNoCartao(void) {
    Pagamento total = iniciarPagamento(4980);
    CHECAR(pagarNoCartao(&total, 0) == PAGAMENTO_OK); // zero paga o restante
    CHECAR(total.pagoCartao == 4980);
    CHECAR(pagamentoConcluido(&total));
    CHECAR(formaDoPagamento(&total) == FORMA_CARTAO);

    Pagamento acima = iniciarPagamento(4980);
    CHECAR(pagarNoCartao(&acima, 4981) == PAGAMENTO_ACIMA_DO_DEVIDO);
    CHECAR(acima.pagoCartao == 0);

    Pagamento quitado = iniciarPagamento(1000);
    CHECAR(pagarNoCartao(&quitado, 1000) == PAGAMENTO_OK);
    CHECAR(pagarNoCartao(&quitado, 0) == PAGAMENTO_VALOR_INVALIDO); // nada mais a pagar
}

static void testarPagamentoMisto(void) {
    Centavos troco;
    Pagamento misto = iniciarPagamento(12350);
    CHECAR(pagarEmDinheiro(&misto, 5000, 0, &troco) == PAGAMENTO_OK);
    CHECAR(pagarNoCartao(&misto, 0) == PAGAMENTO_OK);
    CHECAR(misto.pagoDinheiro == 5000);
    CHECAR(misto.pagoCartao == 7350);
    CHECAR(pagamentoConcluido(&misto));
    CHECAR(formaDoPagamento(&misto) == FORMA_MISTO);
}

static void testarCaixa(void) {
    CHECAR(sangriaPermitida(10000, 5000, 5000));   // fica exatamente no minimo
    CHECAR(!sangriaPermitida(10000, 5001, 5000));  // fica 1 centavo abaixo
    CHECAR(!sangriaPermitida(10000, 0, 5000));
    CHECAR(saldoEsperadoNoFechamento(10000, 4980, 2000) == 12980);
}

static void testarCPF(void) {
    CHECAR(validarCPF("529.982.247-25"));
    CHECAR(validarCPF("52998224725"));
    CHECAR(!validarCPF("529.982.247-24"));  // digito verificador errado
    CHECAR(!validarCPF("111.111.111-11"));  // todos iguais
    CHECAR(!validarCPF("529.982.247-2"));   // faltando digito
    CHECAR(!validarCPF("529 982 247 25"));  // caractere invalido
    CHECAR(!validarCPF(""));
}

int main(void) {
    testarLeituraDeValores();
    testarFormatacao();
    testarPrecoDeVenda();
    testarConversaoLegada();
    testarPagamentoEmDinheiro();
    testarPagamentoNoCartao();
    testarPagamentoMisto();
    testarCaixa();
    testarCPF();

    printf("%d checagens, %d falhas\n", checagens, falhas);
    return falhas == 0 ? 0 : 1;
}
