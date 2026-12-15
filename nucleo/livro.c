#include "livro.h"

#include <ctype.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *const NOMES_TIPOS[EVENTO_QUANTIDADE_TIPOS] = {
    "ABERTURA", "VENDA", "ITEM", "SANGRIA", "FECHAMENTO",
    "PRODUTO_CRIADO", "PRODUTO_EXCLUIDO", "INVENTARIO", "AJUSTE"
};

EventoLivro novoEvento(TipoEvento tipo) {
    EventoLivro evento;
    memset(&evento, 0, sizeof evento);
    evento.tipo = tipo;
    return evento;
}

static bool chaveValida(const char *chave, size_t tamanho) {
    if (tamanho == 0 || tamanho >= LIVRO_TAM_CHAVE) return false;
    for (size_t i = 0; i < tamanho; i++) {
        if (!islower((unsigned char)chave[i]) && chave[i] != '_') return false;
    }
    return true;
}

bool adicionarCampo(EventoLivro *evento, const char *chave, int64_t valor) {
    if (evento->quantidadeCampos >= LIVRO_MAX_CAMPOS) return false;
    size_t tamanho = strlen(chave);
    if (!chaveValida(chave, tamanho)) return false;
    CampoLivro *campo = &evento->campos[evento->quantidadeCampos++];
    memcpy(campo->chave, chave, tamanho + 1);
    campo->valor = valor;
    return true;
}

bool obterCampo(const EventoLivro *evento, const char *chave, int64_t *valor) {
    for (int i = 0; i < evento->quantidadeCampos; i++) {
        if (strcmp(evento->campos[i].chave, chave) == 0) {
            *valor = evento->campos[i].valor;
            return true;
        }
    }
    return false;
}

const char *nomeDoTipo(TipoEvento tipo) {
    if ((int)tipo < 0 || (int)tipo >= (int)EVENTO_QUANTIDADE_TIPOS) return NULL;
    return NOMES_TIPOS[tipo];
}

bool textoSeguroParaLivro(const char *texto) {
    if (texto == NULL || texto[0] == '\0') return false;
    for (const char *c = texto; *c; c++) {
        if (*c == ';' || *c == '=' || isspace((unsigned char)*c) || iscntrl((unsigned char)*c)) return false;
    }
    return true;
}

// Le exatamente n digitos a partir de texto
static bool lerDigitos(const char *texto, int n, int *valor) {
    *valor = 0;
    for (int i = 0; i < n; i++) {
        if (!isdigit((unsigned char)texto[i])) return false;
        *valor = *valor * 10 + (texto[i] - '0');
    }
    return true;
}

bool validarDataISO(const char *data) {
    int ano, mes, dia;
    if (strlen(data) != 10 || data[4] != '-' || data[7] != '-') return false;
    if (!lerDigitos(data, 4, &ano) || !lerDigitos(data + 5, 2, &mes) || !lerDigitos(data + 8, 2, &dia)) return false;
    return ano >= 1900 && mes >= 1 && mes <= 12 && dia >= 1 && dia <= 31;
}

// "AAAA-MM-DDTHH:MM:SS"
static bool validarDataHoraISO(const char *dataHora) {
    char data[11];
    int hora, minuto, segundo;
    if (strlen(dataHora) != 19 || dataHora[10] != 'T' || dataHora[13] != ':' || dataHora[16] != ':') return false;
    memcpy(data, dataHora, 10);
    data[10] = '\0';
    if (!validarDataISO(data)) return false;
    if (!lerDigitos(dataHora + 11, 2, &hora) || !lerDigitos(dataHora + 14, 2, &minuto)
        || !lerDigitos(dataHora + 17, 2, &segundo)) return false;
    return hora <= 23 && minuto <= 59 && segundo <= 59;
}

