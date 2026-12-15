# 0001. Dinheiro em centavos inteiros

**Status:** aceita (etapa 0)

## Contexto
A versão original guardava preços e saldos em `float`. Somas como `0.1 + 0.2` não são exatas em binário, e o erro se acumula em troco, sangria e fechamento: o caixa podia "sobrar" ou "faltar" centavos sem ninguém ter errado.

## Decisão
Todo valor monetário é `Centavos` (`int64_t`). A leitura aceita vírgula ou ponto e no máximo 2 casas (`lerValorDecimal`). A formatação é feita só na exibição (`formatarCentavos`). O preço de venda é `compra × (100 + margem)`, com arredondamento meio-para-cima feito em inteiros.

## Consequências
- Somas e comparações exatas: diferença de fechamento é zero quando tem de ser zero.
- O arquivo binário antigo de produtos (com `float`) precisou de migração: cabeçalho `BERE` + versão, conversão única e testada.
- `int64_t` cobre até 92 quatrilhões de reais; a leitura limita a 11 dígitos inteiros para nunca chegar perto.

## Alternativas descartadas
- `double`: só adia o problema.
- Decimal de biblioteca: dependência a mais para algo que inteiros resolvem.
