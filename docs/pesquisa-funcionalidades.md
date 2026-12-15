# Pesquisa: livro-caixa, auditoria, rebobinar estoque e versão web

Estudo técnico para implementar quatro funcionalidades na Bere:

1. Diário de vendas persistente.
2. Livro-caixa à prova de adulteração (hash encadeado).
3. Rebobinar o estoque a partir do diário.
4. A Bere rodando no navegador (WebAssembly).

As três primeiras compartilham **um único arquivo de eventos**. A quarta reaproveita o mesmo código compilado para a web.

## 1. Situação atual do código

| Ponto | Onde | Consequência |
|---|---|---|
| Valores em `float` | `menu_pagamento`, `retiradaCaixa`, `Produto`, `ItemVenda` | Arredondamento: o código já compensa com `0.01f` em três lugares. Hash sobre `float` não é determinístico. |
| Vendas só em memória | `totalVendas`, `numVendas*`, `proximoNumeroVenda` | Fechou o programa, perdeu o histórico. O recibo volta a `#1` a cada fechamento. |
| Estoque muda em um só lugar | `menu_pagamento`, linhas do laço "Atualiza o estoque" | Facilita o replay: só existem estoque inicial (cadastro) e saída (venda). |
| Log em texto livre | `registrarLog` | Não grava o operador, não é estruturado, não tem como validar. |
| Venda não liga ao cliente | `menu_novaVenda` | O cadastro de clientes não é usado nas vendas. |
| Lógica misturada com `scanf`/`printf` | todo `bere_4.c` | Impede testes automatizados e complica a versão web. |

## 2. Base necessária (antes das quatro ideias)

### 2.1 Dinheiro em centavos

- Tipo: `int64_t` em centavos (`typedef int64_t Centavos;`).
- Entrada: ler o texto digitado e converter `"49,80"` ou `"49.80"` para `4980`, sem passar por `float`. Função pura `bool lerCentavos(const char *texto, Centavos *saida)`.
- Saída: `exibirValor` passa a receber `Centavos` e formata `R$ 49,80`.
- Arquivos `.dat` existentes guardam `float`. Migração: na primeira leitura com o novo formato, converter com `llround(valor * 100)` e regravar. Adicionar um campo de versão no início do arquivo para não converter duas vezes.

### 2.2 Separar o núcleo da interface

```text
nucleo/              # regras puras: sem printf, scanf nem arquivos
├── dinheiro.c       # centavos, leitura e formatação (etapa 0)
├── regras.c         # pagamento, troco, sangria, fechamento, CPF (etapa 0)
├── livro.c          # formato da linha, hash, auditoria, replay (etapas 1 a 3)
└── sha256.c         # implementação de terceiros (domínio público, etapa 2)
bere_4.c             # menus de terminal e persistência
tests/               # testes do núcleo
```

Separar também persistência e interface em arquivos próprios fica para quando o `bere_4.c` precisar crescer; na etapa 0 o ganho principal é tirar as regras dele.

Isso faz duas coisas ao mesmo tempo: permite testar as regras e permite compilar a mesma lógica para a web.

### 2.3 Testes e CI

- Sem framework: um `tests/teste.h` com uma macro `CHECAR(cond)` que conta falhas, executado pelo CTest (`enable_testing()` + `add_test`).
- CI no GitHub Actions: compilar com `-Wall -Wextra -Wpedantic -Werror` em Ubuntu (gcc) e Windows (MinGW), rodar os testes.
- Antes disso, corrigir `S_IFDIR` em `plataforma.c` (usar `S_ISDIR`), que hoje quebra a compilação no Linux.

## 3. Ideia 1: diário de vendas (o livro)

### 3.1 Formato

Um arquivo de texto, `dados/livro.csv`, **só de acréscimo** (append-only). Texto em vez de binário porque:

- dá para ler e auditar com qualquer editor;
- não depende de padding de `struct`, tamanho de `int` ou ordem de bytes;
- é o formato que o hash vai proteger, então precisa ser exatamente reproduzível.