bool formatarLinhaLivro(const EventoLivro *evento, char *linha, size_t tamanho) {
    const char *tipo = nomeDoTipo(evento->tipo);
    if (tipo == NULL || evento->seq <= 0 || !validarDataHoraISO(evento->dataHora)
        || !textoSeguroParaLivro(evento->operador)) return false;

    int escritos = snprintf(linha, tamanho, "%" PRId64 ";%s;%s;%s",
                            evento->seq, evento->dataHora, evento->operador, tipo);
    if (escritos < 0 || (size_t)escritos >= tamanho) return false;
    size_t usado = (size_t)escritos;

    for (int i = 0; i < evento->quantidadeCampos; i++) {
        escritos = snprintf(linha + usado, tamanho - usado, ";%s=%" PRId64,
                            evento->campos[i].chave, evento->campos[i].valor);
        if (escritos < 0 || (size_t)escritos >= tamanho - usado) return false;
        usado += (size_t)escritos;
    }
    return true;
}

// Converte [inicio, fim) em inteiro com sinal opcional, sem aceitar sobras nem estouro
static bool lerInteiro(const char *inicio, const char *fim, int64_t *valor) {
    bool negativo = false;
    if (inicio < fim && *inicio == '-') { negativo = true; inicio++; }
    if (inicio == fim) return false;
    int64_t resultado = 0;
    for (const char *c = inicio; c < fim; c++) {
        if (!isdigit((unsigned char)*c)) return false;
        int digito = *c - '0';
        if (resultado > (INT64_MAX - digito) / 10) return false;
        resultado = resultado * 10 + digito;
    }
    *valor = negativo ? -resultado : resultado;
    return true;
}

// Copia [inicio, fim) para destino com terminador, se couber
static bool copiarTrecho(char *destino, size_t tamanho, const char *inicio, const char *fim) {
    size_t n = (size_t)(fim - inicio);
    if (n >= tamanho) return false;
    memcpy(destino, inicio, n);
    destino[n] = '\0';
    return true;
}

bool lerLinhaLivro(const char *linha, EventoLivro *evento) {
    *evento = novoEvento(EVENTO_ABERTURA);

    size_t tamanho = strcspn(linha, "\r\n"); // ignora a quebra de linha
    const char *fimLinha = linha + tamanho;
    const char *inicio = linha;
    int indice = 0;

    while (inicio <= fimLinha) {
        const char *fim = memchr(inicio, ';', (size_t)(fimLinha - inicio));
        if (fim == NULL) fim = fimLinha;

        switch (indice) {
            case 0:
                if (!lerInteiro(inicio, fim, &evento->seq) || evento->seq <= 0) return false;
                break;
            case 1:
                if (!copiarTrecho(evento->dataHora, sizeof evento->dataHora, inicio, fim)
                    || !validarDataHoraISO(evento->dataHora)) return false;
                break;
            case 2:
                if (!copiarTrecho(evento->operador, sizeof evento->operador, inicio, fim)
                    || !textoSeguroParaLivro(evento->operador)) return false;
                break;
            case 3: {
                char tipo[24];
                if (!copiarTrecho(tipo, sizeof tipo, inicio, fim)) return false;
                int encontrado = -1;
                for (int t = 0; t < EVENTO_QUANTIDADE_TIPOS; t++) {
                    if (strcmp(tipo, NOMES_TIPOS[t]) == 0) encontrado = t;
                }
                if (encontrado < 0) return false;
                evento->tipo = (TipoEvento)encontrado;
                break;
            }
            default: {
                if (fim - inicio >= 2 && inicio[0] == 'h' && inicio[1] == '=') {
                    // Hash da corrente: so pode ser o ultimo campo, com 64 hex minusculos
                    if (fim != fimLinha || fim - inicio != 2 + 64) return false;
                    for (const char *c = inicio + 2; c < fim; c++) {
                        if (!isdigit((unsigned char)*c) && (*c < 'a' || *c > 'f')) return false;
                    }
                    memcpy(evento->hash, inicio + 2, 64);
                    evento->hash[64] = '\0';
                    break;
                }
                const char *igual = memchr(inicio, '=', (size_t)(fim - inicio));
                if (igual == NULL) return false;
                char chave[LIVRO_TAM_CHAVE];
                int64_t valor;
                if (!copiarTrecho(chave, sizeof chave, inicio, igual)) return false;
                if (!lerInteiro(igual + 1, fim, &valor)) return false;
                if (!adicionarCampo(evento, chave, valor)) return false;
            }
        }
        indice++;
        inicio = fim + 1;
    }
    return indice >= 4; // seq, data, operador e tipo sao obrigatorios
}

