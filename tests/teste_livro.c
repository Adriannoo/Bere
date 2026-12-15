// Testes do formato do livro-caixa, do resumo por periodo, da corrente de hashes
// e da auditoria (edicao, remocao, troca de ordem, truncamento e recalculo).

#include <string.h>

#include "livro.h"
#include "teste.h"

static EventoLivro eventoComDados(TipoEvento tipo, int64_t seq, const char *dataHora) {
    EventoLivro evento = novoEvento(tipo);
    evento.seq = seq;
    strcpy(evento.dataHora, dataHora);
    strcpy(evento.operador, "maria");
    return evento;
}

static void testarFormatacao(void) {
    char linha[LIVRO_TAM_LINHA];
    EventoLivro venda = eventoComDados(EVENTO_VENDA, 2, "2026-12-15T08:17:40");
    CHECAR(adicionarCampo(&venda, "dinheiro", 4980));
    CHECAR(adicionarCampo(&venda, "cartao", 0));
    CHECAR(adicionarCampo(&venda, "total", 4980));
    CHECAR(formatarLinhaLivro(&venda, linha, sizeof linha));
    CHECAR(strcmp(linha, "2;2026-12-15T08:17:40;maria;VENDA;dinheiro=4980;cartao=0;total=4980") == 0);

    EventoLivro sangria = eventoComDados(EVENTO_SANGRIA, 9, "2026-12-15T11:05:02");
    CHECAR(adicionarCampo(&sangria, "saldo", -150)); // negativo tambem e formatado
    CHECAR(formatarLinhaLivro(&sangria, linha, sizeof linha));
    CHECAR(strcmp(linha, "9;2026-12-15T11:05:02;maria;SANGRIA;saldo=-150") == 0);

    char pequena[10];
    CHECAR(!formatarLinhaLivro(&venda, pequena, sizeof pequena)); // nao cabe: recusa

    EventoLivro semSeq = eventoComDados(EVENTO_VENDA, 0, "2026-12-15T08:17:40");
    CHECAR(!formatarLinhaLivro(&semSeq, linha, sizeof linha));

    EventoLivro operadorRuim = eventoComDados(EVENTO_VENDA, 1, "2026-12-15T08:17:40");
    strcpy(operadorRuim.operador, "ana;maria");
    CHECAR(!formatarLinhaLivro(&operadorRuim, linha, sizeof linha));
}

static void testarCampos(void) {
    EventoLivro evento = novoEvento(EVENTO_ITEM);
    int64_t valor = 0;
    CHECAR(adicionarCampo(&evento, "qtd", 3));
    CHECAR(obterCampo(&evento, "qtd", &valor) && valor == 3);
    CHECAR(!obterCampo(&evento, "unit", &valor));

    CHECAR(!adicionarCampo(&evento, "Maiuscula", 1));
    CHECAR(!adicionarCampo(&evento, "com espaco", 1));
    CHECAR(!adicionarCampo(&evento, "", 1));
    CHECAR(!adicionarCampo(&evento, "chave_grande_demais", 1));

    EventoLivro cheio = novoEvento(EVENTO_ITEM);
    for (int i = 0; i < LIVRO_MAX_CAMPOS; i++) CHECAR(adicionarCampo(&cheio, "a", i));
    CHECAR(!adicionarCampo(&cheio, "a", 99));
}