```text
seq;data_hora;operador;tipo;dados;hash_anterior;hash
1;2026-12-15T08:02:11;admin;ABERTURA;valor=10000;0000…0000;9f3a…
2;2026-12-15T08:17:40;maria;VENDA;venda=2;cliente=0;dinheiro=4980;cartao=0;total=4980;9f3a…;41be…
3;2026-12-15T08:17:40;maria;ITEM;venda=2;produto=7;qtd=2;unit=2490;41be…;c07d…
4;2026-12-15T11:05:02;admin;SANGRIA;valor=2000;c07d…;5e10…
5;2026-12-15T18:30:00;admin;FECHAMENTO;esperado=24930;apurado=24930;5e10…;d24c…
```

Tipos de evento: `ABERTURA`, `VENDA`, `ITEM`, `SANGRIA`, `FECHAMENTO`, `PRODUTO_CRIADO`, `PRODUTO_EXCLUIDO`, `INVENTARIO` (fotografia inicial, ver 5.2) e `AJUSTE` (correção feita pelo administrador).

**Implementado na etapa 1** (formato `#BERE-LIVRO;v1`, sem hash; na etapa 2 ele passou a `v2`, ver 4.4):

```text
#BERE-LIVRO;v1
1;2026-12-15T08:00:00;admin;PRODUTO_CRIADO;produto=1;estoque=10;preco=1355
2;2026-12-15T08:02:11;admin;ABERTURA;valor=10000
3;2026-12-15T08:17:40;maria;VENDA;dinheiro=2710;cartao=0;total=2710;itens=1
4;2026-12-15T08:17:40;maria;ITEM;venda=3;produto=1;qtd=2;unit=1355
5;2026-12-15T11:05:02;admin;SANGRIA;valor=6000;saldo=6710
6;2026-12-15T18:30:00;admin;FECHAMENTO;esperado=6710;apurado=6710;diferenca=0
```

O campo `cliente` ficou de fora: a venda ainda não pede o cliente. `AJUSTE` entra na etapa 3.

Regras do formato:

- Data em ISO 8601 (`AAAA-MM-DDTHH:MM:SS`): ordena como texto, então filtrar por período é comparar strings.
- Só números inteiros e códigos. Nada de nome de produto nem CPF: o nome está no cadastro, e CPF em log é dado pessoal sem necessidade (LGPD, princípio da minimização). O cliente entra pelo código.
- Separador `;` e fim de linha `\n` sempre, inclusive no Windows (abrir com `"ab"` para o runtime não trocar por `\r\n`).
- `seq` é global e nunca volta a 1. O número do recibo passa a ser o `seq` da linha `VENDA`, então o recibo #2 de hoje nunca colide com o #2 de amanhã.
- `operador` vem de `usuarioLogado.login`. Validar no cadastro que o login não tem `;` nem espaço.

### 3.2 Gravação segura

Ordem dentro de `menu_pagamento`, depois do pagamento aprovado:

1. Montar em memória a linha `VENDA` e todas as linhas `ITEM`.
2. Gravar tudo no livro de uma vez.
3. `fflush` e depois `fsync` (Linux) ou `_commit(_fileno(fp))` (Windows). O `fflush` sozinho só entrega ao sistema operacional, que decide quando gravar no disco.
4. Só então baixar o estoque e chamar `salvarProdutos()`.

Esse é o padrão *write-ahead log*: se o programa cair entre os passos 3 e 4, o livro diz a verdade e o replay (ideia 4) mostra e corrige a diferença. Se a gravação do passo 2 falhar, a venda é cancelada antes de mexer no estoque.

### 3.3 Relatório por período

`Relatorios → Vendas por periodo`: pede data inicial e final, percorre o arquivo linha a linha (sem carregar tudo na memória), soma as linhas `VENDA` no intervalo e mostra o total, a quantidade, o valor por forma de pagamento e o ticket médio. Bônus barato: os 5 produtos mais vendidos, somando as linhas `ITEM`.

## 4. Ideia 3: livro-caixa à prova de adulteração

### 4.1 Como funciona

```text
hash[n] = SHA-256( conteudo_da_linha[n] + ";" + hash[n-1] )
hash[0] = 64 zeros
```

`conteudo_da_linha` é a linha sem as duas colunas de hash. Como só há inteiros e texto fixo, a mesma linha produz sempre o mesmo hash, em qualquer máquina. É por isso que a base 2.1 vem antes: um `float` formatado pode sair diferente.