// ---- Corrente de hashes ----

void calcularHashLinha(const char *conteudo, size_t tamanhoConteudo, const char *hashAnterior,
                       char hash[SHA256_TAMANHO_HEX]) {
    uint8_t resumo[SHA256_TAMANHO];
    Sha256 contexto;
    sha256Iniciar(&contexto);
    sha256Atualizar(&contexto, conteudo, tamanhoConteudo);
    sha256Atualizar(&contexto, ";", 1);
    sha256Atualizar(&contexto, hashAnterior, 64);
    sha256Finalizar(&contexto, resumo);

    static const char digitos[] = "0123456789abcdef";
    for (int i = 0; i < SHA256_TAMANHO; i++) {
        hash[2 * i] = digitos[resumo[i] >> 4];
        hash[2 * i + 1] = digitos[resumo[i] & 0x0f];
    }
    hash[64] = '\0';
}

bool formatarLinhaComHash(EventoLivro *evento, const char *hashAnterior, char *linha, size_t tamanho) {
    if (!formatarLinhaLivro(evento, linha, tamanho)) return false;
    size_t usado = strlen(linha);
    if (usado + 3 + 64 + 1 > tamanho) return false; // ";h=" + hash + '\0'
    calcularHashLinha(linha, usado, hashAnterior, evento->hash);
    memcpy(linha + usado, ";h=", 3);
    memcpy(linha + usado + 3, evento->hash, 65);
    return true;
}

void codigoDeConferencia(const char *hash, char codigo[LIVRO_TAM_ANCORA]) {
    memcpy(codigo, hash, LIVRO_TAM_ANCORA - 1);
    codigo[LIVRO_TAM_ANCORA - 1] = '\0';
}

const char *descreverProblema(ProblemaAuditoria problema) {
    switch (problema) {
        case AUDITORIA_OK: return "nenhum";
        case AUDITORIA_LINHA_MALFORMADA: return "linha malformada";
        case AUDITORIA_SEM_HASH: return "linha sem hash";
        case AUDITORIA_SEQ_FORA_DE_ORDEM: return "sequencia fora de ordem";
        case AUDITORIA_HASH_NAO_CONFERE: return "hash nao confere (linha alterada, removida ou inserida)";
    }
    return "desconhecido";
}

void iniciarAuditoria(Auditoria *auditoria, const char *ancora) {
    memset(auditoria, 0, sizeof *auditoria);
    memcpy(auditoria->hashAnterior, LIVRO_HASH_INICIAL, sizeof auditoria->hashAnterior);
    if (ancora != NULL) {
        size_t n = strlen(ancora);
        if (n > LIVRO_TAM_ANCORA - 1) n = LIVRO_TAM_ANCORA - 1;
        for (size_t i = 0; i < n; i++) auditoria->ancora[i] = (char)tolower((unsigned char)ancora[i]);
        auditoria->ancora[n] = '\0';
    }
}

static bool registrarProblema(Auditoria *auditoria, ProblemaAuditoria problema,
                              int numeroLinha, int64_t seq) {
    auditoria->problema = problema;
    auditoria->linhaDoProblema = numeroLinha;
    auditoria->seqDoProblema = seq;
    return false;
}

// Refaz as contas do caixa com os eventos, como o sistema fez ao vivo
static void recalcularCaixa(Auditoria *auditoria, const EventoLivro *evento) {
    int64_t valor;
    switch (evento->tipo) {
        case EVENTO_ABERTURA:
            if (obterCampo(evento, "valor", &valor)) auditoria->saldoRecalculado = valor;
            break;
        case EVENTO_VENDA:
            if (obterCampo(evento, "dinheiro", &valor)) auditoria->saldoRecalculado += valor;
            break;
        case EVENTO_SANGRIA:
            if (obterCampo(evento, "valor", &valor)) auditoria->saldoRecalculado -= valor;
            break;
        case EVENTO_FECHAMENTO:
            auditoria->fechamentos++;
            if (!obterCampo(evento, "esperado", &valor) || valor != auditoria->saldoRecalculado) {
                auditoria->fechamentosDivergentes++;
            }
            break;
        default:
            break;
    }
}

