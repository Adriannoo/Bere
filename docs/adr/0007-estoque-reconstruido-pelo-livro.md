# 0007. Livro como fonte da verdade do estoque

**Status:** aceita (etapa 3)

## Contexto
O estoque vive em `produtos.dat`, gravado separado do livro. Com o write-ahead (ADR 0004), os dois podem divergir após uma queda, e um arquivo restaurado de backup antigo também os separa.

## Decisão
O estoque pode ser recalculado a partir do livro (replay): `INVENTARIO` e `PRODUTO_CRIADO` definem o valor, `ITEM` subtrai, `AJUSTE` soma o delta, `PRODUTO_EXCLUIDO` remove. A tela **Conferir estoque** compara livro e cadastro e oferece corrigir o cadastro pelo livro. Uma contagem física vira um evento `AJUSTE`. O mesmo replay, cortado numa data, responde "quanto havia no fim do dia X".

## Consequências
- O cadastro vira um cache do livro; divergências deixam de ser silenciosas.
- Produtos anteriores ao livro entram por um `INVENTARIO` gravado na criação do livro.
- O replay lê o arquivo inteiro; para anos de operação, caberia um `INVENTARIO` periódico como ponto de partida.
- Limite de 256 produtos distintos por reconstrução (array fixo); acima disso, o sistema avisa que a conferência é parcial.

## Alternativas descartadas
- Corrigir o livro pelo cadastro: inverteria a fonte da verdade e apagaria a trilha de auditoria.