A auditoria (`Relatorios → Auditar livro-caixa`) relê o arquivo do início, recalcula cada hash e para na primeira linha em que o valor não bate. De quebra, recalcula o saldo do caixa e confere com o `FECHAMENTO`.

### 4.2 O que isso protege, e o que não protege

Ser honesto aqui vale mais em entrevista do que prometer segurança total.

| Ataque | Só hash encadeado | Com âncora no fechamento |
|---|---|---|
| Editar uma linha no meio | detecta | detecta |
| Apagar uma linha no meio | detecta (seq e hash quebram) | detecta |
| Apagar as últimas linhas (truncamento) | **não detecta** | detecta |
| Editar e recalcular a corrente inteira | **não detecta** | detecta |

O hash encadeado puro só detecta erro e edição descuidada: quem tem o arquivo e conhece o algoritmo pode recalcular tudo. A literatura de logs seguros (Schneier e Kelsey, 1999) resolve isso com MAC com chave que evolui a cada entrada, e trabalhos posteriores mostram que mesmo esses esquemas sofrem truncamento das últimas linhas.

Solução proposta, simples e sem chave guardada no disco: uma **âncora externa**. No fechamento do caixa, a tela mostra os 8 primeiros caracteres do hash da linha `FECHAMENTO` como "código de conferência". O administrador anota ou fotografa. Na auditoria, ele digita o código do dia, e o sistema confirma que a corrente até ali bate. Para fraudar, seria preciso alterar também o papel ou a foto. É o mesmo princípio de publicar o hash de um bloco fora do sistema.

Evolução opcional, só se quiser ir além: HMAC-SHA-256 com chave derivada de uma senha digitada pelo administrador na abertura (não gravada).

### 4.3 SHA-256 em C

- Proposta inicial: usar a implementação de Brad Conte (`crypto-algorithms`), em domínio público.
- **Decisão na etapa 2:** implementar direto da especificação FIPS 180-4 em `nucleo/sha256.c` (~120 linhas), sem trazer código de fora. O risco de errar é coberto pelos vetores oficiais, incluindo os limites de preenchimento (55, 56 e 64 bytes) e um milhão de caracteres entregues em pedaços de tamanhos variados, todos conferidos também com o `hashlib` do Python.
- Testes com os vetores oficiais do NIST (FIPS 180-4), por exemplo:
  `SHA-256("abc") = ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad`.

### 4.4 Implementado na etapa 2

- Formato `#BERE-LIVRO;v2`: cada linha termina em `;h=<64 hex>`. Guardar só o hash da própria linha basta, porque o da anterior está na linha de cima. Isso economiza 64 caracteres por linha em relação à proposta com `hash_anterior`.
- Regra de sequência: o `seq` precisa ser **maior** que o da linha anterior. Remoção e inserção são pegas pelo hash.
- Ao abrir, o sistema audita a corrente e avisa se houver problema, mas continua funcionando: as próximas linhas se encadeiam à última linha legível.
- Um livro `v1` é convertido ao abrir (o original fica em `livro.csv.v1.bak`).
- Código de conferência: os 8 primeiros caracteres do hash da linha `FECHAMENTO`, mostrados ao fechar o caixa.
- A auditoria também refaz o caixa (abertura + dinheiro − sangrias) e compara com o `esperado` de cada fechamento.

### 4.5 Testes do livro

- Gravar 5 eventos, auditar → OK.
- Mudar um dígito da linha 2 → a auditoria aponta a linha 2.
- Apagar a linha 3 → a auditoria aponta a quebra de `seq`.
- Truncar e informar a âncora antiga → a auditoria acusa.

## 5. Ideia 4: rebobinar o estoque

### 5.1 Algoritmo

1. Começar com o estoque zerado para todos os códigos.
2. Ler o livro em ordem:
   - `INVENTARIO` e `PRODUTO_CRIADO`: definem o estoque inicial do produto;
   - `ITEM`: subtrai a quantidade;
   - `AJUSTE`: soma ou subtrai;
   - `PRODUTO_EXCLUIDO`: remove o produto.
3. Comparar com `produtos.dat` e listar `produto | esperado pelo livro | no cadastro | diferença`.