bool auditarLinha(Auditoria *auditoria, const char *linha, int numeroLinha) {
    if (auditoria->problema != AUDITORIA_OK) return false;

    EventoLivro evento;
    if (!lerLinhaLivro(linha, &evento)) {
        return registrarProblema(auditoria, AUDITORIA_LINHA_MALFORMADA, numeroLinha, 0);
    }
    if (evento.hash[0] == '\0') {
        return registrarProblema(auditoria, AUDITORIA_SEM_HASH, numeroLinha, evento.seq);
    }
    if (evento.seq <= auditoria->ultimoSeq) {
        return registrarProblema(auditoria, AUDITORIA_SEQ_FORA_DE_ORDEM, numeroLinha, evento.seq);
    }

    // O conteudo e tudo antes do ";h=" final
    size_t tamanhoLinha = strcspn(linha, "\r\n");
    size_t tamanhoConteudo = tamanhoLinha - (3 + 64);
    char hashCalculado[SHA256_TAMANHO_HEX];
    calcularHashLinha(linha, tamanhoConteudo, auditoria->hashAnterior, hashCalculado);
    if (strcmp(hashCalculado, evento.hash) != 0) {
        return registrarProblema(auditoria, AUDITORIA_HASH_NAO_CONFERE, numeroLinha, evento.seq);
    }

    memcpy(auditoria->hashAnterior, evento.hash, sizeof auditoria->hashAnterior);
    auditoria->ultimoSeq = evento.seq;
    auditoria->linhasConferidas++;
    recalcularCaixa(auditoria, &evento);

    if (auditoria->ancora[0] != '\0' && evento.tipo == EVENTO_FECHAMENTO
        && strncmp(evento.hash, auditoria->ancora, strlen(auditoria->ancora)) == 0) {
        auditoria->ancoraEncontrada = true;
        auditoria->seqDaAncora = evento.seq;
    }
    return true;
}

// ---- Resumo por periodo ----

bool iniciarResumo(ResumoPeriodo *resumo, const char *inicio, const char *fim) {
    if (!validarDataISO(inicio) || !validarDataISO(fim) || strcmp(inicio, fim) > 0) return false;
    memset(resumo, 0, sizeof *resumo);
    memcpy(resumo->inicio, inicio, 11);
    memcpy(resumo->fim, fim, 11);
    return true;
}

static bool dentroDoPeriodo(const ResumoPeriodo *resumo, const EventoLivro *evento) {
    // Datas ISO ordenam como texto: basta comparar os 10 primeiros caracteres
    return strncmp(evento->dataHora, resumo->inicio, 10) >= 0
        && strncmp(evento->dataHora, resumo->fim, 10) <= 0;
}

static void somarProduto(ResumoPeriodo *resumo, int codigo, int64_t quantidade, Centavos valor) {
    for (int i = 0; i < resumo->quantidadeProdutos; i++) {
        if (resumo->produtos[i].codigoProduto == codigo) {
            resumo->produtos[i].quantidade += quantidade;
            resumo->produtos[i].valor += valor;
            return;
        }
    }
    if (resumo->quantidadeProdutos == RESUMO_MAX_PRODUTOS) {
        resumo->produtosDescartados = true;
        return;
    }
    VendaPorProduto *novo = &resumo->produtos[resumo->quantidadeProdutos++];
    novo->codigoProduto = codigo;
    novo->quantidade = quantidade;
    novo->valor = valor;
}

