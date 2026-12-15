#ifndef LIVRO_H
#define LIVRO_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "dinheiro.h"

// Livro-caixa: registro de eventos so de acrescimo (append-only), em texto.
// Cada linha e um evento:
//
//   seq;data_hora;operador;TIPO;chave=valor;chave=valor...
//   2;2026-12-15T08:17:40;maria;VENDA;dinheiro=4980;cartao=0;total=4980;itens=1
//
// Este modulo so formata, le e resume linhas; quem grava o arquivo e o bere_4.c.
// A primeira linha do arquivo e o cabecalho LIVRO_CABECALHO.

#define LIVRO_CABECALHO "#BERE-LIVRO;v1"
#define LIVRO_MAX_CAMPOS 8
#define LIVRO_TAM_CHAVE 16
#define LIVRO_TAM_OPERADOR 50
#define LIVRO_TAM_DATA 20      // "AAAA-MM-DDTHH:MM:SS" + '\0'
#define LIVRO_TAM_LINHA 512

typedef enum {
    EVENTO_ABERTURA,
    EVENTO_VENDA,
    EVENTO_ITEM,
    EVENTO_SANGRIA,
    EVENTO_FECHAMENTO,
    EVENTO_PRODUTO_CRIADO,
    EVENTO_PRODUTO_EXCLUIDO,
    EVENTO_INVENTARIO,
    EVENTO_QUANTIDADE_TIPOS
} TipoEvento;

typedef struct {
    char chave[LIVRO_TAM_CHAVE];
    int64_t valor;
} CampoLivro;

typedef struct {
    int64_t seq;
    char dataHora[LIVRO_TAM_DATA];
    char operador[LIVRO_TAM_OPERADOR];
    TipoEvento tipo;
    int quantidadeCampos;
    CampoLivro campos[LIVRO_MAX_CAMPOS];
} EventoLivro;

// Monta um evento vazio do tipo informado (seq, data e operador sao preenchidos depois).
EventoLivro novoEvento(TipoEvento tipo);

// Acrescenta um campo inteiro. Retorna false se a chave for invalida ou nao houver espaco.
bool adicionarCampo(EventoLivro *evento, const char *chave, int64_t valor);

// Busca um campo pelo nome.
bool obterCampo(const EventoLivro *evento, const char *chave, int64_t *valor);

const char *nomeDoTipo(TipoEvento tipo);

// Texto que pode entrar no livro sem quebrar o formato: nao vazio e sem ';', '=',
// espaco ou quebra de linha. Usado para validar o login do operador.
bool textoSeguroParaLivro(const char *texto);

// "AAAA-MM-DD" com mes e dia validos (sem conferir anos bissextos).
bool validarDataISO(const char *data);

// Escreve a linha sem '\n'. Retorna false se o evento for invalido ou nao couber.
bool formatarLinhaLivro(const EventoLivro *evento, char *linha, size_t tamanho);

// Le uma linha (com ou sem '\n' no fim). Retorna false se estiver malformada.
bool lerLinhaLivro(const char *linha, EventoLivro *evento);

// ---- Resumo de vendas por periodo ----

#define RESUMO_MAX_PRODUTOS 256

typedef struct {
    int codigoProduto;
    int64_t quantidade;
    Centavos valor;
} VendaPorProduto;

typedef struct {
    char inicio[11];          // "AAAA-MM-DD", inclusivo
    char fim[11];             // "AAAA-MM-DD", inclusivo
    int vendas;
    Centavos total;
    Centavos dinheiro;
    Centavos cartao;
    Centavos sangrias;
    int quantidadeProdutos;
    bool produtosDescartados; // mais produtos distintos do que RESUMO_MAX_PRODUTOS
    VendaPorProduto produtos[RESUMO_MAX_PRODUTOS];
} ResumoPeriodo;

// Prepara o resumo. Retorna false se as datas forem invalidas ou inicio > fim.
bool iniciarResumo(ResumoPeriodo *resumo, const char *inicio, const char *fim);

// Soma o evento ao resumo se a data dele estiver no periodo.
void acumularNoResumo(ResumoPeriodo *resumo, const EventoLivro *evento);

// Ordena os produtos do resumo do mais vendido (quantidade) para o menos vendido.
void ordenarProdutosMaisVendidos(ResumoPeriodo *resumo);

#endif
