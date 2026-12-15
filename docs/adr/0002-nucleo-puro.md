# 0002. Regras num núcleo puro

**Status:** aceita (etapa 0)

## Contexto
`bere_4.c` misturava menus, `scanf`, arquivos e regras de negócio. Nada podia ser testado sem simular um usuário digitando.

## Decisão
Regras ficam em `nucleo/` (`dinheiro`, `regras`, `livro`, `sha256`): funções que recebem dados e devolvem resultados, sem ler teclado, imprimir ou abrir arquivos. A interface e a persistência ficam em `bere_4.c` e `plataforma.c`.

## Consequências
- 271 checagens rodam em milissegundos, com sanitizers, em Linux, Windows e WebAssembly.
- A versão web reaproveitou o núcleo sem nenhuma mudança.
- Exige disciplina: toda regra nova nasce no núcleo, com teste, antes de ganhar menu.

## Alternativas descartadas
- Framework de testes (Unity, CMocka): a macro `CHECAR` em `tests/teste.h` basta e não adiciona dependência.
