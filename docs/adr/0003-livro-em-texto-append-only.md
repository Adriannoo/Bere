# 0003. Livro-caixa em texto, só com acréscimos

**Status:** aceita (etapa 1)

## Contexto
Vendas só existiam na memória da sessão. Fechar o programa apagava o histórico, e não havia como responder "quanto vendi na semana passada?".

## Decisão
Cada operação vira uma linha em `dados/livro.csv`: `seq;data_hora;operador;TIPO;chave=valor...`. O arquivo só cresce; correções são eventos novos (`AJUSTE`), nunca edição de linha. O `seq` é global e o número do recibo é o `seq` da venda.

## Consequências
- Legível em qualquer editor e conferível com ferramentas comuns (`grep`, planilha, Python).
- Campos `chave=valor` deixam o formato evoluir sem quebrar leitores antigos; o cabeçalho `#BERE-LIVRO;v2` versiona o resto.
- Texto ocupa mais que binário; para um mercado, irrelevante.
- Logins com `;`, `=` ou espaço não cabem no formato e são registrados como `usuario_<código>`.

## Alternativas descartadas
- Binário com `struct`: ilegível, frágil entre compiladores e impossível de auditar à mão.
- SQLite: resolveria, mas é dependência grande para um projeto de C puro e esconderia o que se quer mostrar.
