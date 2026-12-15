# 0005. Hash encadeado com âncora anotada fora do sistema

**Status:** aceita (etapa 2)

## Contexto
O livro é texto: qualquer pessoa com acesso ao arquivo pode "corrigir" uma venda. Era preciso que alterações fossem **detectáveis**, mesmo sem impedir a edição.

## Decisão
Cada linha termina em `h=SHA-256(conteúdo + ";" + h_anterior)`, com `h_0` = 64 zeros. A auditoria refaz a corrente e aponta a primeira linha que não confere. No fechamento, o sistema mostra o **código de conferência** (8 primeiros caracteres do hash do `FECHAMENTO`), que o operador anota ou fotografa.

## Modelo de ameaça
| Ataque | Detectado por |
|---|---|
| Editar uma linha | hash |
| Apagar ou inserir no meio, trocar a ordem | hash e `seq` |
| Apagar as últimas linhas (truncar) | código de conferência |
| Editar e recalcular a corrente inteira | código de conferência |

## Consequências
- A corrente sozinha não pega truncamento nem recálculo; por isso a âncora fica **fora** do sistema.
- 8 caracteres hex são 32 bits: cerca de 4 bilhões de tentativas para forjar um fechamento com o mesmo código, o que uma GPU faz em minutos variando, por exemplo, um horário. O código protege contra edição casual e erro, não contra um atacante técnico e determinado. Para isso bastaria anotar 16 caracteres (64 bits), ao custo de um código mais chato de copiar.
- Ao abrir, o sistema avisa sobre problemas e continua funcionando: um mercado não pode parar por causa de um arquivo.

## Alternativas descartadas
- HMAC com chave no programa: a chave estaria no mesmo computador do arquivo, então quem edita o livro também recalcula o HMAC.
- Assinatura digital: exigiria gestão de chaves, desproporcional ao contexto.
