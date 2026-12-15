// SHA-256 conferido com os vetores oficiais do NIST (FIPS 180-4, exemplos do CSRC).

#include <stdbool.h>
#include <string.h>

#include "sha256.h"
#include "teste.h"

static bool resumoDe(const char *texto, const char *esperado) {
    char hex[SHA256_TAMANHO_HEX];
    sha256Hex(texto, strlen(texto), hex);
    return strcmp(hex, esperado) == 0;
}

int main(void) {
    CHECAR(resumoDe("", "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"));
    CHECAR(resumoDe("abc", "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));
    CHECAR(resumoDe("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq",
                    "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1"));
    CHECAR(resumoDe("abcdefghbcdefghicdefghijdefghijkefghijklfghijklmghijklmnhijklmnoijklmnopjklmnopqklmnopqrlmnopqrsmnopqrstnopqrstu",
                    "cf5b16a778af8380036ce59e7b0492370b249b11e8f07a51afac45037afee9d1"));

    // Um milhao de 'a', alimentado em pedacos de tamanhos diferentes:
    // confere tambem a montagem dos blocos entre chamadas de sha256Atualizar.
    static char pedaco[1000];
    memset(pedaco, 'a', sizeof pedaco);
    Sha256 contexto;
    sha256Iniciar(&contexto);
    size_t restante = 1000000, passo = 1;
    while (restante > 0) {
        size_t n = passo < restante ? passo : restante;
        sha256Atualizar(&contexto, pedaco, n);
        restante -= n;
        passo = passo % 997 + 1;
    }
    uint8_t resumo[SHA256_TAMANHO];
    sha256Finalizar(&contexto, resumo);
    static const uint8_t milhaoDeA[SHA256_TAMANHO] = {
        0xcd, 0xc7, 0x6e, 0x5c, 0x99, 0x14, 0xfb, 0x92, 0x81, 0xa1, 0xc7, 0xe2, 0x84, 0xd7, 0x3e, 0x67,
        0xf1, 0x80, 0x9a, 0x48, 0xa4, 0x97, 0x20, 0x0e, 0x04, 0x6d, 0x39, 0xcc, 0xc7, 0x11, 0x2c, 0xd0
    };
    CHECAR(memcmp(resumo, milhaoDeA, SHA256_TAMANHO) == 0);

    // Mensagens de 55, 56 e 64 bytes: os limites do preenchimento
    char texto[65];
    memset(texto, 'a', 64);
    texto[55] = '\0';
    CHECAR(resumoDe(texto, "9f4390f8d30c2dd92ec9f095b65e2b9ae9b0a925a5258e241c9f1e910f734318"));
    texto[55] = 'a'; texto[56] = '\0';
    CHECAR(resumoDe(texto, "b35439a4ac6f0948b6d6f9e3c6af0f5f590ce20f1bde7090ef7970686ec6738a"));
    texto[56] = 'a'; texto[64] = '\0';
    CHECAR(resumoDe(texto, "ffe054fe7ae0cb6dc65c3af9b61d5209f439851db43d0ba5997337df154668eb"));

    return FIM_DOS_TESTES();
}