Custo O(eventos × produtos) com a lista encadeada que já existe: para um mercado pequeno é instantâneo e não pede estrutura nova.

Variação útil: **"estoque em uma data"**. É o mesmo replay, parando na data pedida.

### 5.2 Dados que já existem

O sistema já tem produtos com estoque antes do livro existir. Na primeira execução da versão nova, gravar um `INVENTARIO` por produto com o estoque atual. Esse é o ponto de partida do replay.

### 5.3 Divergência

Se o replay e o cadastro discordarem, só o administrador pode escolher "corrigir pelo livro". A correção grava um `AJUSTE` no próprio livro, então nada some sem rastro. Hoje não existe entrada de mercadoria. Quando existir, ela vira mais um tipo de evento (`ENTRADA`), sem mudar o algoritmo.

### 5.4 Implementado na etapa 3

- `nucleo/livro.c`: `ReconstrucaoEstoque` com `iniciarReconstrucao`, `aplicarNaReconstrucao` e `estoqueReconstruido`, puro e testado.
- **Relatórios → Conferir estoque pelo livro** (administrador): tabela `livro × cadastro × diferença`; produtos fora do livro aparecem como `fora`.
- Divergência: "corrigir o cadastro pelo livro" ajusta o cadastro e registra no log de texto. O livro não muda, porque já estava certo.
- Contagem física: grava `AJUSTE;produto;delta;estoque` no livro e atualiza o cadastro. Também serve como entrada de mercadoria até existir um evento `ENTRADA`.
- Estoque em uma data: o mesmo replay, ignorando eventos depois do fim do dia informado.

## 6. Ideia 5: a Bere no navegador

### 6.1 Caminhos possíveis

| Caminho | Como | Prós | Contras |
|---|---|---|---|
| **A. Terminal no navegador** | Emscripten + xterm.js + `xterm-pty`, com Asyncify | Mostra a Bere real, com os mesmos menus. Quase nenhuma mudança no código. | `xterm-pty` depende de detalhes internos do Emscripten (validado na 3.1.47): fixar a versão. Asyncify aumenta o `.wasm`. |
| B. Igual ao A com JSPI | Trocar Asyncify por JSPI | Sem aumento de tamanho. Deixou de ser experimental no Emscripten. | Suporte bom no Chrome, incerto em outros navegadores: precisa de detecção e fallback. |
| C. Núcleo em WASM + tela HTML | Exportar só o núcleo; telas em HTML/JS | Melhor experiência de uso | Reescrever a interface. Deixa de ser "um programa C". |

**Recomendação:** caminho A. O `scanf` puro do Emscripten abre a caixa `prompt()` do navegador a cada leitura, e o `xterm-pty` existe justamente para isso. O `limparTela` já usa códigos ANSI no ramo não-Windows, que o xterm.js entende.

### 6.2 Dados na demonstração

- Por padrão o Emscripten usa MEMFS: os arquivos vivem na memória e somem ao recarregar. **Para uma demo isso é bom**: cada visitante começa do zero.
- Pré-carregar uma pasta `demo/dados` com produtos fictícios (`--preload-file demo/dados@/dados`), gerada por um script no build. Nunca a pasta `dados/` real.
- A senha da demo aparece na própria página. Ela existe só na build web (`#ifdef BERE_DEMO`), nunca na versão de terminal.
- Persistência entre visitas (IDBFS com `FS.syncfs`, ou OPFS) fica como extra. Há relato recente de lentidão ao combinar Asyncify com IDBFS.

### 6.3 Publicação

- Workflow do GitHub Actions: `setup-emsdk` (versão fixa) → `emcmake cmake` → `cmake --build` → `actions/upload-pages-artifact` → `actions/deploy-pages`.
- O job de deploy precisa das permissões `pages: write` e `id-token: write`.
- Ativar o GitHub Pages no repositório é configuração da conta: fica com o dono do repositório.
- No README e no portfólio: um botão "Testar no navegador".

### 6.4 Implementado na etapa 4

