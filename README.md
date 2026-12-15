# Mercado Dona Bere

Sistema acadêmico de gestão de um mercado, desenvolvido em **C**, com interface de terminal. Reúne cadastros, controle de estoque, vendas e operações de caixa em uma aplicação local.

O projeto aplica estruturas de dados com **listas encadeadas**, alocação dinâmica de memória e persistência em arquivos binários. A versão principal é `bere_4.c`; as versões anteriores ficam no histórico do Git.

**[▶ Testar no navegador](https://adriannoo.github.io/Bere/)**: o mesmo programa em C, compilado para WebAssembly, sem instalar nada.

![Menu principal do Mercado Dona Bere](docs/imagens/menu.png)

## Funcionalidades

| Área | Recursos |
| --- | --- |
| Acesso | Login local e perfis de administrador e colaborador. |
| Cadastros | Cadastro, listagem e exclusão de usuários, clientes, categorias e produtos. |
| Produtos | Categoria, preço de compra, margem de lucro, preço de venda, estoque e estoque mínimo. |
| Clientes | Dados cadastrais e validação dos dígitos verificadores do CPF. |
| Vendas | Carrinho com limite de 100 entradas e conferência da quantidade acumulada por produto. |
| Pagamentos | Dinheiro com troco, cartão demonstrativo, pagamento misto e cancelamento parcial. |
| Caixa | Abertura, sangria com saldo mínimo de R$ 50 e fechamento com conferência de saldo. |
| Relatórios | Resumo da sessão, vendas por período com ticket médio e mais vendidos (a partir do livro-caixa), listagens e logs. |
| Persistência | Usuários, clientes, categorias e produtos em arquivos locais; estoque atualizado após a venda. |
| Livro-caixa | Toda abertura, venda (com itens), sangria, fechamento e cadastro ou exclusão de produto vira uma linha em `dados/livro.csv`, gravada antes de alterar o estoque e forçada ao disco. |
| Auditoria | Cada linha do livro guarda o SHA-256 do seu conteúdo encadeado à linha anterior. **Relatórios → Auditar** refaz a corrente, aponta a primeira linha alterada, removida ou inserida e recalcula o caixa. No fechamento, o sistema mostra um **código de conferência** de 8 caracteres: informado depois na auditoria, ele denuncia também truncamento e recálculo da corrente. |
| Estoque pelo livro | **Relatórios → Conferir estoque** refaz o estoque de cada produto a partir do livro (inventário inicial, cadastros, vendas e ajustes) e compara com o cadastro. Diferenças podem ser corrigidas pelo livro; uma contagem física vira um evento `AJUSTE`. Informando uma data, mostra o estoque no fim daquele dia. |

O gerenciamento, o fechamento e as sangrias exigem perfil de administrador. A exclusão de categorias em uso e do usuário principal é bloqueada. O sistema também impede vendas com caixa fechado e a saída normal enquanto o caixa estiver aberto.

## Interface

Os menus usam bordas de **78 colunas**, tabelas com larguras fixas e valores com duas casas decimais. Títulos e separadores recebem destaque em ciano quando o terminal permite. Recomenda-se uma janela com pelo menos 80 colunas e fonte monoespaçada.

As imagens abaixo foram **renderizadas a partir da saída real das funções da aplicação**, executadas com dados fictícios. Elas mostram os fluxos existentes; não são capturas de uma janela do sistema operacional. Os textos correspondentes ficam ao lado dos PNGs em `docs/imagens/`.

### Login e gerenciamento

![Tela de login](docs/imagens/login.png)

![Menu de gerenciamento](docs/imagens/gerenciamento.png)

### Produtos e venda

![Listagem de produtos](docs/imagens/produtos.png)

![Recibo de uma venda em dinheiro](docs/imagens/venda.png)

### Fechamento de caixa

O exemplo registra abertura de R$ 100, uma venda de R$ 49,80 e sangria de R$ 20. O saldo esperado e o apurado são R$ 129,80, sem divergência.

![Resumo do fechamento de caixa](docs/imagens/fechamento.png)

## Tecnologias e organização

- C11 e biblioteca padrão de C.
- GCC ou Clang, com CMake e CTest.
- Listas encadeadas e gerenciamento manual de memória.
- Valores monetários em centavos inteiros (`int64_t`), sem `float`.
- Regras de negócio puras em `nucleo/`, cobertas por testes automatizados.
- Arquivos binários para os cadastros (produtos com cabeçalho de versão) e arquivo de texto para logs.
- CI no GitHub Actions: Linux (GCC e Clang, com AddressSanitizer e UBSan), Windows (MinGW-w64) e WebAssembly (Emscripten, com os testes rodando no Node), avisos tratados como erro.
- Versão web: Emscripten + Asyncify, terminal com xterm.js e xterm-pty, publicada no GitHub Pages a cada atualização da `main`.

```text
Bere/
├── bere_4.c           # Menus, cadastros, vendas, caixa e persistência
├── plataforma.c/.h    # Terminal, formatação e preparação da pasta de dados
├── nucleo/
│   ├── dinheiro.c/.h  # Centavos: leitura, formatação, preço de venda
│   ├── regras.c/.h    # Pagamento, troco, sangria, fechamento e CPF
│   ├── livro.c/.h     # Formato do livro-caixa, corrente de hashes, auditoria e resumo
│   └── sha256.c/.h    # SHA-256 (FIPS 180-4) em C puro
├── tests/
│   ├── teste.h        # Macro CHECAR, sem framework
│   ├── teste_nucleo.c # Testes das regras do núcleo
│   ├── teste_livro.c  # Testes do livro-caixa e da auditoria
│   └── teste_sha256.c # Vetores oficiais do NIST
├── CMakeLists.txt
├── web/
│   ├── index.html     # Página da versão web
│   ├── app.mjs        # Liga o terminal ao programa em WebAssembly
│   └── vendor/        # xterm.js e xterm-pty (licença MIT), sem CDN
├── .github/workflows/ # CI e publicação no Pages
├── docs/
│   ├── adr/           # Decisões de arquitetura (8 ADRs)
│   ├── arquitetura.md # Diagramas (Mermaid)
│   ├── imagens/       # Exemplos reais: PNG e saída em texto
│   └── pesquisa-funcionalidades.md
└── dados/             # Criada automaticamente ao executar (ignorada pelo Git)
```

A [arquitetura](docs/arquitetura.md) tem os diagramas das camadas, do caminho de uma venda e da corrente de hashes. As decisões estão registradas em [ADRs](docs/adr/README.md): centavos inteiros, núcleo puro, livro em texto, write-ahead, hash encadeado com âncora externa, SHA-256 próprio, estoque pelo livro e a versão web.

Cada entidade tem sua própria lista e funções de cadastro, consulta, exclusão, salvamento e leitura. As contas de dinheiro e as regras de pagamento e caixa ficam no `nucleo/`, que não lê teclado, não imprime e não acessa arquivos: por isso podem ser testadas isoladamente.

## Compilar e executar no Windows

Requisitos: Windows, terminal e GCC/MinGW-w64 disponível no `PATH`. Uma distribuição portátil é o [WinLibs](https://winlibs.com/), que já inclui CMake e Ninja. Não há dependências gerenciadas por pacote.

Abra o PowerShell **na pasta `Bere`** e execute:

```powershell
gcc -std=c11 -Wall -Wextra -Wpedantic -Inucleo bere_4.c plataforma.c nucleo/dinheiro.c nucleo/regras.c nucleo/livro.c nucleo/sha256.c -o bere.exe -lm
.\bere.exe
```

Com CMake, compilando e rodando os testes:

```powershell
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
.\build\bere.exe
```

Mantenha a pasta `Bere` como diretório de trabalho: os caminhos dos dados são relativos a ela.

No primeiro uso, o sistema cria a pasta `dados/` e pede a senha do administrador inicial, cujo login é `admin`. A senha é definida por quem executa o programa e não fica registrada no código.

## Versão web (WebAssembly)

Com o [Emscripten](https://emscripten.org/) 7.0.5 instalado e ativo:

```powershell
emcmake cmake -S . -B build-web -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-web
ctest --test-dir build-web --output-on-failure
```

Para abrir localmente, copie `web/index.html`, `web/app.mjs`, `web/vendor/`, `build-web/bere.mjs` e `build-web/bere.wasm` para uma pasta e sirva-a por HTTP (por exemplo, `python -m http.server`). Abrir o arquivo direto do disco não funciona, porque o navegador bloqueia módulos em `file://`.

O código é o mesmo da versão de terminal. A única diferença é que no navegador a espera usa `emscripten_sleep` e a saída não tem buffer. Os dados ficam na memória da aba e somem ao recarregar.

## Fluxo para experimentar

1. Entre com o administrador inicial.
2. Abra **Gerenciamento** e cadastre uma categoria.
3. Cadastre um produto nessa categoria, informando preço de compra, margem e estoque.
4. Volte ao menu principal e abra o caixa com um valor fictício.
5. Abra **Vendas**, informe o código do produto e a quantidade. Use `0` para finalizar o carrinho.
6. Escolha dinheiro, cartão ou uma combinação dos dois. Nos campos monetários, use vírgula ou ponto, por exemplo `24,90` ou `24.90`.
7. Confira os relatórios, incluindo **Vendas por período**, e faça o fechamento antes de salvar e sair.
8. Abra `dados/livro.csv` em qualquer editor: cada operação aparece numa linha, na ordem em que aconteceu.
9. Em **Conferir estoque**, informe uma contagem física para um produto e veja o `AJUSTE` aparecer no livro.
10. Anote o código de conferência mostrado no fechamento. Altere um valor no `livro.csv` e rode **Relatórios → Auditar livro-caixa**: a linha alterada é apontada. Apague as últimas linhas e audite informando o código: o truncamento é denunciado.

## Validação desta revisão

A aplicação compila no Windows com GCC 16.2 (MinGW-w64), C11 e `-Wall -Wextra -Wpedantic -Werror`, sem avisos. O `ctest` roda três testes: o do núcleo (**69 checagens**: valores, preço de venda, conversão dos arquivos antigos, pagamentos, troco, sangria, fechamento e CPF), o do livro-caixa (**194 checagens**: formato, linhas malformadas, resumo por período, corrente de hashes, auditoria contra edição, remoção, troca de ordem, truncamento e recálculo, e reconstrução do estoque, inclusive numa data passada) e o do SHA-256 (**8 checagens** com os vetores oficiais do NIST, incluindo o de um milhão de caracteres).

Na aplicação real foram conferidos: a conversão de um livro da versão anterior, a corrente gerada validada por uma implementação independente (`hashlib` do Python), a detecção de uma venda adulterada na linha exata e a do truncamento pelo código de conferência.

Também foi executada uma sessão completa pelo terminal (cadastro, abertura, venda com troco, sangria e fechamento sem divergência) e a conversão de um `produtos.dat` da versão anterior, que acontece uma única vez.

Uma revisão anterior registrou 29 verificações funcionais manuais em ambiente isolado, cobrindo cadastros, login, permissões, persistência e exclusões.

Os exemplos da interface foram executados separadamente e tiveram as bordas de 78 colunas conferidas. Essas verificações não representam cobertura completa de todas as entradas possíveis.

## Limitações atuais

- O projeto é uma aplicação acadêmica local. As senhas são armazenadas em texto simples nos registros binários, e o login usa credenciais demonstrativas.
- O pagamento com cartão é uma simulação; não existe integração com operadora.
- O histórico de vendas fica no livro-caixa, mas o estado do caixa aberto ainda fica em memória: se o programa for fechado à força, a sessão não é retomada.
- O hash encadeado detecta alterações, mas não as impede: quem tem acesso ao arquivo pode recalcular a corrente inteira. Isso só é denunciado com o código de conferência anotado fora do sistema. Detalhes em `docs/pesquisa-funcionalidades.md`, seção 4.2.
- Se a entrada do teclado terminar (EOF, por exemplo com entrada redirecionada), os menus repetem a opção inválida indefinidamente.
- Os arquivos binários gravam estruturas de C e não são portáveis entre compiladores e arquiteturas. Só o arquivo de produtos tem cabeçalho de versão; arquivos de produtos da versão anterior (com `float`) são convertidos para centavos automaticamente na primeira leitura.
- Há validações de negócio, mas o tratamento de entradas inválidas e textos longos ainda pode ser melhorado.
- Existe código condicional para Linux nas funções de plataforma. A execução desta revisão foi validada somente no Windows.
