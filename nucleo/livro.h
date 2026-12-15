#ifndef LIVRO_H
#define LIVRO_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "dinheiro.h"
#include "sha256.h"

// Livro-caixa: registro de eventos so de acrescimo (append-only), em texto.
// Cada linha e um evento, terminado pelo hash que o liga a linha anterior:
//
//   seq;data_hora;operador;TIPO;chave=valor...;h=<sha-256 em hex>
//   2;2026-12-15T08:17:40;maria;VENDA;dinheiro=4980;cartao=0;total=4980;itens=1;h=41be...
//
//   h[n] = SHA-256( conteudo[n] + ";" + h[n-1] ),  com h[0] = 64 zeros
//
// "conteudo" e a linha sem o ";h=...". Alterar, apagar ou inserir uma linha no meio
// quebra a corrente a partir dali. Este modulo so formata, le, encadeia e audita
// linhas; quem grava o arquivo e o bere_4.c.
// A primeira linha do arquivo e o cabecalho LIVRO_CABECALHO.

#define LIVRO_CABECALHO "#BERE-LIVRO;v2"
#define LIVRO_CABECALHO_V1 "#BERE-LIVRO;v1"   // etapa 1: sem hash, convertido ao abrir
#define LIVRO_HASH_INICIAL "0000000000000000000000000000000000000000000000000000000000000000"
#define LIVRO_TAM_ANCORA 9    // codigo de conferencia: 8 primeiros caracteres do hash + '\0'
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
    EVENTO_AJUSTE,           // correcao de estoque por contagem fisica (delta)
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
    char hash[SHA256_TAMANHO_HEX]; // vazio em linhas sem hash (formato v1)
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

// Escreve so o conteudo da linha (sem hash e sem '\n').
// Retorna false se o evento for invalido ou nao couber.
bool formatarLinhaLivro(const EventoLivro *evento, char *linha, size_t tamanho);

// Escreve a linha completa (conteudo + ";h=" + hash), encadeada ao hash anterior,
// e guarda o hash calculado em evento->hash.
bool formatarLinhaComHash(EventoLivro *evento, const char *hashAnterior, char *linha, size_t tamanho);

// hash = SHA-256(conteudo + ";" + hashAnterior), em hexadecimal.
void calcularHashLinha(const char *conteudo, size_t tamanhoConteudo, const char *hashAnterior,
                       char hash[SHA256_TAMANHO_HEX]);

// Le uma linha (com ou sem '\n' no fim), com ou sem o campo final h=.
// Retorna false se estiver malformada.
bool lerLinhaLivro(const char *linha, EventoLivro *evento);

// ---- Auditoria da corrente de hashes ----

typedef enum {
    AUDITORIA_OK,
    AUDITORIA_LINHA_MALFORMADA,
    AUDITORIA_SEM_HASH,
    AUDITORIA_SEQ_FORA_DE_ORDEM,   // seq nao e maior que o da linha anterior
    AUDITORIA_HASH_NAO_CONFERE     // conteudo alterado ou linha anterior removida/inserida
} ProblemaAuditoria;

typedef struct {
    // Corrente
    char hashAnterior[SHA256_TAMANHO_HEX];
    int64_t ultimoSeq;
    int linhasConferidas;
    // Primeiro problema encontrado (a auditoria para nele)
    ProblemaAuditoria problema;
    int linhaDoProblema;           // numero da linha no arquivo
    int64_t seqDoProblema;
    // Caixa recalculado a partir dos eventos
    Centavos saldoRecalculado;
    int fechamentos;
    int fechamentosDivergentes;    // "esperado" gravado diferente do saldo recalculado
    // Codigo de conferencia (ancora) informado pelo administrador
    char ancora[LIVRO_TAM_ANCORA];
    bool ancoraEncontrada;
    int64_t seqDaAncora;
} Auditoria;

// ancora: codigo de 8 caracteres anotado num fechamento, ou NULL/"" para nao conferir.
void iniciarAuditoria(Auditoria *auditoria, const char *ancora);

// Confere a proxima linha de evento (sem o cabecalho). Retorna false no primeiro
// problema; depois disso a auditoria nao aceita mais linhas.
bool auditarLinha(Auditoria *auditoria, const char *linha, int numeroLinha);

// Os 8 primeiros caracteres de um hash, usados como codigo de conferencia.
void codigoDeConferencia(const char *hash, char codigo[LIVRO_TAM_ANCORA]);

const char *descreverProblema(ProblemaAuditoria problema);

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

// ---- Estoque reconstruido a partir do livro (replay) ----
//
// INVENTARIO e PRODUTO_CRIADO definem o estoque; ITEM subtrai a quantidade vendida;
// AJUSTE soma o delta; PRODUTO_EXCLUIDO tira o produto. O resultado e o estoque
// que o cadastro deveria ter, ou o estoque numa data passada.

typedef struct {
    int codigoProduto;
    int64_t estoque;
    bool ativo;                    // false depois de PRODUTO_EXCLUIDO
} EstoqueNoLivro;

typedef struct {
    char ate[11];                  // "AAAA-MM-DD" inclusivo, ou "" para todo o livro
    int quantidade;
    bool produtosDescartados;      // mais produtos distintos do que RESUMO_MAX_PRODUTOS
    EstoqueNoLivro produtos[RESUMO_MAX_PRODUTOS];
} ReconstrucaoEstoque;

// ate: "AAAA-MM-DD" para parar no fim desse dia, ou NULL/"" para usar o livro todo.
bool iniciarReconstrucao(ReconstrucaoEstoque *reconstrucao, const char *ate);
void aplicarNaReconstrucao(ReconstrucaoEstoque *reconstrucao, const EventoLivro *evento);
// Retorna false se o produto nunca apareceu no livro ou foi excluido.
bool estoqueReconstruido(const ReconstrucaoEstoque *reconstrucao, int codigo, int64_t *estoque);

#endif
