#include "sha256.h"

#include <string.h>

// Constantes K: 32 primeiros bits das partes fracionarias das raizes cubicas
// dos 64 primeiros numeros primos (FIPS 180-4, secao 4.2.2).
static const uint32_t K[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
};

static uint32_t rotacionar(uint32_t x, unsigned n) {
    return (x >> n) | (x << (32u - n));
}

// Processa um bloco de 64 bytes (FIPS 180-4, secao 6.2.2)
static void processarBloco(uint32_t estado[8], const uint8_t bloco[64]) {
    uint32_t w[64];
    for (int t = 0; t < 16; t++) { // bytes em big-endian
        w[t] = (uint32_t)bloco[4 * t] << 24 | (uint32_t)bloco[4 * t + 1] << 16
             | (uint32_t)bloco[4 * t + 2] << 8 | (uint32_t)bloco[4 * t + 3];
    }
    for (int t = 16; t < 64; t++) {
        uint32_t s0 = rotacionar(w[t - 15], 7) ^ rotacionar(w[t - 15], 18) ^ (w[t - 15] >> 3);
        uint32_t s1 = rotacionar(w[t - 2], 17) ^ rotacionar(w[t - 2], 19) ^ (w[t - 2] >> 10);
        w[t] = w[t - 16] + s0 + w[t - 7] + s1;
    }

    uint32_t a = estado[0], b = estado[1], c = estado[2], d = estado[3];
    uint32_t e = estado[4], f = estado[5], g = estado[6], h = estado[7];
    for (int t = 0; t < 64; t++) {
        uint32_t S1 = rotacionar(e, 6) ^ rotacionar(e, 11) ^ rotacionar(e, 25);
        uint32_t escolha = (e & f) ^ (~e & g);
        uint32_t t1 = h + S1 + escolha + K[t] + w[t];
        uint32_t S0 = rotacionar(a, 2) ^ rotacionar(a, 13) ^ rotacionar(a, 22);
        uint32_t maioria = (a & b) ^ (a & c) ^ (b & c);
        uint32_t t2 = S0 + maioria;
        h = g; g = f; f = e; e = d + t1;
        d = c; c = b; b = a; a = t1 + t2;
    }
    estado[0] += a; estado[1] += b; estado[2] += c; estado[3] += d;
    estado[4] += e; estado[5] += f; estado[6] += g; estado[7] += h;
}

void sha256Iniciar(Sha256 *contexto) {
    // Valores iniciais H(0): raizes quadradas dos 8 primeiros primos (secao 5.3.3)
    static const uint32_t inicial[8] = {
        0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
        0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19
    };
    memcpy(contexto->estado, inicial, sizeof inicial);
    contexto->totalBytes = 0;
    contexto->usados = 0;
}

void sha256Atualizar(Sha256 *contexto, const void *dados, size_t tamanho) {
    const uint8_t *bytes = dados;
    contexto->totalBytes += tamanho;
    while (tamanho > 0) {
        size_t cabe = 64 - contexto->usados;
        size_t copiar = tamanho < cabe ? tamanho : cabe;
        memcpy(contexto->bloco + contexto->usados, bytes, copiar);
        contexto->usados += copiar;
        bytes += copiar;
        tamanho -= copiar;
        if (contexto->usados == 64) {
            processarBloco(contexto->estado, contexto->bloco);
            contexto->usados = 0;
        }
    }
}

void sha256Finalizar(Sha256 *contexto, uint8_t resumo[SHA256_TAMANHO]) {
    // Preenchimento: bit 1, zeros, e o tamanho da mensagem em bits nos 8 bytes finais
    uint64_t totalBits = contexto->totalBytes * 8u;
    uint8_t um = 0x80, zero = 0x00;
    sha256Atualizar(contexto, &um, 1);
    while (contexto->usados != 56) sha256Atualizar(contexto, &zero, 1);
    uint8_t tamanho[8];
    for (int i = 0; i < 8; i++) tamanho[i] = (uint8_t)(totalBits >> (56 - 8 * i));
    sha256Atualizar(contexto, tamanho, 8);

    for (int i = 0; i < 8; i++) {
        resumo[4 * i]     = (uint8_t)(contexto->estado[i] >> 24);
        resumo[4 * i + 1] = (uint8_t)(contexto->estado[i] >> 16);
        resumo[4 * i + 2] = (uint8_t)(contexto->estado[i] >> 8);
        resumo[4 * i + 3] = (uint8_t)(contexto->estado[i]);
    }
}

void sha256Hex(const void *dados, size_t tamanho, char hex[SHA256_TAMANHO_HEX]) {
    static const char digitos[] = "0123456789abcdef";
    uint8_t resumo[SHA256_TAMANHO];
    Sha256 contexto;
    sha256Iniciar(&contexto);
    sha256Atualizar(&contexto, dados, tamanho);
    sha256Finalizar(&contexto, resumo);
    for (int i = 0; i < SHA256_TAMANHO; i++) {
        hex[2 * i] = digitos[resumo[i] >> 4];
        hex[2 * i + 1] = digitos[resumo[i] & 0x0f];
    }
    hex[64] = '\0';
}
