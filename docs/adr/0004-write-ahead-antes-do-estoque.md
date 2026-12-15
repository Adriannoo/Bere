# 0004. Gravar no livro antes de mexer no estoque

**Status:** aceita (etapa 1)

## Contexto
Uma venda muda três coisas: livro, estoque e caixa. Se o programa cair no meio, alguma delas fica para trás. A pergunta é qual delas deve ser a verdade.

## Decisão
Write-ahead: a venda (linha `VENDA` + uma linha `ITEM` por produto) é formatada inteira, gravada de uma vez e forçada ao disco (`fflush` + `_commit`/`fsync`) **antes** de emitir o recibo e baixar o estoque. Se a gravação falha, a venda é cancelada e o dinheiro devolvido ao estado anterior. O `seq` só avança depois de gravar.

## Consequências
- Queda depois da gravação: o livro tem a venda e o estoque pode estar atrasado. A etapa 3 detecta e corrige isso pelo livro.
- Queda durante a gravação: a última linha pode ficar cortada. Ao abrir, o sistema completa a quebra de linha e a auditoria aponta a linha ilegível.
- Cada venda custa uma sincronização de disco; para o volume de um caixa, imperceptível.

## Alternativas descartadas
- Estoque primeiro: uma queda deixaria mercadoria baixada sem venda registrada, o pior caso para auditoria.
- Transação com arquivo temporário e `rename` por venda: robusto, mas reescreveria o livro inteiro a cada venda.
