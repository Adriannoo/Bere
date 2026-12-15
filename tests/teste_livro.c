// Testes do formato do livro-caixa e do resumo por periodo.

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

int main(void) {
    testarFormatacao();
    testarCampos();
    testarLeitura();
    testarIdaEVolta();
    testarValidacoes();
    testarResumo();
    return FIM_DOS_TESTES();
}