static void testarLeitura(void) {
    EventoLivro evento;
    int64_t valor = 0;

    CHECAR(lerLinhaLivro("3;2026-12-15T08:17:40;maria;ITEM;venda=2;produto=7;qtd=2;unit=2490\r\n", &evento));
    CHECAR(evento.seq == 3);
    CHECAR(evento.tipo == EVENTO_ITEM);
    CHECAR(strcmp(evento.operador, "maria") == 0);
    CHECAR(strcmp(evento.dataHora, "2026-12-15T08:17:40") == 0);
    CHECAR(evento.quantidadeCampos == 4);
    CHECAR(obterCampo(&evento, "unit", &valor) && valor == 2490);

    CHECAR(lerLinhaLivro("1;2026-12-15T08:00:00;admin;FECHAMENTO;diferenca=-35", &evento));
    CHECAR(obterCampo(&evento, "diferenca", &valor) && valor == -35);

    CHECAR(lerLinhaLivro("5;2026-12-15T08:00:00;admin;ABERTURA", &evento)); // sem campos

    // Linhas malformadas
    CHECAR(!lerLinhaLivro("", &evento));
    CHECAR(!lerLinhaLivro("#BERE-LIVRO;v1", &evento));
    CHECAR(!lerLinhaLivro("0;2026-12-15T08:00:00;admin;ABERTURA", &evento));        // seq zero
    CHECAR(!lerLinhaLivro("x;2026-12-15T08:00:00;admin;ABERTURA", &evento));        // seq nao numerico
    CHECAR(!lerLinhaLivro("1;2026-13-15T08:00:00;admin;ABERTURA", &evento));        // mes 13
    CHECAR(!lerLinhaLivro("1;2026-12-15 08:00:00;admin;ABERTURA", &evento));        // sem T
    CHECAR(!lerLinhaLivro("1;2026-12-15T08:00:00;admin;DESCONHECIDO", &evento));    // tipo
    CHECAR(!lerLinhaLivro("1;2026-12-15T08:00:00;admin;VENDA;total", &evento));     // sem '='
    CHECAR(!lerLinhaLivro("1;2026-12-15T08:00:00;admin;VENDA;total=12a", &evento)); // valor
    CHECAR(!lerLinhaLivro("1;2026-12-15T08:00:00;admin;VENDA;", &evento));          // campo vazio
    CHECAR(!lerLinhaLivro("1;2026-12-15T08:00:00;admin", &evento));                 // sem tipo
    CHECAR(!lerLinhaLivro("1;2026-12-15T08:00:00;admin;VENDA;total=99999999999999999999", &evento)); // estouro
}

static void testarIdaEVolta(void) {
    char linha[LIVRO_TAM_LINHA];
    EventoLivro original = eventoComDados(EVENTO_FECHAMENTO, 42, "2026-01-31T23:59:59");
    adicionarCampo(&original, "esperado", 24930);
    adicionarCampo(&original, "apurado", 24900);
    adicionarCampo(&original, "diferenca", -30);

    EventoLivro lido;
    CHECAR(formatarLinhaLivro(&original, linha, sizeof linha));
    CHECAR(lerLinhaLivro(linha, &lido));
    CHECAR(memcmp(&original, &lido, sizeof original) == 0);
}

static void testarValidacoes(void) {
    CHECAR(textoSeguroParaLivro("maria"));
    CHECAR(textoSeguroParaLivro("joao.silva_2"));
    CHECAR(!textoSeguroParaLivro(""));
    CHECAR(!textoSeguroParaLivro("joao silva"));
    CHECAR(!textoSeguroParaLivro("a;b"));
    CHECAR(!textoSeguroParaLivro("a=b"));
    CHECAR(!textoSeguroParaLivro("a\tb"));

    CHECAR(validarDataISO("2026-12-15"));
    CHECAR(!validarDataISO("2026-12-1"));
    CHECAR(!validarDataISO("2026/12/15"));
    CHECAR(!validarDataISO("2026-00-10"));
    CHECAR(!validarDataISO("2026-12-32"));
}

static void testarResumo(void) {
    static ResumoPeriodo resumo;
    CHECAR(!iniciarResumo(&resumo, "2026-12-16", "2026-12-15")); // inicio depois do fim
    CHECAR(!iniciarResumo(&resumo, "ontem", "2026-12-15"));
    CHECAR(iniciarResumo(&resumo, "2026-12-15", "2026-12-15"));

    const char *linhas[] = {
        "1;2026-12-14T18:00:00;admin;VENDA;dinheiro=1000;cartao=0;total=1000;itens=1", // fora (antes)
        "2;2026-12-14T18:00:00;admin;ITEM;venda=1;produto=1;qtd=10;unit=100",
        "3;2026-12-15T00:00:00;maria;VENDA;dinheiro=4980;cartao=0;total=4980;itens=1",  // dentro (limite)
        "4;2026-12-15T00:00:00;maria;ITEM;venda=3;produto=7;qtd=2;unit=2490",
        "5;2026-12-15T09:40:00;maria;VENDA;dinheiro=5000;cartao=7350;total=12350;itens=2",
        "6;2026-12-15T09:40:00;maria;ITEM;venda=5;produto=7;qtd=1;unit=2490",
        "7;2026-12-15T09:40:00;maria;ITEM;venda=5;produto=3;qtd=4;unit=2465",
        "8;2026-12-15T11:05:00;admin;SANGRIA;valor=2000;saldo=8000",
        "9;2026-12-15T23:59:59;admin;FECHAMENTO;esperado=1;apurado=1;diferenca=0",      // ignorado
        "10;2026-12-16T08:00:00;admin;VENDA;dinheiro=500;cartao=0;total=500;itens=1",   // fora (depois)
    };
    for (size_t i = 0; i < sizeof linhas / sizeof linhas[0]; i++) {
        EventoLivro evento;
        CHECAR(lerLinhaLivro(linhas[i], &evento));
        acumularNoResumo(&resumo, &evento);
    }
    CHECAR(resumo.vendas == 2);
    CHECAR(resumo.total == 17330);
    CHECAR(resumo.dinheiro == 9980);
    CHECAR(resumo.cartao == 7350);
    CHECAR(resumo.sangrias == 2000);
    CHECAR(resumo.quantidadeProdutos == 2);

    ordenarProdutosMaisVendidos(&resumo);
    CHECAR(resumo.produtos[0].codigoProduto == 3); // 4 unidades
    CHECAR(resumo.produtos[0].quantidade == 4);
    CHECAR(resumo.produtos[0].valor == 9860);
    CHECAR(resumo.produtos[1].codigoProduto == 7); // 3 unidades
    CHECAR(resumo.produtos[1].valor == 7470);
}

