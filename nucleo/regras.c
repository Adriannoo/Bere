#include "regras.h"

#include <ctype.h>

Pagamento iniciarPagamento(Centavos total) {
    Pagamento pagamento = { total, 0, 0 };
    return pagamento;
}

Centavos restanteAPagar(const Pagamento *pagamento) {
    return pagamento->total - pagamento->pagoDinheiro - pagamento->pagoCartao;
}

bool pagamentoConcluido(const Pagamento *pagamento) {
    return restanteAPagar(pagamento) <= 0;
}

ResultadoPagamento pagarEmDinheiro(Pagamento *pagamento, Centavos recebido,
                                   Centavos saldoCaixa, Centavos *troco) {
    *troco = 0;
    if (recebido <= 0) return PAGAMENTO_VALOR_INVALIDO;

    Centavos restante = restanteAPagar(pagamento);
    if (recebido >= restante) {
        Centavos trocoNecessario = recebido - restante;
        if (trocoNecessario > saldoCaixa) return PAGAMENTO_SEM_TROCO;
        *troco = trocoNecessario;
        pagamento->pagoDinheiro += restante; // o troco volta ao cliente, fica no caixa so o devido
    } else {
        pagamento->pagoDinheiro += recebido;
    }
    return PAGAMENTO_OK;
}

ResultadoPagamento pagarNoCartao(Pagamento *pagamento, Centavos valor) {
    Centavos restante = restanteAPagar(pagamento);
    if (valor < 0) return PAGAMENTO_VALOR_INVALIDO;
    if (valor == 0) valor = restante;
    if (valor <= 0) return PAGAMENTO_VALOR_INVALIDO;
    if (valor > restante) return PAGAMENTO_ACIMA_DO_DEVIDO;
    pagamento->pagoCartao += valor;
    return PAGAMENTO_OK;
}

FormaPagamento formaDoPagamento(const Pagamento *pagamento) {
    if (pagamento->pagoDinheiro > 0 && pagamento->pagoCartao > 0) return FORMA_MISTO;
    if (pagamento->pagoDinheiro > 0) return FORMA_DINHEIRO;
    return FORMA_CARTAO;
}

bool sangriaPermitida(Centavos saldoCaixa, Centavos valorRetirada, Centavos saldoMinimo) {
    if (valorRetirada <= 0) return false;
    return saldoCaixa - valorRetirada >= saldoMinimo;
}

Centavos saldoEsperadoNoFechamento(Centavos abertura, Centavos recebidoEmDinheiro,
                                   Centavos sangrias) {
    return abertura + recebidoEmDinheiro - sangrias;
}

bool validarCPF(const char *cpf) {
    char digitos[12];
    int quantidade = 0;
    for (int i = 0; cpf[i] != '\0'; i++) {
        unsigned char caractere = (unsigned char)cpf[i];
        if (isdigit(caractere)) {
            if (quantidade == 11) return false;
            digitos[quantidade++] = (char)caractere;
        } else if (caractere != '.' && caractere != '-') {
            return false;
        }
    }
    if (quantidade != 11) return false;

    bool iguais = true; // 000.000.000-00, 111.111.111-11... passam na conta, mas sao invalidos
    for (int i = 1; i < 11; i++) {
        if (digitos[i] != digitos[0]) iguais = false;
    }
    if (iguais) return false;

    for (int tamanho = 9; tamanho <= 10; tamanho++) {
        int soma = 0;
        for (int i = 0; i < tamanho; i++) soma += (digitos[i] - '0') * (tamanho + 1 - i);
        int verificador = (soma * 10) % 11;
        if (verificador == 10) verificador = 0;
        if (digitos[tamanho] - '0' != verificador) return false;
    }
    return true;
}
