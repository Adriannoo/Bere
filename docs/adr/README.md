# Decisões de arquitetura (ADRs)

Cada arquivo registra uma decisão: o problema, o que foi escolhido, o que se perde e o que foi descartado.

| # | Decisão | Etapa |
|---|---|---|
| [0001](0001-centavos-inteiros.md) | Dinheiro em centavos inteiros, não `float` | 0 |
| [0002](0002-nucleo-puro.md) | Regras num núcleo puro, sem entrada e saída | 0 |
| [0003](0003-livro-em-texto-append-only.md) | Livro-caixa em texto, só com acréscimos | 1 |
| [0004](0004-write-ahead-antes-do-estoque.md) | Gravar no livro antes de mexer no estoque | 1 |
| [0005](0005-hash-encadeado-e-ancora-externa.md) | Hash encadeado com âncora anotada fora do sistema | 2 |
| [0006](0006-sha256-proprio.md) | SHA-256 implementado a partir da especificação | 2 |
| [0007](0007-estoque-reconstruido-pelo-livro.md) | Livro como fonte da verdade do estoque | 3 |
| [0008](0008-web-emscripten-asyncify.md) | Versão web com Emscripten, Asyncify e xterm-pty | 4 |
