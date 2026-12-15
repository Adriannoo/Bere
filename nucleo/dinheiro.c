#include "dinheiro.h"

#include <ctype.h>
#include <inttypes.h>
#include <math.h>
#include <stdio.h>

// Limite de digitos da parte inteira: 11 digitos (ate R$ 99.999.999.999)
// mantem qualquer conta de preco x margem longe do limite de int64_t.
#define MAX_DIGITOS_INTEIROS 11

bool lerValorDecimal(const char *texto, int64_t *centesimos) {
    if (texto == NULL || centesimos == NULL) return false;

    const char *c = texto;
    while (isspace((unsigned char)*c)) c++;

    int64_t inteiro = 0;
    int digitosInteiros = 0;
    while (isdigit((unsigned char)*c)) {
        if (++digitosInteiros > MAX_DIGITOS_INTEIROS) return false;
        inteiro = inteiro * 10 + (*c - '0');
        c++;
    }

    int64_t fracao = 0;
    int digitosFracao = 0;
    if (*c == ',' || *c == '.') {
        c++;
        while (isdigit((unsigned char)*c)) {
            if (++digitosFracao > 2) return false;
            fracao = fracao * 10 + (*c - '0');
            c++;
        }
        if (digitosFracao == 0) return false; // "10," nao e um valor completo
    }
    if (digitosInteiros == 0 && digitosFracao == 0) return false;
    if (digitosFracao == 1) fracao *= 10; // "0,5" vale 50 centavos

    while (isspace((unsigned char)*c)) c++;
    if (*c != '\0') return false;

    *centesimos = inteiro * 100 + fracao;
    return true;
}

const char *formatarCentavos(Centavos valor, char *buffer, size_t tamanho) {
    // Trabalha com o modulo em unsigned para que o menor int64_t tambem funcione.
    uint64_t modulo = valor < 0 ? (uint64_t)0 - (uint64_t)valor : (uint64_t)valor;
    snprintf(buffer, tamanho, "%s%" PRIu64 ".%02" PRIu64,
             valor < 0 ? "-" : "", modulo / 100, modulo % 100);
    return buffer;
}

Centavos calcularPrecoVenda(Centavos precoCompra, int64_t margemCentesimos) {
    // preco * (100% + margem), com margem em centesimos de ponto percentual (100% = 10000).
    int64_t produto = precoCompra * (10000 + margemCentesimos);
    if (produto >= 0) return (produto + 5000) / 10000;
    return (produto - 5000) / 10000;
}

Centavos centavosDeFloatLegado(float valor) {
    return (Centavos)llround((double)valor * 100.0);
}
