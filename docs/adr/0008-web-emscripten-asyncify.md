# 0008. Versão web com Emscripten, Asyncify e xterm-pty

**Status:** aceita (etapa 4)

## Contexto
Para avaliar o projeto, alguém precisava instalar um compilador C. A meta era abrir um link e usar o mesmo programa, sem reescrever nada.

## Decisão
Compilar o mesmo código com Emscripten 7.0.5. O terminal na página é o xterm.js, ligado ao programa pelo xterm-pty. Asyncify transforma o `fgets`/`scanf` em pausas que devolvem o controle ao navegador. Dados em MEMFS (só na aba). Publicação pelo GitHub Pages a cada atualização da `main`.

## Consequências
- Mudanças no C: `emscripten_sleep` na espera, stdout sem buffer no navegador. O resto já era portável.
- Cerca de 140 KB de `.wasm`. Os testes também rodam em WebAssembly na CI.
- xterm.js e xterm-pty ficam em `web/vendor/`, sem CDN; a página tem CSP restrita a `'self'`.
- A CSP precisa de `'unsafe-inline'` só para estilos, porque o xterm.js cria estilos dinâmicos (testado: sem isso o terminal quebra). Scripts continuam restritos. Risco aceito e registrado no SonarCloud.
- A action `setup-emsdk` é fixada por commit, e a permissão de escrita do Pages fica só no job de deploy.

## Alternativas descartadas
- pthreads (`PROXY_TO_PTHREAD`): exige os cabeçalhos COOP/COEP, que o GitHub Pages não envia.
- `window.prompt` para entrada: funciona, mas destrói a experiência de terminal.
- Reescrever a interface em JavaScript: duplicaria regras e perderia o ponto de "o mesmo programa".