- **Caminho escolhido:** Emscripten 7.0.5 + Asyncify + xterm.js 6 + xterm-pty 0.13. O programa roda na thread principal; Asyncify pausa o `fgets`/`scanf` sem travar a página. A alternativa com pthreads exigiria os cabeçalhos COOP/COEP, que o GitHub Pages não envia.
- **Mudanças no C:** `emscripten_sleep` em `aguardarSegundos`, stdout sem buffer no navegador e silêncio para "arquivo não existe" na primeira execução (vale também no terminal). Cores e limpeza de tela já usavam ANSI fora do Windows.
- **Dados:** MEMFS, sem dados pré-carregados. O visitante cria a senha do `admin` e segue os passos da página. Um botão baixa o `livro.csv` gerado para ser conferido fora.
- **Tamanho:** cerca de 140 KB de `.wasm` e 66 KB de JavaScript.
- **Cadeia de dependências:** xterm.js e xterm-pty ficam em `web/vendor/` (com as licenças), sem CDN. A página declara uma CSP que só aceita recursos do próprio site e não tem script inline. A action de terceiros (`setup-emsdk`) é fixada por commit, e a permissão de escrita do Pages fica só no job de deploy. Esses pontos foram apontados pelo SonarCloud no PR da etapa. A CSP mantém `'unsafe-inline'` só em `style-src`, porque o xterm.js cria estilos dinâmicos (fonte e dimensões do terminal) e a página quebra sem isso (testado). Scripts continuam restritos ao próprio site. O risco que sobra é injeção de CSS, sem execução de código.
- **CI:** um job compila tudo com Emscripten e roda os três testes em WebAssembly no Node. O workflow `pages.yml` publica a cada atualização da `main`.
- **Verificado no navegador:** primeira senha, login, abertura e fechamento de caixa, código de conferência, auditoria com o código e conferência da corrente baixada usando o `crypto.subtle` do navegador.

## 7. Ordem de implementação

Cada etapa é uma branch e um PR.

| # | Etapa | Depende de | Esforço |
|---|---|---|---|
| 0 | Base: `S_ISDIR`, centavos, núcleo separado, testes, CI | – | 2–3 dias |
| 1 | Livro: formato, gravação segura, relatório por período | 0 | 1–2 dias |
| 2 | Hash encadeado, auditoria e âncora | 1 | 1 dia |
| 3 | Replay do estoque, "estoque em uma data" e ajuste | 1 | 1 dia |
| 4 | Build web, demo e deploy no Pages | 0 (melhor depois de 1–3) | 2 dias |
| 5 | Documentação: diagrama do fluxo e ADRs das decisões | todas | 0,5 dia |

**Etapa 5 concluída:** os ADRs estão em [`docs/adr/`](adr/README.md) (8, incluindo núcleo puro, SHA-256 próprio e estoque pelo livro) e os diagramas em [`docs/arquitetura.md`](arquitetura.md). Lista original:

- centavos em vez de `float`;
- texto em vez de binário no livro;
- write-ahead antes do estoque;
- âncora externa em vez de chave guardada;
- Emscripten com `xterm-pty`.

## 8. Fontes

- Schneier e Kelsey, *Secure Audit Logs to Support Computer Forensics* (1999): https://www.schneier.com/academic/archives/1999/05/secure_audit_logs_to.html
- Ma e Tsudik, sobre truncamento e detecção tardia em logs seguros (DBSec 2008): https://dl.ifip.org/index.html/db/conf/dbsec/dbsec2008/MaT08.pdf
- Microsoft, `_commit`: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/commit
- GCC, consistência e durabilidade de dados (`fsync` e `_commit`): https://gcc.gnu.org/onlinedocs/gfortran/Data-consistency-and-durability.html
- Brad Conte, `crypto-algorithms` (SHA-256 em domínio público): https://github.com/B-Con/crypto-algorithms
- Emscripten, código assíncrono (Asyncify e JSPI): https://emscripten.org/docs/porting/asyncify.html
- Emscripten, sistemas de arquivos (MEMFS e IDBFS): https://emscripten.org/docs/porting/files/file_systems_overview.html
- `xterm-pty`: https://cdn.jsdelivr.net/npm/xterm-pty@0.12.0/README.md
- V8, JSPI: https://v8.dev/blog/jspi
- `actions/deploy-pages`: https://github.com/actions/deploy-pages
- Exemplo de workflow Emscripten com Pages (whisper.cpp): https://huggingface.co/datasets/echodict/whisper.cpp/blob/main/.github/workflows/examples-wasm.yml