void acumularNoResumo(ResumoPeriodo *resumo, const EventoLivro *evento) {
    if (!dentroDoPeriodo(resumo, evento)) return;
    int64_t valor;

    switch (evento->tipo) {
        case EVENTO_VENDA:
            resumo->vendas++;
            if (obterCampo(evento, "total", &valor)) resumo->total += valor;
            if (obterCampo(evento, "dinheiro", &valor)) resumo->dinheiro += valor;
            if (obterCampo(evento, "cartao", &valor)) resumo->cartao += valor;
            break;
        case EVENTO_ITEM: {
            int64_t produto, quantidade, unitario;
            if (obterCampo(evento, "produto", &produto) && obterCampo(evento, "qtd", &quantidade)
                && obterCampo(evento, "unit", &unitario)) {
                somarProduto(resumo, (int)produto, quantidade, unitario * quantidade);
            }
            break;
        }
        case EVENTO_SANGRIA:
            if (obterCampo(evento, "valor", &valor)) resumo->sangrias += valor;
            break;
        default:
            break;
    }
}

static int compararMaisVendidos(const void *a, const void *b) {
    const VendaPorProduto *x = a;
    const VendaPorProduto *y = b;
    if (x->quantidade != y->quantidade) return x->quantidade < y->quantidade ? 1 : -1;
    return x->codigoProduto - y->codigoProduto; // empate: menor codigo primeiro
}

void ordenarProdutosMaisVendidos(ResumoPeriodo *resumo) {
    qsort(resumo->produtos, (size_t)resumo->quantidadeProdutos, sizeof resumo->produtos[0],
          compararMaisVendidos);
}

// ---- Estoque reconstruido (replay) ----

bool iniciarReconstrucao(ReconstrucaoEstoque *reconstrucao, const char *ate) {
    memset(reconstrucao, 0, sizeof *reconstrucao);
    if (ate == NULL || ate[0] == '\0') return true;
    if (!validarDataISO(ate)) return false;
    memcpy(reconstrucao->ate, ate, 11);
    return true;
}

static EstoqueNoLivro *produtoNaReconstrucao(ReconstrucaoEstoque *reconstrucao, int codigo, bool criar) {
    for (int i = 0; i < reconstrucao->quantidade; i++) {
        if (reconstrucao->produtos[i].codigoProduto == codigo) return &reconstrucao->produtos[i];
    }
    if (!criar) return NULL;
    if (reconstrucao->quantidade == RESUMO_MAX_PRODUTOS) {
        reconstrucao->produtosDescartados = true;
        return NULL;
    }
    EstoqueNoLivro *novo = &reconstrucao->produtos[reconstrucao->quantidade++];
    novo->codigoProduto = codigo;
    return novo;
}

void aplicarNaReconstrucao(ReconstrucaoEstoque *reconstrucao, const EventoLivro *evento) {
    if (reconstrucao->ate[0] != '\0' && strncmp(evento->dataHora, reconstrucao->ate, 10) > 0) return;

    int64_t produto, valor;
    if (!obterCampo(evento, "produto", &produto)) return;
    EstoqueNoLivro *item;
    switch (evento->tipo) {
        case EVENTO_INVENTARIO:
        case EVENTO_PRODUTO_CRIADO:
            item = produtoNaReconstrucao(reconstrucao, (int)produto, true);
            if (item && obterCampo(evento, "estoque", &valor)) {
                item->estoque = valor;
                item->ativo = true;
            }
            break;
        case EVENTO_ITEM:
            item = produtoNaReconstrucao(reconstrucao, (int)produto, true);
            if (item && obterCampo(evento, "qtd", &valor)) item->estoque -= valor;
            break;
        case EVENTO_AJUSTE:
            item = produtoNaReconstrucao(reconstrucao, (int)produto, true);
            if (item && obterCampo(evento, "delta", &valor)) item->estoque += valor;
            break;
        case EVENTO_PRODUTO_EXCLUIDO:
            item = produtoNaReconstrucao(reconstrucao, (int)produto, false);
            if (item) item->ativo = false;
            break;
        default:
            break;
    }
}

bool estoqueReconstruido(const ReconstrucaoEstoque *reconstrucao, int codigo, int64_t *estoque) {
    for (int i = 0; i < reconstrucao->quantidade; i++) {
        const EstoqueNoLivro *item = &reconstrucao->produtos[i];
        if (item->codigoProduto == codigo && item->ativo) {
            *estoque = item->estoque;
            return true;
        }
    }
    return false;
}
