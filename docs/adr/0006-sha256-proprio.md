# 0006. SHA-256 implementado a partir da especificação

**Status:** aceita (etapa 2)

## Contexto
O projeto é C11 puro, sem dependências. A pesquisa propôs copiar uma implementação de domínio público (Brad Conte, `crypto-algorithms`).

## Decisão
Implementar o SHA-256 direto da FIPS 180-4 em `nucleo/sha256.c` (~120 linhas), com API incremental (`iniciar`, `atualizar`, `finalizar`) e saída em hex.

## Consequências
- Nenhum código de terceiros no núcleo; o projeto continua compilando com só um compilador C.
- O risco de errar é coberto pelos vetores oficiais do NIST, pelos limites de preenchimento (55, 56 e 64 bytes) e por um milhão de caracteres entregues em pedaços de tamanhos variados, todos conferidos também com o `hashlib` do Python.
- A corrente gerada pelo programa foi validada por duas implementações independentes: Python e o `crypto.subtle` do navegador.
- **Não** é para uso criptográfico geral: não há proteção contra ataques de tempo, desnecessária aqui.

## Alternativas descartadas
- OpenSSL: dependência pesada e difícil de compilar para WebAssembly.
- Cópia de domínio público: viável, mas exigiria rastrear origem e versão de código alheio.
