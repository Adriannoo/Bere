# Arquitetura

Visão do Mercado Dona Bere em três diagramas: as camadas, o caminho de uma venda e a corrente de hashes do livro-caixa. As razões de cada escolha estão nos [ADRs](adr/README.md).

## Camadas

O núcleo não lê teclado, não imprime e não abre arquivos ([ADR 0002](adr/0002-nucleo-puro.md)). Por isso o mesmo núcleo serve ao terminal, aos testes e à versão web.

```mermaid
flowchart TB
    subgraph entrada["Onde o programa roda"]
        T["Terminal<br/>Windows · Linux"]
        W["Navegador<br/>xterm.js + xterm-pty"]
    end

    subgraph app["Aplicação · bere_4.c + plataforma.c"]
        M["Menus e telas"]
        P["Persistência<br/>cadastros .dat · livro.csv"]
    end

    subgraph nucleo["Núcleo puro · nucleo/"]
        D["dinheiro<br/>centavos, preço"]
        R["regras<br/>pagamento, troco, caixa, CPF"]
        L["livro<br/>formato, corrente, auditoria, replay"]
        S["sha256<br/>FIPS 180-4"]
    end

    Testes["tests/ · 271 checagens<br/>nativo e WebAssembly"]

    T --> M
    W -->|"WebAssembly (Emscripten + Asyncify)"| M
    M --> D & R & L
    M --> P
    L --> S
    Testes --> D & R & L & S
```

## Uma venda, do carrinho ao disco

O livro é gravado e forçado ao disco **antes** do recibo e do estoque ([ADR 0004](adr/0004-write-ahead-antes-do-estoque.md)). Se a gravação falha, nada mais muda.

```mermaid
sequenceDiagram
    actor Op as Operador
    participant App as bere_4.c
    participant Nucleo as núcleo
    participant Livro as livro.csv
    participant Est as produtos.dat

    Op->>App: itens + pagamento
    App->>Nucleo: pagarEmDinheiro / pagarNoCartao
    Nucleo-->>App: troco, pagamento concluído
    App->>Nucleo: formatarLinhaComHash(VENDA, ITEM...)
    Nucleo-->>App: linhas encadeadas
    App->>Livro: append + fflush + fsync/_commit
    alt gravou
        App->>Est: baixa o estoque
        App-->>Op: recibo nº = seq da VENDA
    else falhou
        App-->>Op: venda cancelada, caixa desfeito
    end
```

## Corrente de hashes e código de conferência

Cada linha guarda o SHA-256 do próprio conteúdo somado ao hash da linha anterior ([ADR 0005](adr/0005-hash-encadeado-e-ancora-externa.md)). Mudar qualquer linha quebra todas as seguintes. O código do fechamento, anotado fora do sistema, pega o que a corrente sozinha não vê: truncamento e recálculo.

```mermaid
flowchart LR
    H0["h0 = 000…0"] --> A
    A["1 · ABERTURA valor=10000<br/>h1 = SHA256(linha1 ; h0)"] --> V
    V["2 · VENDA dinheiro=2710<br/>h2 = SHA256(linha2 ; h1)"] --> I
    I["3 · ITEM produto=1 qtd=2<br/>h3 = SHA256(linha3 ; h2)"] --> F
    F["4 · FECHAMENTO esperado=12710<br/>h4 = SHA256(linha4 ; h3)"] --> C(["código = 8 primeiros de h4<br/>anotado pelo operador"])
```

## Estoque a partir do livro

O cadastro é um cache; o livro é a fonte da verdade ([ADR 0007](adr/0007-estoque-reconstruido-pelo-livro.md)).

```mermaid
flowchart LR
    INV["INVENTARIO / PRODUTO_CRIADO<br/>estoque = n"] --> E(("estoque<br/>no livro"))
    ITEM["ITEM<br/>− qtd"] --> E
    AJ["AJUSTE<br/>+ delta"] --> E
    EX["PRODUTO_EXCLUIDO<br/>remove"] --> E
    E --> CMP{"igual ao<br/>cadastro?"}
    CMP -->|sim| OK["OK"]
    CMP -->|não| COR["corrigir cadastro pelo livro<br/>ou registrar contagem (AJUSTE)"]
```
