#ifndef SHA256_H
#define SHA256_H

#include <stddef.h>
#include <stdint.h>

// SHA-256 conforme a especificacao NIST FIPS 180-4, em C11 puro.
// Conferido com os vetores de teste oficiais em tests/teste_livro.c.

#define SHA256_TAMANHO 32          // bytes do resumo
#define SHA256_TAMANHO_HEX 65      // 64 caracteres hexadecimais + '\0'

typedef struct {
    uint32_t estado[8];
    uint64_t totalBytes;
    uint8_t bloco[64];
    size_t usados;                 // bytes ja guardados em bloco
} Sha256;

void sha256Iniciar(Sha256 *contexto);
void sha256Atualizar(Sha256 *contexto, const void *dados, size_t tamanho);
void sha256Finalizar(Sha256 *contexto, uint8_t resumo[SHA256_TAMANHO]);

// Atalho: resumo de um bloco de dados em hexadecimal minusculo.
void sha256Hex(const void *dados, size_t tamanho, char hex[SHA256_TAMANHO_HEX]);

#endif