// ---- Corrente de hashes e auditoria ----

#define LINHAS_LIVRO 5
static char livro[LINHAS_LIVRO][LIVRO_TAM_LINHA];

// Monta um livro valido de 5 linhas: abertura, venda, item, sangria e fechamento
static void montarLivro(void) {
    char hash[SHA256_TAMANHO_HEX] = LIVRO_HASH_INICIAL;
    EventoLivro eventos[LINHAS_LIVRO] = {
        eventoComDados(EVENTO_ABERTURA, 1, "2026-12-15T08:00:00"),
        eventoComDados(EVENTO_VENDA, 2, "2026-12-15T08:17:40"),
        eventoComDados(EVENTO_ITEM, 3, "2026-12-15T08:17:40"),
        eventoComDados(EVENTO_SANGRIA, 4, "2026-12-15T11:05:02"),
        eventoComDados(EVENTO_FECHAMENTO, 5, "2026-12-15T18:30:00"),
    };
    adicionarCampo(&eventos[0], "valor", 10000);
    adicionarCampo(&eventos[1], "dinheiro", 4980);
    adicionarCampo(&eventos[1], "cartao", 0);
    adicionarCampo(&eventos[1], "total", 4980);
    adicionarCampo(&eventos[2], "venda", 2);
    adicionarCampo(&eventos[2], "produto", 7);
    adicionarCampo(&eventos[2], "qtd", 2);
    adicionarCampo(&eventos[2], "unit", 2490);
    adicionarCampo(&eventos[3], "valor", 2000);
    adicionarCampo(&eventos[4], "esperado", 12980);
    adicionarCampo(&eventos[4], "apurado", 12980);
    for (int i = 0; i < LINHAS_LIVRO; i++) {
        CHECAR(formatarLinhaComHash(&eventos[i], hash, livro[i], LIVRO_TAM_LINHA));
        memcpy(hash, eventos[i].hash, sizeof hash);
    }
}

// Audita as linhas na ordem dada (indices em livro[]; -1 encerra)
static Auditoria auditar(const int ordem[], const char *ancora) {
    Auditoria auditoria;
    iniciarAuditoria(&auditoria, ancora);
    for (int i = 0; ordem[i] >= 0; i++) {
        if (!auditarLinha(&auditoria, livro[ordem[i]], i + 2)) break; // linha 1 e o cabecalho
    }
    return auditoria;
}

static void testarHashDaLinha(void) {
    // h = SHA-256("conteudo;" + hash anterior), conferivel com qualquer ferramenta
    char hash[SHA256_TAMANHO_HEX];
    const char *conteudo = "1;2026-12-15T08:00:00;maria;ABERTURA;valor=10000";
    calcularHashLinha(conteudo, strlen(conteudo), LIVRO_HASH_INICIAL, hash);
    char esperado[SHA256_TAMANHO_HEX];
    const char *texto = "1;2026-12-15T08:00:00;maria;ABERTURA;valor=10000;" LIVRO_HASH_INICIAL;
    sha256Hex(texto, strlen(texto), esperado);
    CHECAR(strcmp(hash, esperado) == 0);

    montarLivro();
    EventoLivro lido;
    CHECAR(lerLinhaLivro(livro[1], &lido));
    CHECAR(strlen(lido.hash) == 64);
    CHECAR(lido.tipo == EVENTO_VENDA);

    // Campo h= so no fim, com 64 hex minusculos
    CHECAR(!lerLinhaLivro("1;2026-12-15T08:00:00;admin;ABERTURA;h=abc", &lido));
    CHECAR(!lerLinhaLivro("1;2026-12-15T08:00:00;admin;ABERTURA;h=" LIVRO_HASH_INICIAL ";valor=1", &lido));
    CHECAR(!lerLinhaLivro("1;2026-12-15T08:00:00;admin;ABERTURA;h=ABCDEF0000000000000000000000000000000000000000000000000000000000", &lido));

    char codigo[LIVRO_TAM_ANCORA];
    CHECAR(lerLinhaLivro(livro[1], &lido));
    codigoDeConferencia(lido.hash, codigo);
    CHECAR(strlen(codigo) == 8 && strncmp(codigo, lido.hash, 8) == 0);
}

static void testarAuditoriaIntegra(void) {
    montarLivro();
    const int ordem[] = {0, 1, 2, 3, 4, -1};
    Auditoria auditoria = auditar(ordem, NULL);
    CHECAR(auditoria.problema == AUDITORIA_OK);
    CHECAR(auditoria.linhasConferidas == 5);
    CHECAR(auditoria.ultimoSeq == 5);
    CHECAR(auditoria.saldoRecalculado == 12980);  // 10000 + 4980 - 2000
    CHECAR(auditoria.fechamentos == 1);
    CHECAR(auditoria.fechamentosDivergentes == 0);
}

static void testarAuditoriaDetectaEdicao(void) {
    montarLivro();
    char *valor = strstr(livro[1], "dinheiro=4980");
    CHECAR(valor != NULL);
    if (valor) valor[9] = '0'; // 4980 vira 0980: alguem "corrigiu" a venda
    const int ordem[] = {0, 1, 2, 3, 4, -1};
    Auditoria auditoria = auditar(ordem, NULL);
    CHECAR(auditoria.problema == AUDITORIA_HASH_NAO_CONFERE);
    CHECAR(auditoria.linhaDoProblema == 3);
    CHECAR(auditoria.seqDoProblema == 2);
    CHECAR(auditoria.linhasConferidas == 1);
}

static void testarAuditoriaDetectaRemocaoNoMeio(void) {
    montarLivro();
    const int ordem[] = {0, 1, 3, 4, -1}; // ITEM (seq 3) apagado
    Auditoria auditoria = auditar(ordem, NULL);
    CHECAR(auditoria.problema == AUDITORIA_HASH_NAO_CONFERE);
    CHECAR(auditoria.seqDoProblema == 4);
}

static void testarAuditoriaDetectaTrocaDeOrdem(void) {
    montarLivro();
    const int ordem[] = {0, 2, 1, 3, 4, -1};
    Auditoria auditoria = auditar(ordem, NULL);
    CHECAR(auditoria.problema == AUDITORIA_HASH_NAO_CONFERE);
    CHECAR(auditoria.linhaDoProblema == 3);

    const int repetida[] = {0, 1, 1, -1};
    auditoria = auditar(repetida, NULL);
    CHECAR(auditoria.problema == AUDITORIA_SEQ_FORA_DE_ORDEM);
}

static void testarAuditoriaLinhaSemHash(void) {
    Auditoria auditoria;
    iniciarAuditoria(&auditoria, NULL);
    CHECAR(!auditarLinha(&auditoria, "1;2026-12-15T08:00:00;admin;ABERTURA;valor=10000", 2));
    CHECAR(auditoria.problema == AUDITORIA_SEM_HASH);
    CHECAR(!auditarLinha(&auditoria, "qualquer coisa", 3)); // depois do problema, nao aceita mais
}

static void testarAncora(void) {
    montarLivro();
    EventoLivro fechamento;
    CHECAR(lerLinhaLivro(livro[4], &fechamento));
    char codigo[LIVRO_TAM_ANCORA];
    codigoDeConferencia(fechamento.hash, codigo);

    const int completo[] = {0, 1, 2, 3, 4, -1};
    Auditoria auditoria = auditar(completo, codigo);
    CHECAR(auditoria.ancoraEncontrada);
    CHECAR(auditoria.seqDaAncora == 5);

    // Truncamento: as ultimas linhas foram apagadas. A corrente que sobrou e valida,
    // mas o codigo anotado no fechamento nao aparece mais.
    const int truncado[] = {0, 1, 2, -1};
    auditoria = auditar(truncado, codigo);
    CHECAR(auditoria.problema == AUDITORIA_OK);
    CHECAR(!auditoria.ancoraEncontrada);

    // Recalculo: o fraudador muda a venda e refaz todos os hashes. A corrente fica
    // "valida", mas o fechamento ganha outro hash e o codigo anotado nao confere.
    char *valor = strstr(livro[1], "dinheiro=4980");
    if (valor) valor[9] = '0';
    char hash[SHA256_TAMANHO_HEX] = LIVRO_HASH_INICIAL;
    for (int i = 0; i < LINHAS_LIVRO; i++) {
        EventoLivro evento;
        CHECAR(lerLinhaLivro(livro[i], &evento));
        CHECAR(formatarLinhaComHash(&evento, hash, livro[i], LIVRO_TAM_LINHA));
        memcpy(hash, evento.hash, sizeof hash);
    }
    auditoria = auditar(completo, codigo);
    CHECAR(auditoria.problema == AUDITORIA_OK);
    CHECAR(!auditoria.ancoraEncontrada);
    CHECAR(auditoria.fechamentosDivergentes == 1); // e o caixa recalculado nao bate
}

static void testarReconstrucaoDoEstoque(void) {
    static ReconstrucaoEstoque estoque;
    const char *linhas[] = {
        "1;2026-12-14T08:00:00;sistema;INVENTARIO;produto=1;estoque=12",
        "2;2026-12-14T09:00:00;admin;PRODUTO_CRIADO;produto=2;estoque=10;preco=1355",
        "3;2026-12-14T10:00:00;maria;ITEM;venda=9;produto=1;qtd=2;unit=2665",
        "4;2026-12-15T10:00:00;maria;ITEM;venda=9;produto=2;qtd=3;unit=1355",
        "5;2026-12-15T11:00:00;admin;AJUSTE;produto=1;delta=-1;estoque=9",
        "6;2026-12-15T12:00:00;admin;PRODUTO_CRIADO;produto=3;estoque=5;preco=100",
        "7;2026-12-15T13:00:00;admin;PRODUTO_EXCLUIDO;produto=3;estoque=5",
        "8;2026-12-16T09:00:00;maria;ITEM;venda=9;produto=2;qtd=1;unit=1355",
        "9;2026-12-16T09:00:00;maria;ITEM;venda=9;produto=99;qtd=1;unit=1",   // nunca inventariado
    };
    int64_t valor = 0;

    CHECAR(iniciarReconstrucao(&estoque, NULL));
    for (size_t i = 0; i < sizeof linhas / sizeof linhas[0]; i++) {
        EventoLivro evento;
        CHECAR(lerLinhaLivro(linhas[i], &evento));
        aplicarNaReconstrucao(&estoque, &evento);
    }
    CHECAR(estoqueReconstruido(&estoque, 1, &valor) && valor == 9);  // 12 - 2 - 1
    CHECAR(estoqueReconstruido(&estoque, 2, &valor) && valor == 6);  // 10 - 3 - 1
    CHECAR(!estoqueReconstruido(&estoque, 3, &valor));               // excluido
    CHECAR(!estoqueReconstruido(&estoque, 99, &valor));              // sem estoque inicial
    CHECAR(!estoqueReconstruido(&estoque, 42, &valor));              // nunca apareceu

    // Estoque no fim de 14/12: so os eventos desse dia ou antes
    CHECAR(iniciarReconstrucao(&estoque, "2026-12-14"));
    for (size_t i = 0; i < sizeof linhas / sizeof linhas[0]; i++) {
        EventoLivro evento;
        CHECAR(lerLinhaLivro(linhas[i], &evento));
        aplicarNaReconstrucao(&estoque, &evento);
    }
    CHECAR(estoqueReconstruido(&estoque, 1, &valor) && valor == 10);
    CHECAR(estoqueReconstruido(&estoque, 2, &valor) && valor == 10);
    CHECAR(!estoqueReconstruido(&estoque, 3, &valor));               // ainda nao existia

    CHECAR(!iniciarReconstrucao(&estoque, "14/12/2026"));
    CHECAR(nomeDoTipo(EVENTO_AJUSTE) != NULL && strcmp(nomeDoTipo(EVENTO_AJUSTE), "AJUSTE") == 0);
}

int main(void) {
    testarFormatacao();
    testarCampos();
    testarLeitura();
    testarIdaEVolta();
    testarValidacoes();
    testarResumo();
    testarHashDaLinha();
    testarAuditoriaIntegra();
    testarAuditoriaDetectaEdicao();
    testarAuditoriaDetectaRemocaoNoMeio();
    testarAuditoriaDetectaTrocaDeOrdem();
    testarAuditoriaLinhaSemHash();
    testarAncora();
    testarReconstrucaoDoEstoque();
    return FIM_DOS_TESTES();
}
