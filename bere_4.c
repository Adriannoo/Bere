#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>
#include "plataforma.h"
#include "dinheiro.h"
#include "regras.h"
#include "livro.h"
#include <stdbool.h>
#include <errno.h>
#include <string.h>
#include <ctype.h>

// Definicoes de arquivos e constantes
#define ARQUIVO_LOG "dados/relatorios.log"
#define ARQUIVO_USUARIOS "dados/usuarios.dat"
#define ARQUIVO_CLIENTES "dados/clientes.dat"
#define ARQUIVO_CATEGORIAS "dados/categorias.dat"
#define ARQUIVO_PRODUTOS "dados/produtos.dat"
#define ARQUIVO_LIVRO "dados/livro.csv"
#define MAX_ITENS_CARRINHO 100

// Cabecalho do arquivo de produtos a partir da versao com valores em centavos.
// Arquivos sem este cabecalho sao da versao antiga (float) e sao convertidos na leitura.
#define ASSINATURA_PRODUTOS "BERE"
#define VERSAO_PRODUTOS 2u

// =============================================================================
// ESTRUTURAS DE DADOS (AGORA COM LISTAS LIGADAS)
// =============================================================================

// Níveis de permissão
// enum é um tipo de dado que permite definir um conjunto de constantes nomeadas em C.
// No código, Permissao é um enum que define os níveis de permissão COLABORADOR e ADMINISTRADOR
typedef enum {
    COLABORADOR,
    ADMINISTRADOR
} Permissao;

// Estrutura para guardar informações de um Usuário
typedef struct {
    int codigo;
    char nome[100];
    char login[50];
    char senha[50];
    Permissao permissao; // Adicionado o campo de permissão
} Usuario;

// Nó da lista de Usuários
typedef struct NodeUsuario {
    Usuario dados;
    struct NodeUsuario *proximo;
} NodeUsuario;

// Estrutura para guardar informações de um Cliente
typedef struct {
    int codigo;
    char nomeCompleto[100];
    char nomeSocial[100];
    char cpf[15];
    char endereco[100];
    char bairro[50];
    char celular[20];
} Cliente;

// Nó da lista de Clientes
typedef struct NodeCliente {
    Cliente dados;
    struct NodeCliente *proximo;
} NodeCliente;

// Estrutura para guardar informações de uma Categoria
typedef struct {
    int codigo;
    char nome[100];
} Categoria;

// Nó da lista de Categorias
typedef struct NodeCategoria {
    Categoria dados;
    struct NodeCategoria *proximo;
} NodeCategoria;

// Estrutura para guardar informações de um Produto
typedef struct {
    int codigo;
    char nomeProduto[100];
    int codigoCategoria; // Referencia a categoria pelo código
    Centavos precoCompra;
    int64_t margem;      // Margem de lucro em centesimos de ponto percentual (35,5% = 3550)
    Centavos precoVenda;
    int estoque;
    int estoqueMinimo;
} Produto;

// Formato gravado pela versao antiga (valores em float), usado so para migrar o arquivo
typedef struct {
    int codigo;
    char nomeProduto[100];
    int codigoCategoria;
    float precoCompra;
    float percentual;
    float precoVenda;
    int estoque;
    int estoqueMinimo;
} ProdutoLegado;

// Nó da lista de Produtos
typedef struct NodeProduto {
    Produto dados;
    struct NodeProduto *proximo;
} NodeProduto;

// Estrutura para item no carrinho de compras
typedef struct {
    int codigoProduto;
    char descricao[100];
    Centavos precoUnitario;
    int quantidade;
    Centavos subtotal;
} ItemVenda;

// =============================================================================
// VARIÁVEIS GLOBAIS E CABEÇAS DAS LISTAS
// =============================================================================

// Definindo ponteiro para as listas ligadas
NodeUsuario *listaUsuarios = NULL;
NodeCliente *listaClientes = NULL;
NodeCategoria *listaCategorias = NULL;
NodeProduto *listaProdutos = NULL;

Usuario usuarioLogado; // Variável global para o usuário logado

// Todos os valores em centavos (ver nucleo/dinheiro.h)
const Centavos SALDO_MINIMO = 5000; // R$ 50,00
Centavos totalCaixa = 0;
Centavos totalVendas = 0;
Centavos totalSangrias = 0;
int caixaAberto = 0;
int proximoNumeroVenda = 1;
Centavos vAbre = 0;
Centavos totalDinheiroF = 0, totalCartaoF = 0;

// Contadores para o tipo de venda
int numVendasDinheiro = 0;
int numVendasCartao = 0;
int numVendasMisto = 0;

// =============================================================================
// PROTÓTIPOS DE FUNÇÕES
// =============================================================================

// Funções de Menu
void menu_principal(void);
void exibirMenuPrincipal(void);
void menuGerenciamento(void);
void menuVendas(void);
void menuAberturaCaixa(void);
void menuFechamentoCaixa(void);
void menuRelatorios(void);
void menu_pagamento(Centavos valorAPagar, ItemVenda carrinho[], int numItens);
void menu_novaVenda(void);

// Funções de Cadastro (Create)
void cadastrarUsuario(void);
void cadastrarCliente(void);
void cadastrarCategoria(void);
void cadastrarProduto(void);

// Funções de Exclusão (Delete)
void excluirUsuario(void);
void excluirCliente(void);
void excluirCategoria(void);
void excluirProduto(void);

// Funções de Exibição (Read)
void exibirUsuarios(void);
void exibirClientes(void);
void exibirCategorias(bool comPause);
void exibirProdutos(void);
void exibirRelatorioVendas(void);
void exibirLogs(void);

// Funções de Persistência (Salvar/Carregar)
void salvarTudo(void);
void carregarTudo(void);
void salvarUsuarios(void);
void carregarUsuarios(void);
void salvarClientes(void);
void carregarClientes(void);
void salvarCategorias(void);
void carregarCategorias(void);
void salvarProdutos(void);
void carregarProdutos(void);

// Funções de Liberação de Memória
void liberarListas(void);
void liberarListaUsuarios(void);
void liberarListaClientes(void);
void liberarListaCategorias(void);
void liberarListaProdutos(void);

// Funções Auxiliares e de Negócio
void registrarLog(const char *mensagem);
void verificarEstoqueMinimo(void);
void retiradaCaixa(void);
int obterProximoCodigoUsuario(void);
int obterProximoCodigoCliente(void);
int obterProximoCodigoCategoria(void);
int obterProximoCodigoProduto(void);
const char* obterNomeCategoria(int codCategoria);

// Funções de Login
bool fazerLogin(void);

// =============================================================================
// FUNÇÃO MAIN
// =============================================================================

static void descartarEntrada(void) {
    int caractere;
    while ((caractere = getchar()) != '\n' && caractere != EOF) {}
}

// Le uma linha inteira do teclado e converte para centesimos ("49,80" ou "49.80").
// Consome o Enter, entao nao precisa de descartarEntrada() depois.
static bool lerValorDigitado(int64_t *centesimos) {
    char linha[64];
    if (!fgets(linha, sizeof linha, stdin)) return false;
    if (strchr(linha, '\n') == NULL) { // linha maior que o buffer: descarta o resto e recusa
        descartarEntrada();
        return false;
    }
    return lerValorDecimal(linha, centesimos);
}

// Atalho para usar valores em printf: cada chamada usa um dos buffers da fila,
// o que permite ate 4 valores no mesmo printf.
static const char *reais(Centavos valor) {
    static char buffers[4][TAMANHO_TEXTO_CENTAVOS];
    static int proximo = 0;
    char *buffer = buffers[proximo];
    proximo = (proximo + 1) % 4;
    return formatarCentavos(valor, buffer, TAMANHO_TEXTO_CENTAVOS);
}

// =============================================================================
// LIVRO-CAIXA (dados/livro.csv): gravacao e leitura do arquivo de eventos
// O formato e as contas ficam em nucleo/livro.c; aqui ficam so os arquivos.
// =============================================================================

static int64_t proximoSeqLivro = 1; // seq global: nunca volta a 1, nem no fechamento
static char ultimoHashLivro[SHA256_TAMANHO_HEX] = LIVRO_HASH_INICIAL; // elo da proxima linha

// Login do operador como aparece no livro. Logins antigos com espaco ou ';'
// nao cabem no formato, entao viram "usuario_<codigo>".
static void operadorAtual(char *destino, size_t tamanho) {
    if (usuarioLogado.login[0] == '\0') snprintf(destino, tamanho, "sistema");
    else if (textoSeguroParaLivro(usuarioLogado.login)) snprintf(destino, tamanho, "%s", usuarioLogado.login);
    else snprintf(destino, tamanho, "usuario_%d", usuarioLogado.codigo);
}

// Grava os eventos no fim do livro, todos de uma vez, e forca a ida ao disco.
// Preenche seq, data, operador e hash. So avanca seq e corrente se tudo foi gravado.
static bool gravarNoLivro(EventoLivro eventos[], int quantidade) {
    char dataHora[LIVRO_TAM_DATA], operador[LIVRO_TAM_OPERADOR];
    if (!dataHoraAtualISO(dataHora, sizeof dataHora)) return false;
    operadorAtual(operador, sizeof operador);

    size_t capacidade = (size_t)quantidade * (LIVRO_TAM_LINHA + 1);
    char *texto = malloc(capacidade);
    if (!texto) return false;
    char hashAnterior[SHA256_TAMANHO_HEX];
    memcpy(hashAnterior, ultimoHashLivro, sizeof hashAnterior);
    size_t usado = 0;
    for (int i = 0; i < quantidade; i++) {
        eventos[i].seq = proximoSeqLivro + i;
        memcpy(eventos[i].dataHora, dataHora, sizeof dataHora);
        memcpy(eventos[i].operador, operador, sizeof operador);
        if (!formatarLinhaComHash(&eventos[i], hashAnterior, texto + usado, LIVRO_TAM_LINHA)) {
            free(texto);
            return false;
        }
        memcpy(hashAnterior, eventos[i].hash, sizeof hashAnterior);
        usado += strlen(texto + usado);
        texto[usado++] = '\n';
    }

    FILE *arquivo = fopen(ARQUIVO_LIVRO, "ab"); // binario: '\n' fica '\n' tambem no Windows
    bool gravado = arquivo != NULL
                   && fwrite(texto, 1, usado, arquivo) == usado
                   && sincronizarArquivo(arquivo);
    if (arquivo && fclose(arquivo) != 0) gravado = false;
    free(texto);

    if (gravado) {
        proximoSeqLivro += quantidade;
        memcpy(ultimoHashLivro, hashAnterior, sizeof ultimoHashLivro);
    } else {
        perror("Erro ao gravar no livro-caixa");
    }
    return gravado;
}

static bool gravarEventoNoLivro(EventoLivro evento) {
    return gravarNoLivro(&evento, 1);
}

// Converte um livro da etapa 1 (v1, sem hash) para o formato encadeado (v2).
// O original fica guardado como livro.v1.bak. Linhas ilegiveis ficam de fora.
static bool migrarLivroV1(FILE *original) {
    FILE *novo = fopen(ARQUIVO_LIVRO ".novo", "wb");
    if (!novo || fputs(LIVRO_CABECALHO "\n", novo) == EOF) {
        perror("Erro ao converter o livro-caixa");
        if (novo) fclose(novo);
        return false;
    }
    char linha[LIVRO_TAM_LINHA + 2], saida[LIVRO_TAM_LINHA];
    char hashAnterior[SHA256_TAMANHO_HEX] = LIVRO_HASH_INICIAL;
    int convertidas = 0, descartadas = 0;
    bool ok = true;
    while (ok && fgets(linha, sizeof linha, original)) {
        if (linha[0] == '#' || linha[0] == '\n' || linha[0] == '\r') continue;
        EventoLivro evento;
        if (!lerLinhaLivro(linha, &evento)) { descartadas++; continue; }
        ok = formatarLinhaComHash(&evento, hashAnterior, saida, sizeof saida)
             && fputs(saida, novo) != EOF && fputc('\n', novo) != EOF;
        memcpy(hashAnterior, evento.hash, sizeof hashAnterior);
        convertidas++;
    }
    ok = ok && sincronizarArquivo(novo);
    if (fclose(novo) != 0) ok = false;
    fclose(original);

    remove(ARQUIVO_LIVRO ".v1.bak");
    if (!ok || rename(ARQUIVO_LIVRO, ARQUIVO_LIVRO ".v1.bak") != 0
        || rename(ARQUIVO_LIVRO ".novo", ARQUIVO_LIVRO) != 0) {
        perror("Erro ao substituir o livro-caixa convertido");
        return false;
    }
    printf("Livro-caixa convertido para o formato com hash (%d linhas", convertidas);
    if (descartadas > 0) printf(", %d ilegiveis deixadas de fora", descartadas);
    printf("). Original guardado em %s.v1.bak\n", ARQUIVO_LIVRO);
    return true;
}

// Abre o livro ao iniciar: cria o arquivo na primeira vez (com o inventario dos
// produtos que ja existem), converte o formato antigo ou retoma seq e corrente
// a partir das linhas gravadas, conferindo a corrente pelo caminho.
static bool prepararLivro(void) {
    FILE *arquivo = fopen(ARQUIVO_LIVRO, "rb");
    if (arquivo == NULL) {
        arquivo = fopen(ARQUIVO_LIVRO, "wb");
        if (!arquivo || fputs(LIVRO_CABECALHO "\n", arquivo) == EOF || !sincronizarArquivo(arquivo)) {
            perror("Erro ao criar o livro-caixa");
            if (arquivo) fclose(arquivo);
            return false;
        }
        fclose(arquivo);
        // Ponto de partida: o estoque de cada produto cadastrado antes do livro existir
        for (NodeProduto *p = listaProdutos; p; p = p->proximo) {
            EventoLivro inventario = novoEvento(EVENTO_INVENTARIO);
            adicionarCampo(&inventario, "produto", p->dados.codigo);
            adicionarCampo(&inventario, "estoque", p->dados.estoque);
            if (!gravarEventoNoLivro(inventario)) return false;
        }
        return true;
    }

    char linha[LIVRO_TAM_LINHA + 2];
    if (!fgets(linha, sizeof linha, arquivo)) linha[0] = '\0';
    if (strncmp(linha, LIVRO_CABECALHO_V1, strlen(LIVRO_CABECALHO_V1)) == 0) {
        rewind(arquivo);
        if (!migrarLivroV1(arquivo)) return false;
        return prepararLivro(); // reabre ja no formato novo
    }
    if (strncmp(linha, LIVRO_CABECALHO, strlen(LIVRO_CABECALHO)) != 0) {
        fprintf(stderr, "O arquivo %s nao e um livro-caixa reconhecido.\n", ARQUIVO_LIVRO);
        fclose(arquivo);
        return false;
    }

    Auditoria auditoria;
    iniciarAuditoria(&auditoria, NULL);
    int numeroLinha = 1;
    bool terminaComQuebra = true;
    while (fgets(linha, sizeof linha, arquivo)) {
        size_t tamanho = strlen(linha);
        terminaComQuebra = tamanho > 0 && linha[tamanho - 1] == '\n';
        if (!terminaComQuebra && !feof(arquivo)) { // linha maior que o limite: descarta o resto
            int c;
            while ((c = fgetc(arquivo)) != '\n' && c != EOF) {}
            terminaComQuebra = (c == '\n');
        }
        numeroLinha++;
        auditarLinha(&auditoria, linha, numeroLinha);
        // A proxima linha se encadeia a ultima linha legivel, mesmo se houver problema antes
        EventoLivro evento;
        if (lerLinhaLivro(linha, &evento) && evento.hash[0] != '\0') {
            if (evento.seq >= proximoSeqLivro) proximoSeqLivro = evento.seq + 1;
            memcpy(ultimoHashLivro, evento.hash, sizeof ultimoHashLivro);
        }
    }
    fclose(arquivo);

    if (auditoria.problema != AUDITORIA_OK) {
        printf("ATENCAO: o livro-caixa tem um problema na linha %d (%s).\n",
               auditoria.linhaDoProblema, descreverProblema(auditoria.problema));
        printf("Confira em Relatorios > Auditar livro-caixa.\n");
        pausarTela();
    }
    if (!terminaComQuebra) {
        // Gravacao interrompida no meio de uma linha: comeca a proxima numa linha nova
        arquivo = fopen(ARQUIVO_LIVRO, "ab");
        if (!arquivo || fputc('\n', arquivo) == EOF || !sincronizarArquivo(arquivo)) {
            perror("Erro ao reparar o fim do livro-caixa");
            if (arquivo) fclose(arquivo);
            return false;
        }
        fclose(arquivo);
    }
    return true;
}

// Relatorios > Auditar: refaz a corrente inteira, recalcula o caixa e,
// se o administrador informar, confere o codigo anotado num fechamento.
static void auditarLivroCaixa(void) {
    if (usuarioLogado.permissao != ADMINISTRADOR) {
        printf("\n>> ACESSO NEGADO: Apenas administradores podem auditar o livro-caixa.\n");
        pausarTela();
        return;
    }
    limparTela();
    exibirCabecalho("AUDITORIA DO LIVRO-CAIXA");
    char ancora[32];
    printf("Codigo de conferencia de um fechamento (8 caracteres, Enter para pular): ");
    if (!fgets(ancora, sizeof ancora, stdin)) ancora[0] = '\0';
    if (strchr(ancora, '\n') == NULL && !feof(stdin)) descartarEntrada();
    ancora[strcspn(ancora, "\r\n")] = '\0';
    if (ancora[0] != '\0' && strlen(ancora) != LIVRO_TAM_ANCORA - 1) {
        printf(">> ERRO: O codigo tem %d caracteres.\n", LIVRO_TAM_ANCORA - 1);
        pausarTela();
        return;
    }

    FILE *arquivo = fopen(ARQUIVO_LIVRO, "rb");
    if (!arquivo) {
        printf(">> ERRO: Livro-caixa nao encontrado.\n");
        pausarTela();
        return;
    }
    Auditoria auditoria;
    iniciarAuditoria(&auditoria, ancora);
    char linha[LIVRO_TAM_LINHA + 2];
    int numeroLinha = 0;
    while (fgets(linha, sizeof linha, arquivo)) {
        numeroLinha++;
        if (numeroLinha == 1) continue; // cabecalho, ja conferido ao iniciar
        if (!auditarLinha(&auditoria, linha, numeroLinha)) break;
    }
    fclose(arquivo);

    char codigo[LIVRO_TAM_ANCORA];
    codigoDeConferencia(auditoria.hashAnterior, codigo);
    limparTela();
    exibirCabecalho("AUDITORIA DO LIVRO-CAIXA");
    exibirLinha("Registros conferidos: %d", auditoria.linhasConferidas);
    exibirLinha("Ultimo registro valido: #%lld | codigo atual: %s",
                (long long)auditoria.ultimoSeq, codigo);
    exibirLinha("Fechamentos conferidos: %d | divergentes: %d",
                auditoria.fechamentos, auditoria.fechamentosDivergentes);
    exibirSeparador();
    if (auditoria.problema == AUDITORIA_OK) {
        exibirLinha("OK  Corrente integra: nenhuma linha alterada, removida ou inserida.");
    } else {
        exibirLinha("ALERTA  Problema na linha %d do arquivo", auditoria.linhaDoProblema);
        exibirLinha("        %s", descreverProblema(auditoria.problema));
        if (auditoria.seqDoProblema > 0) exibirLinha("        registro #%lld", (long long)auditoria.seqDoProblema);
    }
    if (ancora[0] != '\0') {
        if (auditoria.ancoraEncontrada) {
            exibirLinha("OK  Codigo %s confere com o fechamento #%lld.", auditoria.ancora,
                        (long long)auditoria.seqDaAncora);
        } else {
            exibirLinha("ALERTA  Codigo %s nao corresponde a nenhum fechamento valido:", auditoria.ancora);
            exibirLinha("        o livro pode ter sido truncado ou recalculado.");
        }
    }
    exibirSeparador();
    pausarTela();
}

// Le uma data AAAA-MM-DD do teclado; vazio usa a data de hoje
static bool lerDataDigitada(const char *rotulo, char data[11]) {
    char linha[32], hoje[LIVRO_TAM_DATA];
    printf("%s (AAAA-MM-DD, Enter para hoje): ", rotulo);
    if (!fgets(linha, sizeof linha, stdin)) return false;
    if (strchr(linha, '\n') == NULL) { descartarEntrada(); return false; }
    linha[strcspn(linha, "\r\n")] = '\0';
    if (linha[0] == '\0') {
        if (!dataHoraAtualISO(hoje, sizeof hoje)) return false;
        memcpy(data, hoje, 10);
        data[10] = '\0';
        return true;
    }
    if (!validarDataISO(linha)) return false;
    memcpy(data, linha, 11);
    return true;
}

static const char *nomeDoProduto(int codigo) {
    for (NodeProduto *p = listaProdutos; p; p = p->proximo) {
        if (p->dados.codigo == codigo) return p->dados.nomeProduto;
    }
    return "(produto excluido)";
}

// Le o livro inteiro (ou ate a data) e reconstroi o estoque de cada produto
static bool reconstruirEstoquePeloLivro(ReconstrucaoEstoque *reconstrucao, int *invalidas) {
    FILE *arquivo = fopen(ARQUIVO_LIVRO, "rb");
    if (!arquivo) return false;
    char linha[LIVRO_TAM_LINHA + 2];
    *invalidas = 0;
    while (fgets(linha, sizeof linha, arquivo)) {
        if (linha[0] == '#' || linha[0] == '\n' || linha[0] == '\r') continue;
        EventoLivro evento;
        if (lerLinhaLivro(linha, &evento)) aplicarNaReconstrucao(reconstrucao, &evento);
        else (*invalidas)++;
    }
    fclose(arquivo);
    return true;
}

static NodeProduto *buscarProduto(int codigo) {
    for (NodeProduto *p = listaProdutos; p; p = p->proximo) {
        if (p->dados.codigo == codigo) return p;
    }
    return NULL;
}

// Contagem fisica: o administrador informa quanto ha na prateleira; a diferenca
// para o livro vira um AJUSTE gravado no livro, e o cadastro passa a esse valor.
static void ajustarPorContagem(const ReconstrucaoEstoque *reconstrucao) {
    int codigo, contado;
    printf("\nCodigo do produto para ajustar pela contagem fisica (0 para sair): ");
    if (scanf("%d", &codigo) != 1) codigo = 0;
    descartarEntrada();
    if (codigo == 0) return;
    NodeProduto *produto = buscarProduto(codigo);
    if (!produto) { printf(">> ERRO: Produto nao encontrado.\n"); return; }
    printf("Quantidade contada na prateleira: ");
    if (scanf("%d", &contado) != 1 || contado < 0) {
        descartarEntrada();
        printf(">> ERRO: Quantidade invalida.\n");
        return;
    }
    descartarEntrada();

    int64_t noLivro = produto->dados.estoque; // produto fora do livro: parte do cadastro
    estoqueReconstruido(reconstrucao, codigo, &noLivro);
    EventoLivro ajuste = novoEvento(EVENTO_AJUSTE);
    adicionarCampo(&ajuste, "produto", codigo);
    adicionarCampo(&ajuste, "delta", contado - noLivro);
    adicionarCampo(&ajuste, "estoque", contado);
    if (!gravarEventoNoLivro(ajuste)) {
        printf(">> ERRO: Nao foi possivel registrar o ajuste no livro-caixa. Nada mudou.\n");
        return;
    }
    produto->dados.estoque = contado;
    salvarProdutos();
    printf(">> Ajuste registrado: %s passou a %d (diferenca %+lld).\n",
           produto->dados.nomeProduto, contado, (long long)(contado - noLivro));
}

// Relatorios > Conferir estoque: compara o cadastro com o estoque que o livro
// diz que deveria existir, ou mostra o estoque numa data passada.
static void conferirEstoquePeloLivro(void) {
    if (usuarioLogado.permissao != ADMINISTRADOR) {
        printf("\n>> ACESSO NEGADO: Apenas administradores podem conferir o estoque.\n");
        pausarTela();
        return;
    }
    static ReconstrucaoEstoque reconstrucao; // ~6 KB: fora da pilha
    char data[32];
    limparTela();
    exibirCabecalho("CONFERIR ESTOQUE PELO LIVRO-CAIXA");
    printf("Estoque em qual data? (AAAA-MM-DD, Enter para agora): ");
    if (!fgets(data, sizeof data, stdin)) data[0] = '\0';
    if (strchr(data, '\n') == NULL && !feof(stdin)) descartarEntrada();
    data[strcspn(data, "\r\n")] = '\0';
    bool historico = data[0] != '\0';
    int invalidas = 0;
    if (!iniciarReconstrucao(&reconstrucao, data)) {
        printf(">> ERRO: Data invalida.\n");
        pausarTela();
        return;
    }
    if (!reconstruirEstoquePeloLivro(&reconstrucao, &invalidas)) {
        printf(">> ERRO: Livro-caixa nao encontrado.\n");
        pausarTela();
        return;
    }

    limparTela();
    if (historico) {
        exibirCabecalho("ESTOQUE NO FIM DO DIA (LIVRO-CAIXA)");
        exibirLinha("Data: %s", reconstrucao.ate);
        exibirSeparador();
        exibirLinha("%-4s | %-50s | %14s", "COD", "PRODUTO", "ESTOQUE");
        int mostrados = 0;
        for (int i = 0; i < reconstrucao.quantidade; i++) {
            const EstoqueNoLivro *item = &reconstrucao.produtos[i];
            if (!item->ativo) continue;
            exibirLinha("%-4d | %-50.50s | %14lld", item->codigoProduto,
                        nomeDoProduto(item->codigoProduto), (long long)item->estoque);
            mostrados++;
        }
        if (mostrados == 0) exibirLinha("Nenhum produto no livro ate essa data.");
        exibirSeparador();
        pausarTela();
        return;
    }

    exibirCabecalho("CONFERIR ESTOQUE PELO LIVRO-CAIXA");
    exibirLinha("%-4s | %-30s | %10s | %10s | %8s", "COD", "PRODUTO", "LIVRO", "CADASTRO", "DIFERENCA");
    exibirSeparador();
    int divergentes = 0;
    for (NodeProduto *p = listaProdutos; p; p = p->proximo) {
        int64_t noLivro;
        if (!estoqueReconstruido(&reconstrucao, p->dados.codigo, &noLivro)) {
            exibirLinha("%-4d | %-30.30s | %10s | %10d | %8s", p->dados.codigo,
                        p->dados.nomeProduto, "-", p->dados.estoque, "fora");
            divergentes++;
            continue;
        }
        int64_t diferenca = p->dados.estoque - noLivro;
        if (diferenca != 0) divergentes++;
        exibirLinha("%-4d | %-30.30s | %10lld | %10d | %+8lld", p->dados.codigo,
                    p->dados.nomeProduto, (long long)noLivro, p->dados.estoque, (long long)diferenca);
    }
    exibirSeparador();
    if (divergentes == 0) exibirLinha("OK  Cadastro e livro-caixa conferem.");
    else exibirLinha("ALERTA  %d produto(s) com diferenca entre cadastro e livro.", divergentes);
    exibirSeparador();
    if (invalidas > 0) printf("Aviso: %d linha(s) do livro nao puderam ser lidas.\n", invalidas);
    if (reconstrucao.produtosDescartados) printf("Aviso: mais de %d produtos no livro; conferencia parcial.\n", RESUMO_MAX_PRODUTOS);

    if (divergentes > 0) {
        printf("\nCorrigir o cadastro com os valores do livro? (s/n): ");
        char confirma = 'n';
        if (scanf(" %c", &confirma) != 1) confirma = 'n';
        descartarEntrada();
        if (tolower(confirma) == 's') {
            int corrigidos = 0;
            for (NodeProduto *p = listaProdutos; p; p = p->proximo) {
                int64_t noLivro;
                if (estoqueReconstruido(&reconstrucao, p->dados.codigo, &noLivro)
                    && noLivro != p->dados.estoque) {
                    char logMsg[160];
                    snprintf(logMsg, sizeof logMsg, "Estoque de '%.60s' corrigido pelo livro: %d -> %lld",
                             p->dados.nomeProduto, p->dados.estoque, (long long)noLivro);
                    registrarLog(logMsg);
                    p->dados.estoque = (int)noLivro;
                    corrigidos++;
                }
            }
            salvarProdutos();
            printf(">> %d produto(s) corrigido(s) pelo livro.\n", corrigidos);
        }
    }
    ajustarPorContagem(&reconstrucao);
    pausarTela();
}

static void exibirVendasPorPeriodo(void) {
    static ResumoPeriodo resumo; // ~6 KB: fora da pilha
    char inicio[11], fim[11];

    limparTela();
    exibirCabecalho("VENDAS POR PERIODO (LIVRO-CAIXA)");
    if (!lerDataDigitada("Data inicial", inicio) || !lerDataDigitada("Data final", fim)
        || !iniciarResumo(&resumo, inicio, fim)) {
        printf(">> ERRO: Periodo invalido.\n");
        pausarTela();
        return;
    }

    FILE *arquivo = fopen(ARQUIVO_LIVRO, "rb");
    if (!arquivo) {
        printf(">> ERRO: Livro-caixa nao encontrado.\n");
        pausarTela();
        return;
    }
    char linha[LIVRO_TAM_LINHA + 2];
    int invalidas = 0;
    while (fgets(linha, sizeof linha, arquivo)) {
        if (linha[0] == '#' || linha[0] == '\n') continue; // cabecalho e linha vazia
        EventoLivro evento;
        if (lerLinhaLivro(linha, &evento)) acumularNoResumo(&resumo, &evento);
        else invalidas++;
    }
    fclose(arquivo);
    ordenarProdutosMaisVendidos(&resumo);

    limparTela();
    exibirCabecalho("VENDAS POR PERIODO (LIVRO-CAIXA)");
    exibirLinha("Periodo: %s a %s", resumo.inicio, resumo.fim);
    exibirLinha("Quantidade de vendas: %d", resumo.vendas);
    exibirSeparador();
    exibirValor("Faturamento", resumo.total);
    exibirValor("Recebido em dinheiro", resumo.dinheiro);
    exibirValor("Recebido em cartao", resumo.cartao);
    exibirValor("Ticket medio", resumo.vendas > 0 ? resumo.total / resumo.vendas : 0);
    exibirValor("Sangrias", resumo.sangrias);
    exibirSeparador();
    exibirLinha("MAIS VENDIDOS");
    exibirLinha("%-4s | %-40s | %5s | %15s", "COD", "PRODUTO", "QTD", "VALOR R$");
    if (resumo.quantidadeProdutos == 0) exibirLinha("Nenhuma venda no periodo.");
    for (int i = 0; i < resumo.quantidadeProdutos && i < 5; i++) {
        const VendaPorProduto *item = &resumo.produtos[i];
        exibirLinha("%-4d | %-40.40s | %5lld | %15s", item->codigoProduto,
                    nomeDoProduto(item->codigoProduto), (long long)item->quantidade, reais(item->valor));
    }
    exibirSeparador();
    if (invalidas > 0) printf("Aviso: %d linha(s) do livro nao puderam ser lidas.\n", invalidas);
    if (resumo.produtosDescartados) printf("Aviso: mais de %d produtos distintos; ranking parcial.\n", RESUMO_MAX_PRODUTOS);
    pausarTela();
}

int main(void) {
#ifdef __EMSCRIPTEN__
    setvbuf(stdout, NULL, _IONBF, 0); // no navegador, mostra o prompt antes de esperar a digitacao
#endif
    if (!prepararPastaDados()) return 1;
    carregarTudo();     // Carrega todos os dados dos arquivos ao iniciar
    if (!prepararLivro()) return 1; // Sem livro-caixa nao ha como registrar vendas

    // Na primeira execucao (sem usuarios), o administrador inicial define a propria senha
    if (listaUsuarios == NULL) {
        printf("\nSistema sem usuarios. Vamos criar o administrador inicial.\n");
        char senhaInicial[50];
        do {
            printf("Defina a senha do administrador (minimo 6 caracteres): ");
            if (!fgets(senhaInicial, sizeof senhaInicial, stdin)) return 1;
            senhaInicial[strcspn(senhaInicial, "\n")] = 0; // Remove o \n do final
        } while (strlen(senhaInicial) < 6);

        NodeUsuario *novo = calloc(1, sizeof(NodeUsuario));
        if (novo) { // Verifica se a alocação foi bem-sucedida
            novo->dados.codigo = 1;
            strcpy(novo->dados.nome, "Administrador Master");
            strcpy(novo->dados.login, "admin");
            strcpy(novo->dados.senha, senhaInicial);
            novo->dados.permissao = ADMINISTRADOR; // Define como administrador
            novo->proximo = NULL; // Insere como primeiro usuario
            listaUsuarios = novo;
            salvarUsuarios();
            printf("Usuario 'admin' criado (Administrador).\n");
            aguardarSegundos(2);
        } else {
            printf("Erro ao alocar memoria para usuario padrao.\n");
            return 1;
        }
    }

    // Loop de login
    while (!fazerLogin()) {
        pausarTela(); // Permite ler o erro antes de tentar novamente
    }

    verificarEstoqueMinimo(); // Verifica estoque baixo na inicialização
    menu_principal();   // Inicia o menu principal
    liberarListas();    // Libera toda a memória alocada antes de sair
    return 0;
}

// =============================================================================
// FUNÇÕES DE MENU E FLUXO PRINCIPAL
// =============================================================================

void menu_principal(void) {
    int opcao;
    bool sair = false;

    do {
        exibirMenuPrincipal();
        if (scanf("%d", &opcao) != 1) {
            opcao = 0; // Previne loop infinito se a entrada não for um número
        }
        descartarEntrada(); // Limpa o buffer de entrada

        bool aguardarLeitura = false;
        switch (opcao) {
            case 1: menuGerenciamento(); break; // Menu Gerenciamento
            case 2:
                if (caixaAberto) menuVendas(); // Menu Vendas
                else { printf("\n>> ERRO: Caixa fechado. Efetue a abertura primeiro.\n"); aguardarLeitura = true; }
                break;
            case 3:
                aguardarLeitura = true;
                if (!caixaAberto) menuAberturaCaixa(); // Menu Abertura de Caixa
                else { printf("\n>> AVISO: O caixa ja esta aberto.\n"); }
                break;
            case 4:
                aguardarLeitura = true;
                if (caixaAberto) menuFechamentoCaixa(); // Menu Fechamento de Caixa
                else { printf("\n>> AVISO: O caixa ja esta fechado.\n"); }
                break;
            case 5: menuRelatorios(); break; // Menu Relatorios
            case 6:
                if (caixaAberto) { // Saida, verifica se ha caixa aberto
                    printf("\n>> ERRO: O caixa ainda esta aberto. Realize o fechamento primeiro.\n");
                    aguardarLeitura = true;
                } else {
                    printf("\nSalvando todos os dados...\n");
                    salvarTudo();
                    printf("Saindo do sistema. Ate logo!\n");
                    sair = true;
                }
                break;
            default:
                aguardarLeitura = true;
                printf("\n>> ERRO: Opcao invalida! Tente novamente.\n");
        }
        if (aguardarLeitura) pausarTela();
    } while (!sair); // Enquanto sair for true
}

void exibirMenuPrincipal(void) {
    limparTela();
    exibirCabecalho("MENU PRINCIPAL");
    exibirLinha("Usuario: %s", usuarioLogado.nome);
    exibirLinha("Perfil: %s | Caixa: %s",
                usuarioLogado.permissao == ADMINISTRADOR ? "Administrador" : "Colaborador",
                caixaAberto ? "ABERTO" : "FECHADO");
    exibirSeparador();
    exibirLinha("1  Gerenciamento     Cadastros e exclusoes");
    exibirLinha("2  Vendas            Carrinho, pagamento e sangria");
    exibirLinha("3  Abrir caixa");
    exibirLinha("4  Fechar caixa");
    exibirLinha("5  Relatorios        Vendas, produtos, clientes e logs");
    exibirLinha("6  Salvar e sair");
    exibirSeparador();
    exibirValor("Vendas desta sessao", totalVendas);
    exibirSeparador();
    printf("\n  Escolha uma opcao: ");
}

void menuGerenciamento(void) {
    if (usuarioLogado.permissao != ADMINISTRADOR) { // Verifica se o usuario e Administrador
        printf("\n>> ACESSO NEGADO: Apenas administradores podem acessar o menu de gerenciamento.\n");
        pausarTela();
        return;
    }

    int opcao = 0;
    while (opcao != 9) {
        limparTela();
        exibirCabecalho("GERENCIAMENTO");
        exibirLinha("CLIENTES          PRODUTOS          CATEGORIAS        USUARIOS");
        exibirSeparador();
        exibirLinha("1  Cadastrar      3  Cadastrar       5  Cadastrar       7  Cadastrar");
        exibirLinha("2  Excluir        4  Excluir         6  Excluir         8  Excluir");
        exibirSeparador();
        exibirLinha("9  Voltar ao menu principal");
        exibirSeparador();
        printf("\n  Escolha uma opcao: ");

        if (scanf("%d", &opcao) != 1) opcao = 0;
        descartarEntrada();

        switch (opcao) {
            case 1: cadastrarCliente(); break;
            case 2: excluirCliente(); break;
            case 3: cadastrarProduto(); break;
            case 4: excluirProduto(); break;
            case 5: cadastrarCategoria(); break;
            case 6: excluirCategoria(); break;
            case 7: cadastrarUsuario(); break;
            case 8: excluirUsuario(); break;
            case 9: break; // Sai do loop e volta ao menu principal
            default: printf("\n>> ERRO: Opcao invalida!\n");
        }
        if (opcao != 9) pausarTela();
    }
}

void menuVendas(void) {
    int opcao;
    while (true) {
        limparTela();
        exibirCabecalho("VENDAS");
        exibirProdutos();
        exibirLinha("1  Nova venda");
        exibirLinha("2  Retirada de caixa (sangria)");
        exibirLinha("3  Voltar ao menu principal");
        exibirSeparador();
        printf("\n  Escolha uma opcao: ");

        if (scanf("%d", &opcao) != 1) opcao = 0; // Loop para garantir que a entrada seja um número
        descartarEntrada(); // Limpa o buffer

        switch (opcao) {
            case 1:
                if (listaProdutos != NULL) menu_novaVenda(); // Verifica se a lista de produtos nao esta vazia
                else { printf("\nNao ha produtos cadastrados para vender!\n"); }
                break;
            case 2:
                retiradaCaixa();
                break;
            case 3:
                return; // Volta ao menu principal
            default:
                printf("\nOpcao invalida!\n");
        }
        pausarTela();
    }
}

void menu_novaVenda(void) {
    ItemVenda carrinho[MAX_ITENS_CARRINHO]; // Cria struct para o carrinho de compras
    int numItens = 0;
    Centavos totalVenda = 0;
    int codProd, qtd;

    while(true) {
        limparTela();
        exibirCabecalho("NOVA VENDA");
        exibirLinha("Venda %d desta sessao", proximoNumeroVenda);
        exibirProdutos();

        exibirLinha("CARRINHO DE COMPRAS");
        exibirSeparador();
        if(numItens == 0){
            exibirLinha("Carrinho vazio.");
        } else {
            for(int i = 0; i < numItens; i++){ // Exibe os itens do carrinho
                exibirLinha("%3d x %-28.28s | R$ %9s | Total R$ %9s", carrinho[i].quantidade, carrinho[i].descricao, reais(carrinho[i].precoUnitario), reais(carrinho[i].subtotal));
            }
        }
        exibirSeparador();
        exibirValor("Total do carrinho", totalVenda); // Total da venda
        exibirSeparador();

        printf("\nDigite o codigo do produto (0 para finalizar): "); // Codigo do produto para a venda
        if(scanf("%d", &codProd) != 1) codProd = -1; // Loop para garantir que a entrada seja um número
        descartarEntrada();

        if(codProd == 0) break;

        NodeProduto* p_aux = listaProdutos; // Cria No auxiliar de produtos
        bool encontrado = false; // Booleano para verificar se o produto foi encontrado
        while(p_aux){ // Loop enquanto o No auxiliar nao for nulo
            if(p_aux->dados.codigo == codProd){ // Verifica se o codigo e igual do produto
                encontrado = true;
                break; // Sai do loop se o produto for encontrado
            }
            p_aux = p_aux->proximo; // passa para o proximo produto
        }

        if(!encontrado){ // Se o produto nao for encontrado
            printf(">> ERRO: Produto nao encontrado!\n");
            pausarTela();
            continue; // 'continue' para voltar ao inicio do loop
        }

        printf("Digite a quantidade: ");
        if(scanf("%d", &qtd) != 1 || qtd <= 0) { // Verifica se a quantidade for valida
            descartarEntrada();
            printf(">> ERRO: Quantidade invalida!\n");
            pausarTela();
            continue;
        }
        descartarEntrada(); // Limpa o buffer

        int quantidadeNoCarrinho = 0;
        for (int i = 0; i < numItens; i++) {
            if (carrinho[i].codigoProduto == codProd) quantidadeNoCarrinho += carrinho[i].quantidade;
        }
        int disponivel = p_aux->dados.estoque - quantidadeNoCarrinho;
        if(disponivel < qtd){ // Verifica se o estoque e suficiente
            printf(">> ERRO: Estoque insuficiente! Disponivel: %d\n", disponivel);
            pausarTela();
            continue;
        }

        if (numItens >= MAX_ITENS_CARRINHO) { // Verifica se o carrinho esta cheio
            printf(">> ERRO: Carrinho cheio!\n");
            pausarTela();
            break;
        }

        // Adiciona item ao carrinho
        carrinho[numItens].codigoProduto = codProd; // Armazena o codigo do produto no carrinho
        strcpy(carrinho[numItens].descricao, p_aux->dados.nomeProduto); // Copia o nome do produto para o carrinho
        carrinho[numItens].precoUnitario = p_aux->dados.precoVenda; // Armazena o preco de venda do produto no carrinho
        carrinho[numItens].quantidade = qtd; // Armazena a quantidade do produto no carrinho
        carrinho[numItens].subtotal = p_aux->dados.precoVenda * (Centavos)qtd; // Calcula o subtotal do item
        totalVenda += carrinho[numItens].subtotal; // Atualiza o total da venda
        numItens++; // Acrescenta o numero de itens no carrinho
    }

    if(numItens > 0){ // Se o carrinho nao estiver vazio
        menu_pagamento(totalVenda, carrinho, numItens); // Vai para o menu de pagamento
    } else {
        printf("\nVenda cancelada.\n");
    }
}

void menuAberturaCaixa(void) {
    limparTela();
    exibirCabecalho("ABERTURA DE CAIXA");
    Centavos valorAbertura;
    printf("Digite o valor de abertura do caixa: R$ ");
    while (!lerValorDigitado(&valorAbertura)) { // Aceita 100, 100,00 ou 100.00
        printf(">> ERRO: Valor invalido! Use numeros, por exemplo 100,00.\n");
        printf("Digite o valor de abertura do caixa: R$ ");
    }

    EventoLivro abertura = novoEvento(EVENTO_ABERTURA);
    adicionarCampo(&abertura, "valor", valorAbertura);
    if (!gravarEventoNoLivro(abertura)) {
        printf("\n>> ERRO: Nao foi possivel registrar a abertura no livro-caixa. Caixa continua fechado.\n");
        return;
    }

    vAbre = valorAbertura; // atribui o valor de abertura
    totalCaixa = vAbre; // total do caixa
    caixaAberto = 1; // Marca que o caixa esta aberto

    char logMsg[100]; // Array de caracteres para armazenar a mensagem de log
    snprintf(logMsg, sizeof logMsg, "Caixa aberto com R$ %s", reais(vAbre));
    registrarLog(logMsg); // Registra o log

    printf("\n>> Caixa aberto com sucesso com R$ %s!\n", reais(vAbre));
}

void menuFechamentoCaixa(void) {
    if (usuarioLogado.permissao != ADMINISTRADOR) { // Se nao for administrador
        printf("\n>> ACESSO NEGADO: Apenas administradores podem fechar o caixa.\n");
        return;
    }

    limparTela();
    exibirCabecalho("FECHAMENTO DE CAIXA");

    Centavos valorEsperado = saldoEsperadoNoFechamento(vAbre, totalDinheiroF, totalSangrias);
    Centavos diferenca = totalCaixa - valorEsperado; // Calcula a diferenca entre o total do caixa e o esperado

    exibirValor("Abertura", vAbre);
    exibirValor("Faturamento", totalVendas);
    exibirSeparador();
    exibirValor("Recebido em dinheiro", totalDinheiroF);
    exibirValor("Recebido em cartao", totalCartaoF);
    exibirValor("Retiradas (sangrias)", totalSangrias);
    exibirSeparador();
    exibirLinha("Vendas: %d em dinheiro | %d em cartao | %d mistas",
                numVendasDinheiro, numVendasCartao, numVendasMisto);
    exibirSeparador();
    exibirValor("Saldo esperado", valorEsperado);
    exibirValor("Saldo apurado", totalCaixa);
    exibirValor("Diferenca", diferenca);
    exibirSeparador();
    printf("\n");

    if (diferenca != 0) { // Em centavos a comparacao e exata: qualquer centavo de diferenca e divergencia
        printf("!! ATENCAO: DIVERGENCIA ENCONTRADA NO CAIXA !!\n");
    }

    printf("Confirmar o fechamento do caixa? (s/n): ");
    char confirma;
    scanf(" %c", &confirma);
    descartarEntrada();

    if (tolower(confirma) == 's') { // Funcao tolower para converter a letra para minuscula
        EventoLivro fechamento = novoEvento(EVENTO_FECHAMENTO);
        adicionarCampo(&fechamento, "esperado", valorEsperado);
        adicionarCampo(&fechamento, "apurado", totalCaixa);
        adicionarCampo(&fechamento, "diferenca", diferenca);
        if (!gravarNoLivro(&fechamento, 1)) { // por ponteiro: o hash gravado volta em fechamento.hash
            printf("\n>> ERRO: Nao foi possivel registrar o fechamento no livro-caixa. Caixa continua aberto.\n");
            return;
        }
        caixaAberto = 0;

        char logMsg[256];
        snprintf(logMsg, sizeof logMsg, "Caixa fechado. Esperado: R$%s, Apurado: R$%s, Diferenca: R$%s",
                 reais(valorEsperado), reais(totalCaixa), reais(diferenca));
        registrarLog(logMsg); // Registra o fechamento

        // Reseta os valores para o proximo dia
        totalVendas = 0;
        totalDinheiroF = 0;
        totalCartaoF = 0;
        totalSangrias = 0;
        vAbre = 0;
        proximoNumeroVenda = 1;
        numVendasDinheiro = 0;
        numVendasCartao = 0;
        numVendasMisto = 0;

        char codigo[LIVRO_TAM_ANCORA];
        codigoDeConferencia(fechamento.hash, codigo);
        printf("\n>> Caixa fechado com sucesso!\n");
        printf(">> Codigo de conferencia deste fechamento: %s\n", codigo);
        printf("   Anote ou fotografe: ele permite provar depois que o livro nao foi alterado.\n");
    } else {
        printf("\nFechamento cancelado.\n");
    }
}

void menuRelatorios(void) {
    int opcao = 0;
    while(opcao != 8){
        limparTela();
        exibirCabecalho("RELATORIOS");
        exibirLinha("1  Vendas desta sessao");
        exibirLinha("2  Vendas por periodo (livro-caixa)");
        exibirLinha("3  Produtos cadastrados");
        exibirLinha("4  Clientes cadastrados");
        exibirLinha("5  Logs do sistema");
        exibirLinha("6  Auditar livro-caixa");
        exibirLinha("7  Conferir estoque pelo livro");
        exibirLinha("8  Voltar ao menu principal");
        exibirSeparador();
        printf("\n  Escolha uma opcao: ");

        if(scanf("%d", &opcao)!=1) opcao = 0; // Loop para garantir que a entrada seja um numero
        descartarEntrada();

        switch(opcao){
            case 1: exibirRelatorioVendas(); break; // Relatorios de venda
            case 2: exibirVendasPorPeriodo(); break; // Historico gravado no livro-caixa
            case 3: limparTela(); exibirProdutos(); pausarTela(); break; // Lista de produtos
            case 4: limparTela(); exibirClientes(); pausarTela(); break; // Lista de clientes
            case 5: exibirLogs(); break; // Logs
            case 6: auditarLivroCaixa(); break; // Confere a corrente de hashes
            case 7: conferirEstoquePeloLivro(); break; // Replay do estoque
            case 8: break;
            default: printf("Opcao invalida!\n"); pausarTela();
        }
    }
}

// =============================================================================
// FUNÇÕES DE CADASTRO (CREATE)
// =============================================================================

void cadastrarCliente(void) {
    if (usuarioLogado.permissao != ADMINISTRADOR) { // Verifica se e Administrador
        printf("\n>> ACESSO NEGADO: Apenas administradores podem cadastrar clientes.\n");
        return;
    }
    limparTela();
    NodeCliente *novo = calloc(1, sizeof(NodeCliente)); // calloc zera o no: nenhum lixo de memoria vai parar no arquivo
    if (!novo) { printf("Erro de alocacao de memoria!\n"); return; } // Verifica se a alocacao foi bem-sucedida

    novo->dados.codigo = obterProximoCodigoCliente(); // Obtem o proximo codigo de cliente

    printf("=== CADASTRO DE CLIENTE (Codigo: %d) ===\n", novo->dados.codigo);
    printf("Nome Completo: ");
    fgets(novo->dados.nomeCompleto, 100, stdin); // Le o nome completo do cliente
    novo->dados.nomeCompleto[strcspn(novo->dados.nomeCompleto, "\n")] = 0; // Remove o \n no final e guarda

    printf("Nome Social (opcional): ");
    fgets(novo->dados.nomeSocial, 100, stdin);
    novo->dados.nomeSocial[strcspn(novo->dados.nomeSocial, "\n")] = 0;

    while (true) { // Loop para validar o CPF
        printf("CPF (formato XXX.XXX.XXX-XX): ");
        fgets(novo->dados.cpf, 15, stdin);
        novo->dados.cpf[strcspn(novo->dados.cpf, "\n")] = 0; // Remove o \n do final e guarda os dados
        if (validarCPF(novo->dados.cpf)) break; // Chama a funcao para validar, se sim, sai do loop
        printf(">> CPF invalido! Tente novamente.\n"); // Se nao, erro e volta o Loop
    }

    printf("Endereco (Rua, Numero): ");
    fgets(novo->dados.endereco, 100, stdin);
    novo->dados.endereco[strcspn(novo->dados.endereco, "\n")] = 0; // Remove o \n do final e guarda os dados

    printf("Bairro: ");
    fgets(novo->dados.bairro, 50, stdin);
    novo->dados.bairro[strcspn(novo->dados.bairro, "\n")] = 0; // Remove o \n do final e guarda os dados

    printf("Celular (XX) XXXXX-XXXX: ");
    fgets(novo->dados.celular, 20, stdin);
    novo->dados.celular[strcspn(novo->dados.celular, "\n")] = 0; // Remove o \n do final e guarda os dados

    // Adiciona no início da lista
    novo->proximo = listaClientes; // O novo cliente aponta para o antigo primeiro cliente
    listaClientes = novo; // A lista de clientes agora aponta para o novo cliente

    printf("\n>> Cliente cadastrado com sucesso!\n");
    salvarClientes(); // Salva a alteração no arquivo
}

void cadastrarProduto(void) {
    if (usuarioLogado.permissao != ADMINISTRADOR) { // Verifica se e Administrador
        printf("\n>> ACESSO NEGADO: Apenas administradores podem cadastrar produtos.\n");
        return;
    }
    limparTela();
    if (listaCategorias == NULL) { // Se nao houver categorias cadastradas
        printf(">> ERRO: Nenhuma categoria cadastrada. Cadastre uma categoria primeiro.\n");
        return; // Sai da funcao
    }

    NodeProduto *novo = calloc(1, sizeof(NodeProduto)); // Aloca um novo No para produto
    if (!novo) { printf("Erro de alocacao!\n"); return; } // Verifica se a alocacao foi bem-sucedida

    novo->dados.codigo = obterProximoCodigoProduto(); // Pega o proximo codigo de produto
    printf("=== CADASTRO DE PRODUTO (Codigo: %d) ===\n", novo->dados.codigo);

    printf("Nome do Produto: ");
    fgets(novo->dados.nomeProduto, 100, stdin);
    novo->dados.nomeProduto[strcspn(novo->dados.nomeProduto, "\n")] = 0; // Remove o \n do final e guarda os dados

    while (true) {
        exibirCategorias(false);
        printf("\nDigite o codigo da categoria para o produto: ");
        if (scanf("%d", &novo->dados.codigoCategoria) != 1) novo->dados.codigoCategoria = -1; // Verifica se a entrada e valida
        descartarEntrada(); // Limpa o buffer

        if (obterNomeCategoria(novo->dados.codigoCategoria) != NULL) break; // Verifica se o codigo da categoria existe
        printf(">> Codigo de categoria invalido! Tente novamente.\n");
        pausarTela();
        limparTela();
    }

    printf("Preco de Compra: R$ ");
    while (!lerValorDigitado(&novo->dados.precoCompra)) {
        printf(">> Valor invalido! Use numeros, por exemplo 12,50.\nPreco de Compra: R$ ");
    }
    printf("Margem de Lucro (%%): ");
    while (!lerValorDigitado(&novo->dados.margem)) { // 35,5% vira 3550 centesimos de ponto
        printf(">> Margem invalida! Use numeros, por exemplo 35 ou 35,5.\nMargem de Lucro (%%): ");
    }
    novo->dados.precoVenda = calcularPrecoVenda(novo->dados.precoCompra, novo->dados.margem);
    printf("Preco de Venda Calculado: R$ %s\n", reais(novo->dados.precoVenda));
    printf("Quantidade em Estoque: ");
    scanf("%d", &novo->dados.estoque);
    descartarEntrada(); // Limpa o buffer
    printf("Estoque Minimo: ");
    scanf("%d", &novo->dados.estoqueMinimo);
    descartarEntrada(); // Limpa o buffer

    EventoLivro criado = novoEvento(EVENTO_PRODUTO_CRIADO);
    adicionarCampo(&criado, "produto", novo->dados.codigo);
    adicionarCampo(&criado, "estoque", novo->dados.estoque);
    adicionarCampo(&criado, "preco", novo->dados.precoVenda);
    if (!gravarEventoNoLivro(criado)) {
        printf("\n>> ERRO: Nao foi possivel registrar o produto no livro-caixa. Cadastro cancelado.\n");
        free(novo);
        return;
    }

    novo->proximo = listaProdutos; // Insere o novo produto no inicio da lista
    listaProdutos = novo; // A lista de produtos agora aponta para o novo produto

    printf("\n>> Produto cadastrado com sucesso!\n");
    salvarProdutos();
}

void cadastrarCategoria(void) {
    if (usuarioLogado.permissao != ADMINISTRADOR) { // Verifica se o usuario e Administrador
        printf("\n>> ACESSO NEGADO: Apenas administradores podem cadastrar categorias.\n");
        return;
    }
    limparTela();
    NodeCategoria *novo = calloc(1, sizeof(NodeCategoria));
    if (!novo) { printf("Erro de alocacao!\n"); return; } // Verifica se a alocacao foi bem-sucedida

    novo->dados.codigo = obterProximoCodigoCategoria(); // Pega o proximo codigo de categoria

    printf("=== CADASTRO DE CATEGORIA (Codigo: %d) ===\n", novo->dados.codigo);
    printf("Nome da Categoria: ");
    fgets(novo->dados.nome, 100, stdin);
    novo->dados.nome[strcspn(novo->dados.nome, "\n")] = 0; // Remove o \n do final e guarda os dados

    novo->proximo = listaCategorias; // Insere o novo no inicio da lista de categorias
    listaCategorias = novo; // A lista de categorias agora aponta para o novo No

    printf("\n>> Categoria cadastrada com sucesso!\n");
    salvarCategorias();
}

void cadastrarUsuario(void) {
    if (usuarioLogado.permissao != ADMINISTRADOR) { // Verifica se o usuario e Administrador
        printf("\n>> ACESSO NEGADO: Apenas administradores podem cadastrar usuarios.\n");
        return;
    }
    limparTela();
    NodeUsuario *novo = calloc(1, sizeof(NodeUsuario));
    if (!novo) { printf("Erro de alocacao!\n"); return; } // Verifica se a alocacao foi bem-sucedida

    novo->dados.codigo = obterProximoCodigoUsuario(); // Pega o proximo codigo de usuario

    printf("=== CADASTRO DE USUARIO (Codigo: %d) ===\n", novo->dados.codigo);
    printf("Nome Completo do Usuario: ");
    fgets(novo->dados.nome, 100, stdin);
    novo->dados.nome[strcspn(novo->dados.nome, "\n")] = 0; // Remove o \n do final e guarda os dados

    while (true) { // O login identifica o operador no livro-caixa: sem espacos, ';' ou '='
        printf("Login de Acesso: ");
        if (!fgets(novo->dados.login, 50, stdin)) { free(novo); return; }
        novo->dados.login[strcspn(novo->dados.login, "\n")] = 0; // Remove o \n do final e guarda os dados
        if (textoSeguroParaLivro(novo->dados.login)) break;
        printf(">> Login invalido! Use letras e numeros, sem espacos, ';' ou '='.\n");
    }

    printf("  Senha: ");
    fgets(novo->dados.senha, 50, stdin);
    novo->dados.senha[strcspn(novo->dados.senha, "\n")] = 0; // Remove o \n do final e guarda os dados

    int op_permissao;
    do {
        printf("Nivel de Permissao (1-COLABORADOR, 2-ADMINISTRADOR): ");
        if(scanf("%d", &op_permissao) != 1) op_permissao = 0; // Verifica se a entrada e valida
        descartarEntrada();
        if(op_permissao == 1) { // Se for 1, define como colaborador
            novo->dados.permissao = COLABORADOR;
        } else if (op_permissao == 2) { // Se for 2, define como administrador
            novo->dados.permissao = ADMINISTRADOR;
        } else {
            printf(">> Opcao de permissao invalida! Digite 1 ou 2.\n"); // Se a opcao for invalida, avisa o usuario
        }
    } while(op_permissao < 1 || op_permissao > 2); // Loop enquanto a opcao for invalida


    novo->proximo = listaUsuarios; // Insere o novo usuario no inicio da lista
    listaUsuarios = novo; // A lista de usuarios agora aponta para o novo usuario

    printf("\n>> Usuario cadastrado com sucesso!\n");
    salvarUsuarios();
}

// =============================================================================
// FUNÇÕES DE EXCLUSÃO (DELETE)
// =============================================================================

void excluirCliente(void) {
    if (usuarioLogado.permissao != ADMINISTRADOR) { // Verifica se o usuario e Administrador
        printf("\n>> ACESSO NEGADO: Apenas administradores podem excluir clientes.\n");
        return;
    }
    limparTela();
    exibirClientes(); // Exibe a lista de clientes cadastrados

    if (!listaClientes) { // Verifica se a lista de clientes esta vazia
        printf("\nNenhum cliente para excluir.\n");
        return;
    }

    int cod;
    printf("\nDigite o codigo do cliente a ser excluido (0 para cancelar): ");
    scanf("%d", &cod);
    descartarEntrada(); // Limpa o buffer de entrada

    if (cod == 0) return; // Se o codigo for 0, cancela a exclusao

    NodeCliente *atual = listaClientes, *anterior = NULL; // Cria No auxiliar para percorrer a lista

    while (atual != NULL && atual->dados.codigo != cod) { // Loop para encontrar o cliente
        anterior = atual; // Guarda o cliente anterior
        atual = atual->proximo; // Atual para o proximo cliente
    }

    if (atual == NULL) { // Se o cliente nao for encontrado
        printf("\n>> ERRO: Cliente com codigo %d nao encontrado.\n", cod);
        return;
    }

    printf("\nTem certeza que deseja excluir o cliente '%s'? (s/n): ", atual->dados.nomeCompleto);
    char confirma;
    scanf(" %c", &confirma);
    descartarEntrada();

    if (tolower(confirma) == 's') {
        if (anterior == NULL) { // Se e o primeiro elemento
            listaClientes = atual->proximo; // Pula para o proximo cliente
        } else { // Se esta no meio ou fim
            anterior->proximo = atual->proximo; // anterior recebe o atual proximo
        }
        free(atual); // Libera a memoria do No
        salvarClientes();
        printf("\n>> Cliente excluido com sucesso!\n");
    } else {
        printf("\nExclusao cancelada.\n");
    }
}

void excluirProduto(void) {
    if (usuarioLogado.permissao != ADMINISTRADOR) { // Verifica se o usuario e Administrador
        printf("\n>> ACESSO NEGADO: Apenas administradores podem excluir produtos.\n");
        return;
    }
    limparTela();
    exibirProdutos();

    if (!listaProdutos) { // Verifica se a lista de produtos esta vazia
        printf("\nNenhum produto para excluir.\n");
        return;
    }

    int cod;
    printf("\nDigite o codigo do produto a ser excluido (0 para cancelar): ");
    scanf("%d", &cod);
    descartarEntrada(); // Limpa o buffer

    if (cod == 0) return; // Se for 0 cancela a exclusao

    NodeProduto *atual = listaProdutos, *anterior = NULL; // Cria um ponteiro atual e anterior para percorrer a lista

    while(atual != NULL && atual->dados.codigo != cod) { // Loop para encontrar o produto
        anterior = atual; // Anterior recebe atual
        atual = atual->proximo; // Atual para o proximo produto
    }

    if (atual == NULL) { // Se o produto nao for encontrado
        printf("\n>> ERRO: Produto com codigo %d nao encontrado.\n", cod);
        return;
    }

    printf("\nTem certeza que deseja excluir o produto '%s'? (s/n): ", atual->dados.nomeProduto);
    char confirma;
    scanf(" %c", &confirma);
    descartarEntrada();

    if (tolower(confirma) == 's') {
        EventoLivro excluido = novoEvento(EVENTO_PRODUTO_EXCLUIDO);
        adicionarCampo(&excluido, "produto", atual->dados.codigo);
        adicionarCampo(&excluido, "estoque", atual->dados.estoque);
        if (!gravarEventoNoLivro(excluido)) {
            printf("\n>> ERRO: Nao foi possivel registrar a exclusao no livro-caixa. Produto mantido.\n");
            return;
        }
        if (anterior == NULL) { // Se for o primeiro produto
            listaProdutos = atual->proximo; // Vai para o proximo
        } else {
            anterior->proximo = atual->proximo; // Anterior recebe o proximo do atual
        }
        free(atual); // Libera o Produto
        salvarProdutos();
        printf("\n>> Produto excluido com sucesso!\n");
    } else {
        printf("\nExclusao cancelada.\n");
    }
}

void excluirCategoria(void) {
    if (usuarioLogado.permissao != ADMINISTRADOR) { // Verifica se o usuario e Administrador
        printf("\n>> ACESSO NEGADO: Apenas administradores podem excluir categorias.\n");
        return;
    }
    limparTela();
    exibirCategorias(false); // Exibe a lista de categorias cadastradas

    if (!listaCategorias) { // Verifica se a lista de categorias esta vazia
        printf("\nNenhuma categoria para excluir.\n");
        return;
    }

    int cod;
    printf("\nDigite o codigo da categoria a ser excluida (0 para cancelar): ");
    scanf("%d", &cod);
    descartarEntrada(); // Limpa o buffer de entrada

    if (cod == 0) return;

    NodeProduto *p_aux = listaProdutos; // Cria um No auxiliar para percorrer a lista de produtos
    while(p_aux != NULL){ // Enquanto o No auxiliar nao for nulo
        if(p_aux->dados.codigoCategoria == cod){ // Verifica se a categoria esta em uso
            printf("\n>> ERRO: Categoria em uso pelo produto '%s' (Cod: %d).\n", p_aux->dados.nomeProduto, p_aux->dados.codigo);
            printf("Nao e possivel excluir uma categoria em uso.\n");
            return;
        }
        p_aux = p_aux->proximo; // Vai para o proximo
    }

    NodeCategoria *atual = listaCategorias, *anterior = NULL; // Cria os auxiliares para percorrer a lista
    while(atual != NULL && atual->dados.codigo != cod) { // Enquanto nao encontrar a categoria
        anterior = atual; // Recebe o presente
        atual = atual->proximo; // Vai para o proximo
    }

    if (atual == NULL) { // Se a categoria nao for encontrada
        printf("\n>> ERRO: Categoria com codigo %d nao encontrada.\n", cod);
        return;
    }

    printf("\nTem certeza que deseja excluir a categoria '%s'? (s/n): ", atual->dados.nome);
    char confirma;
    scanf(" %c", &confirma);
    descartarEntrada();

    if (tolower(confirma) == 's') {
        if (anterior == NULL) { // Se for o primeiro elemento
            listaCategorias = atual->proximo;
        } else {
            anterior->proximo = atual->proximo; // Anterior recebe o proximo do atual
        }
        free(atual); // Libera a memoria do No atual
        salvarCategorias();
        printf("\n>> Categoria excluida com sucesso!\n");
    } else {
        printf("\nExclusao cancelada.\n");
    }
}

void excluirUsuario(void) {
    if (usuarioLogado.permissao != ADMINISTRADOR) { // Verifica se o usuario e Administrador
        printf("\n>> ACESSO NEGADO: Apenas administradores podem excluir usuarios.\n");
        return;
    }
    limparTela();
    exibirUsuarios();

    if (!listaUsuarios) { // Verifica se a lista de usuarios esta vazia
        printf("\nNenhum usuario para excluir.\n");
        return;
    }

    int cod;
    printf("\nDigite o codigo do usuario a ser excluido (0 para cancelar): ");
    scanf("%d", &cod);
    descartarEntrada(); // Limpa o buffer de entrada

    if (cod == 0) return;

    if (cod == 1) { // Verifica se e o usuário principal (admin padrao)
        printf("\n>> ERRO: O usuario principal (Cod: 1) nao pode ser excluido.\n");
        return;
    }

    NodeUsuario *atual = listaUsuarios, *anterior = NULL; // Cria ponteiros auxiliares para percorrer a lista de usuarios
    while(atual != NULL && atual->dados.codigo != cod) { // Enquanto nao encontrar o usuario
        anterior = atual; // Recebe o presente
        atual = atual->proximo; // Vai para o proximo usuario
    }

    if (atual == NULL) { // Se o usuario nao for encontrado
        printf("\n>> ERRO: Usuario com codigo %d nao encontrado.\n", cod);
        return;
    }

    printf("\nTem certeza que deseja excluir o usuario '%s'? (s/n): ", atual->dados.nome);
    char confirma;
    scanf(" %c", &confirma);
    descartarEntrada();

    if (tolower(confirma) == 's') {
        if (anterior == NULL) {
            listaUsuarios = atual->proximo; // Se for o primeiro usuario, pula para o proximo
        } else {
            anterior->proximo = atual->proximo; // Se esta no meio ou fim, anterior recebe o proximo do atual
        }
        free(atual); // Libera a memoria do No atual
        salvarUsuarios();
        printf("\n>> Usuario excluido com sucesso!\n");
    } else {
        printf("\nExclusao cancelada.\n");
    }
}

// =============================================================================
// FUNÇÕES DE PAGAMENTO (REFINADAS)
// =============================================================================

void menu_pagamento(Centavos valorAPagar, ItemVenda carrinho[], int numItens) {
    // As contas ficam em nucleo/regras.c; aqui ficam so a tela e a atualizacao do caixa
    Pagamento pagamento = iniciarPagamento(valorAPagar);
    int opcaoPagamento;

    while (!pagamentoConcluido(&pagamento)) {
        limparTela();
        exibirCabecalho("PAGAMENTO");
        exibirValor("Restante a pagar", restanteAPagar(&pagamento));
        exibirValor("Ja pago em dinheiro", pagamento.pagoDinheiro);
        exibirValor("Ja pago em cartao", pagamento.pagoCartao);
        exibirSeparador();
        exibirLinha("1  Dinheiro    2  Cartao    3  Cancelar venda");
        exibirSeparador();
        printf("\n  Escolha uma opcao: ");

        if(scanf("%d", &opcaoPagamento) != 1) opcaoPagamento = 0; // Verifica se a entrada e valida
        descartarEntrada();

        switch(opcaoPagamento) {
            case 1: { // Pagamento em Dinheiro
                Centavos valorRecebido, troco;
                printf("Informe o valor recebido em dinheiro: R$ ");
                if (!lerValorDigitado(&valorRecebido)) {
                    printf("Valor invalido!\n"); pausarTela(); continue;
                }

                Centavos dinheiroAntes = pagamento.pagoDinheiro;
                ResultadoPagamento resultado = pagarEmDinheiro(&pagamento, valorRecebido, totalCaixa, &troco);
                if (resultado == PAGAMENTO_VALOR_INVALIDO) {
                    printf("Valor invalido!\n"); pausarTela(); continue;
                }
                if (resultado == PAGAMENTO_SEM_TROCO) {
                    printf(">> ERRO: Caixa nao tem troco suficiente (R$ %s)! Disponivel: R$ %s\n",
                           reais(valorRecebido - restanteAPagar(&pagamento)), reais(totalCaixa));
                    pausarTela(); continue;
                }
                totalCaixa += pagamento.pagoDinheiro - dinheiroAntes; // Fica no caixa so o valor devido
                if (troco > 0) printf("Troco: R$ %s\n", reais(troco));
                break;
            }
            case 2: { // Pagamento com Cartão
                Centavos valorPagamentoCartao;
                printf("Quanto deseja pagar no cartao? (0 para pagar o total restante R$ %s): R$ ",
                       reais(restanteAPagar(&pagamento)));
                if (!lerValorDigitado(&valorPagamentoCartao)) {
                    printf("Valor invalido!\n"); pausarTela(); continue;
                }

                Centavos cartaoAntes = pagamento.pagoCartao;
                ResultadoPagamento resultado = pagarNoCartao(&pagamento, valorPagamentoCartao);
                if (resultado == PAGAMENTO_ACIMA_DO_DEVIDO) {
                    printf(">> ERRO: Valor no cartao (R$ %s) maior que o devido (R$ %s)!\n",
                           reais(valorPagamentoCartao), reais(restanteAPagar(&pagamento)));
                    pausarTela(); continue;
                }
                if (resultado != PAGAMENTO_OK) {
                    printf("Valor invalido!\n"); pausarTela(); continue;
                }

                printf("Processando R$ %s no cartao...\n", reais(pagamento.pagoCartao - cartaoAntes));
                printf("Pagamento com cartao APROVADO!\n");
                break;
            }
            case 3:
                printf("Pagamento/Venda cancelada pelo usuario.\n");
                // O dinheiro ja recebido nesta venda sai do caixa, para nao inflar o saldo
                totalCaixa -= pagamento.pagoDinheiro;
                return; // Sai da função, a venda nao e concluida
            default:
                printf("Opcao invalida!\n");
                pausarTela();
        }
    }

    // Registra a venda no livro ANTES de mexer no estoque (write-ahead):
    // se o programa cair depois daqui, o livro continua dizendo a verdade.
    static EventoLivro eventos[1 + MAX_ITENS_CARRINHO];
    eventos[0] = novoEvento(EVENTO_VENDA);
    adicionarCampo(&eventos[0], "dinheiro", pagamento.pagoDinheiro);
    adicionarCampo(&eventos[0], "cartao", pagamento.pagoCartao);
    adicionarCampo(&eventos[0], "total", valorAPagar);
    adicionarCampo(&eventos[0], "itens", numItens);
    for (int i = 0; i < numItens; i++) {
        eventos[i + 1] = novoEvento(EVENTO_ITEM);
        adicionarCampo(&eventos[i + 1], "venda", proximoSeqLivro); // seq que a linha VENDA vai receber
        adicionarCampo(&eventos[i + 1], "produto", carrinho[i].codigoProduto);
        adicionarCampo(&eventos[i + 1], "qtd", carrinho[i].quantidade);
        adicionarCampo(&eventos[i + 1], "unit", carrinho[i].precoUnitario);
    }
    if (!gravarNoLivro(eventos, 1 + numItens)) {
        totalCaixa -= pagamento.pagoDinheiro; // desfaz a entrada de dinheiro desta venda
        printf("\n>> ERRO: Nao foi possivel registrar a venda no livro-caixa. Venda cancelada.\n");
        return;
    }

    // Finalizacao da venda e recibo
    limparTela();
    exibirSeparador();
    exibirCabecalho("VENDA FINALIZADA");
    exibirLinha("Recibo #%lld | Venda concluida com sucesso", (long long)eventos[0].seq);
    exibirSeparador();

    switch (formaDoPagamento(&pagamento)) {
        case FORMA_MISTO:
            exibirLinha("Forma de pagamento: Misto");
            numVendasMisto++;
            break;
        case FORMA_DINHEIRO:
            exibirLinha("Forma de pagamento: Dinheiro");
            numVendasDinheiro++;
            break;
        case FORMA_CARTAO:
            exibirLinha("Forma de pagamento: Cartao");
            numVendasCartao++;
            break;
    }

    exibirSeparador();
    exibirValor("Total da venda", valorAPagar);
    if (pagamento.pagoDinheiro > 0) {
        exibirValor("Pago em dinheiro", pagamento.pagoDinheiro);
    }
    if (pagamento.pagoCartao > 0) {
        exibirValor("Pago em cartao", pagamento.pagoCartao);
    }
    exibirSeparador();

    totalVendas += valorAPagar; // Atualiza o total de vendas do dia
    totalDinheiroF += pagamento.pagoDinheiro;
    totalCartaoF += pagamento.pagoCartao;

    // Atualiza o estoque dos produtos vendidos
    for (int i = 0; i < numItens; i++) {
        NodeProduto *p_aux = listaProdutos; // Cria um ponteiro auxiliar para percorrer a lista de produtos
        while(p_aux) {
            if (p_aux->dados.codigo == carrinho[i].codigoProduto) { // Verifica se o codigo do produto corresponde ao do carrinho
                p_aux->dados.estoque -= carrinho[i].quantidade; // Atualiza o estoque do produto
                break;
            }
            p_aux = p_aux->proximo; // Vai para o proximo produto
        }
    }
    salvarProdutos(); // Salva as alterações de estoque
    proximoNumeroVenda++; // Incrementa o numero da proxima venda
    registrarLog("Venda finalizada com sucesso.");
}

// =============================================================================
// FUNÇÕES DE EXIBIÇÃO (READ)
// =============================================================================

void exibirProdutos(void) {
    exibirSeparador();
    exibirLinha("%-4s | %-24s | %-16s | %9s | %7s", "COD", "PRODUTO", "CATEGORIA", "PRECO R$", "ESTOQUE");
    exibirSeparador();
    if (listaProdutos == NULL) {
        exibirLinha("Nenhum produto cadastrado.");
    } else {
        for (NodeProduto *aux = listaProdutos; aux != NULL; aux = aux->proximo) {
            const char *categoria = obterNomeCategoria(aux->dados.codigoCategoria);
            exibirLinha("%-4d | %-24.24s | %-16.16s | %9s | %7d", aux->dados.codigo,
                        aux->dados.nomeProduto, categoria ? categoria : "N/A",
                        reais(aux->dados.precoVenda), aux->dados.estoque);
        }
    }
    exibirSeparador();
}

void exibirCategorias(bool comPause) {
    if (!comPause) limparTela();
    exibirCabecalho("CATEGORIAS DISPONIVEIS");
    exibirLinha("%-6s | %s", "CODIGO", "CATEGORIA");
    exibirSeparador();
    if (listaCategorias == NULL) exibirLinha("Nenhuma categoria cadastrada.");
    for (NodeCategoria *aux = listaCategorias; aux != NULL; aux = aux->proximo) {
        exibirLinha("%-6d | %.60s", aux->dados.codigo, aux->dados.nome);
    }
    exibirSeparador();
}

void exibirClientes(void) {
    limparTela();
    exibirCabecalho("CLIENTES CADASTRADOS");
    exibirLinha("%-4s | %-29s | %-14s | %-17s", "COD", "NOME", "CPF", "CELULAR");
    exibirSeparador();
    if (listaClientes == NULL) exibirLinha("Nenhum cliente cadastrado.");
    for (NodeCliente *aux = listaClientes; aux != NULL; aux = aux->proximo) {
        exibirLinha("%-4d | %-29.29s | %-14.14s | %-17.17s", aux->dados.codigo,
                    aux->dados.nomeCompleto, aux->dados.cpf, aux->dados.celular);
    }
    exibirSeparador();
}

void exibirUsuarios(void) {
    limparTela();
    exibirCabecalho("USUARIOS CADASTRADOS");
    exibirLinha("%-4s | %-29s | %-17s | %-13s", "COD", "NOME", "LOGIN", "PERMISSAO");
    exibirSeparador();
    if (listaUsuarios == NULL) exibirLinha("Nenhum usuario cadastrado.");
    for (NodeUsuario *aux = listaUsuarios; aux != NULL; aux = aux->proximo) {
        exibirLinha("%-4d | %-29.29s | %-17.17s | %-13s", aux->dados.codigo,
                    aux->dados.nome, aux->dados.login,
                    aux->dados.permissao == ADMINISTRADOR ? "Administrador" : "Colaborador");
    }
    exibirSeparador();
}

// =============================================================================
// FUNÇÕES DE PERSISTÊNCIA (SALVAR/CARREGAR)
// =============================================================================

void carregarTudo(void) { // Chama todas as funcoes de carregar
    carregarUsuarios();
    carregarClientes();
    carregarCategorias();
    carregarProdutos();
}

void salvarTudo(void) { // Chama todas as funcoes de salvar
    salvarUsuarios();
    salvarClientes();
    salvarCategorias();
    salvarProdutos();
}

void salvarUsuarios(void) {
    FILE *f = fopen(ARQUIVO_USUARIOS, "wb"); // Cria um arquivo binario para escrita
    if (!f) { // Verifica se o arquivo foi aberto corretamente
        perror("Erro ao abrir arquivo de usuarios para escrita!");
        return;
    }
    // Cria um ponteiro auxiliar para percorrer a lista de usuarios enquanto nao for NULL
    for (NodeUsuario *aux = listaUsuarios; aux != NULL; aux = aux->proximo) { // Percorre a lista de usuarios
        if (fwrite(&aux->dados, sizeof(Usuario), 1, f) != 1) { // Verifica se foi escrito no arquivo corretamente
            perror("Erro ao escrever usuario no arquivo"); // 'perror' exibe a mensagem de erro do sistema
            break;
        }
    }
    fclose(f);
}

void carregarUsuarios(void) {
    FILE *f = fopen(ARQUIVO_USUARIOS, "rb"); // Cria um arquivo binario para leitura
    if (!f) {
        // Arquivo nao existe ou nao pode ser aberto
        // A funcao perror exibe a mensagem de erro do sistema junto com a string passada
        if (errno != ENOENT) perror("Erro ao abrir arquivo de usuarios!"); // Na primeira execucao o arquivo ainda nao existe
        return;
    }
    liberarListaUsuarios(); // Libera qualquer dado existente antes de carregar

    Usuario u; // Define uma variavel Usuario para armazenar os dados lidos do arquivo
    while(fread(&u, sizeof(Usuario), 1, f)) { // Le os dados do arquivo enquanto houver dados
        NodeUsuario *novo = malloc(sizeof(NodeUsuario)); // Aloca memoria para o novo No
        if(!novo) { // Se a alocacao falhar
            perror("Erro de alocacao de memoria ao carregar usuario"); // 'perror' exibe a mensagem de erro do sistema
            continue; // 'continue' pula para a proxima iteracao se falhar na alocacao
        }
        // Se a alocacao foi bem-sucedida, preenche o novo no
        novo->dados = u; // Copia os dados lidos do arquivo para o novo no
        novo->proximo = listaUsuarios; // Insere o novo no inicio da lista de usuarios
        listaUsuarios = novo; // A lista de usuarios agora aponta para o novo no
    }
    fclose(f);
}

void salvarClientes(void) {
    FILE *f = fopen(ARQUIVO_CLIENTES, "wb"); // Cria um arquivo binario para escrita
    if (!f) {
        // A funcao perror exibe a mensagem de erro do sistema junto com a string passada
        perror("Erro ao abrir arquivo de clientes para escrita");
        return;
    }
    for(NodeCliente *aux = listaClientes; aux != NULL; aux = aux->proximo) { // Cria um ponteiro auxiliar para percorrer a lista de clientes
        if (fwrite(&aux->dados, sizeof(Cliente), 1, f) != 1) { // Le os dados do cliente e escreve no arquivo
            perror("Erro ao escrever cliente no arquivo"); // Se houver erro ao escrever, exibe a mensagem de erro
            break;
        }
    }
    fclose(f);
}

void carregarClientes(void) {
    FILE *f = fopen(ARQUIVO_CLIENTES, "rb");
    if (!f) {
        // Arquivo nao existe ou nao pode ser aberto
        return;
    }
    liberarListaClientes();
    Cliente c;
    while(fread(&c, sizeof(Cliente), 1, f)) { // Le os dados do arquivo
        NodeCliente *novo = malloc(sizeof(NodeCliente)); // Aloca memoria para o novo no
        if(!novo) {
            perror("Erro de alocacao de memoria ao carregar cliente"); // 'perror' exibe a mensagem de erro do sistema
            continue;
        }
        novo->dados = c;
        novo->proximo = listaClientes;
        listaClientes = novo;
    }
    fclose(f);
}

void salvarCategorias(void) {
    FILE *f = fopen(ARQUIVO_CATEGORIAS, "wb"); // Cria um arquivo binario para escrita
    if (!f) {
        // Se o arquivo nao puder ser aberto, exibe a mensagem de erro
        perror("Erro ao abrir arquivo de categorias para escrita");
        return;
    }
    for(NodeCategoria *aux = listaCategorias; aux != NULL; aux = aux->proximo) { // Cria um ponteiro auxiliar para percorrer a lista de categorias
        if (fwrite(&(aux->dados), sizeof(Categoria), 1, f) != 1) { // Le os dados da categoria e escreve no arquivo
            perror("Erro ao escrever categoria no arquivo"); // Se houver erro ao escrever, exibe a mensagem de erro
            break;
        }
    }
    fclose(f);
}

void carregarCategorias(void) {
    FILE *f = fopen(ARQUIVO_CATEGORIAS, "rb"); // Cria um arquivo binario para leitura
    if (!f) {
        // Se o arquivo nao puder ser aberto, exibe a mensagem de erro
        if (errno != ENOENT) perror("Erro ao abrir arquivo de categorias para leitura"); // Na primeira execucao o arquivo ainda nao existe
        return;
    }

    liberarListaCategorias(); // Libera qualquer dado existente antes de carregar
    Categoria c; // Cria uma variavel Categoria para armazenar os dados lidos do arquivo

    while(fread(&c, sizeof(Categoria), 1, f)) { // Enquanto houver dados no arquivo
        NodeCategoria *novo = malloc(sizeof(NodeCategoria)); // Aloca memoria para o novo No
        if(!novo) { // Se a alocacao falhar
            perror("Erro de alocacao de memoria ao carregar categoria");
            continue; // Pula para a proxima iteracao se falhar na alocacao
        }
        novo->dados = c; // Copia os dados lidos do arquivo para o novo no
        novo->proximo = listaCategorias; // Insere o novo no inicio da lista de categorias
        listaCategorias = novo; // A lista de categorias agora aponta para o novo no
    }
    fclose(f);
}

void salvarProdutos(void) {
    FILE *f = fopen(ARQUIVO_PRODUTOS, "wb"); // Cria um arquivo binario para escrita
    if (!f) { // Se o arquivo nao puder ser aberto, exibe a mensagem de erro
        perror("Erro ao abrir arquivo de produtos para escrita");
        return;
    }
    // Cabecalho: assinatura + versao. Permite reconhecer e converter arquivos antigos.
    uint32_t versao = VERSAO_PRODUTOS;
    if (fwrite(ASSINATURA_PRODUTOS, 1, 4, f) != 4 || fwrite(&versao, sizeof versao, 1, f) != 1) {
        perror("Erro ao escrever cabecalho do arquivo de produtos");
        fclose(f);
        return;
    }
    for(NodeProduto *aux = listaProdutos; aux; aux = aux->proximo) { // Cria um ponteiro auxiliar para percorrer a lista de produtos
        if (fwrite(&(aux->dados), sizeof(Produto), 1, f) != 1) { // Escreve os dados do produto no arquivo
            perror("Erro ao escrever produto no arquivo");
            break;
        }
    }
    fclose(f);
}

// Insere no inicio da lista; usado pela leitura dos dois formatos de arquivo
static void inserirProdutoCarregado(const Produto *produto) {
    NodeProduto *novo = malloc(sizeof(NodeProduto)); // Aloca memoria para o novo No
    if (!novo) {
        perror("Erro de alocacao de memoria ao carregar produto");
        return;
    }
    novo->dados = *produto;
    novo->proximo = listaProdutos;
    listaProdutos = novo;
}

// Converte um registro da versao antiga (float) para centavos
static Produto converterProdutoLegado(const ProdutoLegado *antigo) {
    Produto produto;
    memset(&produto, 0, sizeof produto);
    produto.codigo = antigo->codigo;
    memcpy(produto.nomeProduto, antigo->nomeProduto, sizeof produto.nomeProduto);
    produto.nomeProduto[sizeof produto.nomeProduto - 1] = '\0';
    produto.codigoCategoria = antigo->codigoCategoria;
    produto.precoCompra = centavosDeFloatLegado(antigo->precoCompra);
    produto.margem = centavosDeFloatLegado(antigo->percentual); // 35.5% vira 3550
    produto.precoVenda = centavosDeFloatLegado(antigo->precoVenda);
    produto.estoque = antigo->estoque;
    produto.estoqueMinimo = antigo->estoqueMinimo;
    return produto;
}

void carregarProdutos(void) {
    FILE *f = fopen(ARQUIVO_PRODUTOS, "rb"); // Cria um arquivo binario para leitura
    if (!f) {
        if (errno != ENOENT) perror("Erro ao abrir arquivo de produtos para leitura"); // Na primeira execucao o arquivo ainda nao existe
        return;
    }
    liberarListaProdutos(); // Libera qualquer dado existente antes de carregar

    char assinatura[4];
    uint32_t versao = 0;
    bool formatoAtual = fread(assinatura, 1, 4, f) == 4
                        && memcmp(assinatura, ASSINATURA_PRODUTOS, 4) == 0
                        && fread(&versao, sizeof versao, 1, f) == 1;

    if (formatoAtual && versao == VERSAO_PRODUTOS) {
        Produto p;
        while (fread(&p, sizeof(Produto), 1, f) == 1) inserirProdutoCarregado(&p);
    } else if (formatoAtual) {
        fprintf(stderr, "Arquivo de produtos em versao desconhecida (%u). Nada foi carregado.\n", (unsigned)versao);
    } else {
        // Sem cabecalho: arquivo da versao antiga. Le, converte e regrava no formato novo.
        rewind(f);
        ProdutoLegado antigo;
        int convertidos = 0;
        while (fread(&antigo, sizeof antigo, 1, f) == 1) {
            Produto p = converterProdutoLegado(&antigo);
            inserirProdutoCarregado(&p);
            convertidos++;
        }
        fclose(f);
        if (convertidos > 0) {
            salvarProdutos();
            printf("Arquivo de produtos convertido para centavos (%d produtos).\n", convertidos);
        }
        return;
    }
    fclose(f);
}

// =============================================================================
// FUNÇÕES DE LIBERAÇÃO DE MEMÓRIA
// =============================================================================

void liberarListas(void) { // Funcao para liberar todas as listas
    liberarListaUsuarios();
    liberarListaClientes();
    liberarListaCategorias();
    liberarListaProdutos();
}

void liberarListaUsuarios(void) {
    NodeUsuario *atual = listaUsuarios; // Cria um ponteiro auxiliar para percorrer a lista de usuarios
    while (atual != NULL) { // Enquanto nao chegar no fim
        NodeUsuario *temp = atual; // Temporario recebe atual
        atual = atual->proximo; // Atual recebe o proximo usuario
        free(temp); // Libera a memoria do No temporario
    }
    listaUsuarios = NULL; // A lista de usuarios agora aponta para NULL
}

void liberarListaClientes(void) {
    NodeCliente *atual = listaClientes; // Cria um ponteiro auxiliar para percorrer a lista de clientes
    while (atual != NULL) {
        NodeCliente *temp = atual; // Temporario recebe atual
        atual = atual->proximo; // Atual recebe o proximo cliente
        free(temp); // Libera a memoria do No temporario
    }
    listaClientes = NULL; // A lista agora aponta para NULL
}

void liberarListaCategorias(void) {
    NodeCategoria *atual = listaCategorias; // Cria um ponteiro auxiliar para percorrer a lista de categorias
    while (atual != NULL) {
        NodeCategoria *temp = atual; // Temporario recebe atual
        atual = atual->proximo; // Atual recebe o proximo categoria
        free(temp); // Libera memoria do No temporario
    }
    listaCategorias = NULL; // A lista de categorias agora aponta para NULL
}

void liberarListaProdutos(void) {
    NodeProduto *atual = listaProdutos; // Cria um ponteiro auxiliar para percorrer a lista de produtos
    while (atual != NULL) {
        NodeProduto *temp = atual; // Temporario recebe atual
        atual = atual->proximo; // Atual recebe o proximo produto
        free(temp); // Libera a memoria do No temporario
    }
    listaProdutos = NULL; // A lista de produto aponta para NULL
}

// =============================================================================
// FUNÇÕES AUXILIARES
// =============================================================================

const char* obterNomeCategoria(int codCategoria) { // FUncao para obter o nome da categoria pelo codigo
    NodeCategoria *aux = listaCategorias; // Cria um ponteiro auxiliar para percorrer a lista de categorias
    while (aux != NULL) {
        if (aux->dados.codigo == codCategoria) { // Se o codigo da categoria for igual ao passado
            return aux->dados.nome; // Retorna o nome da categoria
        }
        aux = aux->proximo; // Vai para o proximo No
    }
    return NULL; // Se nao encontrar, retorna NULL
}

int obterProximoCodigoUsuario(void) { // Funcao para obter o proximo codigo de usuario
    if (listaUsuarios == NULL) return 1; // Se a lista de usuarios estiver vazia, o proximo codigo sera 1
    int maxCod = 0;
    for(NodeUsuario* aux = listaUsuarios; aux; aux = aux->proximo) { // Cria um ponteiro auxiliar para percorrer a lista de usuarios
        if(aux->dados.codigo > maxCod) maxCod = aux->dados.codigo; // Se o codigo do usuario for maior que o maximo encontrado, atualiza o maximo
    }
    return maxCod + 1; // Retorna o valor do maximo encontrado + 1, que sera o proximo codigo disponivel
}

int obterProximoCodigoCliente(void) { // Funcao para obter o proximo codigo de cliente
    if (listaClientes == NULL) return 1; // Se a lista de clientes estiver vazia, o proximo codigo sera 1
    int maxCod = 0;
    for(NodeCliente* aux = listaClientes; aux; aux = aux->proximo) { // Cria um ponteiro auxiliar para percorrer a lista de clientes
        if(aux->dados.codigo > maxCod) maxCod = aux->dados.codigo; // Se o codigo do cliente for maior que o maximo encontrado, atualiza o maximo
    }
    return maxCod + 1; // Retorna o valor do maximo encontrado + 1, que sera o proximo codigo disponivel
}

int obterProximoCodigoCategoria(void) { // Funcao para obter o proximo codigo de categoria
    if (listaCategorias == NULL) return 1; // Se a lista de categorias estiver vazia, o proximo codigo sera 1
    int maxCod = 0;
    for(NodeCategoria* aux = listaCategorias; aux; aux = aux->proximo) { // Cria um ponteiro auxiliar para percorrer a lista de categorias
        if(aux->dados.codigo > maxCod) maxCod = aux->dados.codigo; // Se o codigo da categoria for maior que o maximo encontrado, atualiza o maximo
    }
    return maxCod + 1; // Retona o valor do maximo encontrado + 1, que sera o proximo codigo disponivel
}

int obterProximoCodigoProduto(void) {
    if (listaProdutos == NULL) return 1; // Verifica se a lista de produtos esta vazia, se sim, o proximo codigo sera 1
    int maxCod = 0;
    for(NodeProduto* aux = listaProdutos; aux; aux = aux->proximo) { // Cria um ponteiro auxiliar para percorrer a lista de produtos
        if(aux->dados.codigo > maxCod) maxCod = aux->dados.codigo; // Se o codigo do produto for maior que o maximo encontrado, atualiza o maximo
    }
    return maxCod + 1; // Retorna o valor do maximo encontrado + 1, que sera o proximo codigo disponivel
}

void registrarLog(const char *mensagem) { // Funcao de registro de logs, parametro mensagem deve ser uma string
    time_t now; // time_t e usado para armazenar o tempo atual, biblioteca time.h
    time(&now); // Funcao time() preenche a variavel 'now' com o tempo atual em segundos desde 1 de janeiro de 1970 (Epoch)
    // Cria uma struct tm que converte o tempo em segundos para uma estrutura de tempo local, com campos como ano, mes, dia, hora, minuto e segundo
    struct tm *local = localtime(&now);
    if (local == NULL) return; // Se a conversao falhar, retorna sem fazer nada

    FILE *logFile = fopen(ARQUIVO_LOG, "a"); // Cria o arquivo log como append, para acrescentar no final
    if (logFile == NULL) return; // Se o arquivo nao puder ser aberto, retorna sem fazer nada

    // Formata a mensagem de log com a data e hora atual, e guarda no arquivo!
    fprintf(logFile, "[%02d/%02d/%04d %02d:%02d:%02d] %s\n",
            local->tm_mday, local->tm_mon + 1, local->tm_year + 1900,
            local->tm_hour, local->tm_min, local->tm_sec,
            mensagem);
    fclose(logFile);
}

void retiradaCaixa(void) { // Funcao Sangria
    if (usuarioLogado.permissao != ADMINISTRADOR) { // Verifica se o usuario logado e um administrador
        printf("\n>> ACESSO NEGADO: Apenas administradores podem realizar retiradas de caixa.\n");
        return;
    }
    limparTela();
    exibirCabecalho("RETIRADA DE CAIXA");
    printf("Saldo atual em caixa: R$ %s\n", reais(totalCaixa));

    Centavos valorRetirada;
    printf("Digite o valor a ser retirado (0 para cancelar): R$ ");

    if (!lerValorDigitado(&valorRetirada)) { // Verifica se o valor e valido
        printf(">> ERRO: Valor invalido!\n"); // Se nao for, exibe mensagem de erro e sai da funcao
        return;
    }

    if(valorRetirada == 0) {
        printf("Operacao cancelada.\n");
        return;
    }

    if (!sangriaPermitida(totalCaixa, valorRetirada, SALDO_MINIMO)) { // O caixa nao pode ficar abaixo do minimo
        printf(">> ERRO: Saldo insuficiente! A retirada deixaria o caixa abaixo do minimo de R$ %s\n", reais(SALDO_MINIMO));
        printf("Saldo atual: R$ %s | Saldo minimo apos retirada: R$ %s\n", reais(totalCaixa), reais(SALDO_MINIMO));
        return;
    }

    EventoLivro sangria = novoEvento(EVENTO_SANGRIA);
    adicionarCampo(&sangria, "valor", valorRetirada);
    adicionarCampo(&sangria, "saldo", totalCaixa - valorRetirada);
    if (!gravarEventoNoLivro(sangria)) {
        printf(">> ERRO: Nao foi possivel registrar a retirada no livro-caixa. Nada foi retirado.\n");
        return;
    }

    totalCaixa -= valorRetirada; // Se for sucesso, totalCaixa e atualizado
    totalSangrias += valorRetirada;
    char logMsg[128]; // Cria um array para o log
    snprintf(logMsg, sizeof logMsg, "Retirada de caixa (sangria) de R$ %s. Novo saldo: R$ %s",
             reais(valorRetirada), reais(totalCaixa));
    registrarLog(logMsg); // Registra o log da retirada junto com a mensagem

    printf("\n>> Retirada de R$ %s realizada com sucesso.\n", reais(valorRetirada));
    printf("Novo saldo do caixa: R$ %s\n", reais(totalCaixa));
}

void verificarEstoqueMinimo(void) {
    bool alerta = false;
    for(NodeProduto* aux = listaProdutos; aux; aux = aux->proximo){ // Cria um ponteiro auxiliar para percorrer a lista de produtos
        if(aux->dados.estoque <= aux->dados.estoqueMinimo){ // Se o estoque do produto for menor ou igual ao estoque minimo
            alerta = true; // Define alerta como verdadeiro
            break;
        }
    }
    if(alerta){ // Se o alerta for verdadeiro, exibe a mensagem de alerta
        printf("\n\n/!\\ ALERTA DE ESTOQUE BAIXO /!\\\n");
        printf("==============================================================\n");
        printf("Os seguintes produtos estao com estoque baixo ou zerado:\n");
        for(NodeProduto* aux = listaProdutos; aux; aux = aux->proximo){ // Cria um ponteiro auxiliar para percorrer a lista de produtos
            if(aux->dados.estoque <= aux->dados.estoqueMinimo){ // Se o estoque do produto for menor ou igual ao estoque minimo
                printf("- %s (Cod: %d) | Estoque: %d | Minimo: %d\n", aux->dados.nomeProduto, aux->dados.codigo, aux->dados.estoque, aux->dados.estoqueMinimo);
            } // Mostra o nome do produto, codigo, estoque atual e estoque minimo do produto alerta
        }
        printf("==============================================================\n");
        printf("Pressione ENTER para continuar...\n");
        pausarTela();
    }
}

void exibirRelatorioVendas(void) {
    limparTela();
    exibirCabecalho("VENDAS DESTA SESSAO");
    exibirLinha("Quantidade de vendas: %d", proximoNumeroVenda - 1);
    exibirLinha("Dinheiro: %d | Cartao: %d | Misto: %d",
                numVendasDinheiro, numVendasCartao, numVendasMisto);
    exibirSeparador();
    exibirValor("Faturamento", totalVendas);
    exibirValor("Recebido em dinheiro", totalDinheiroF);
    exibirValor("Recebido em cartao", totalCartaoF);
    exibirSeparador();
    pausarTela();
}

void exibirLogs(void) {
    limparTela();
    exibirCabecalho("LOGS DO SISTEMA");
    FILE *arquivo = fopen(ARQUIVO_LOG, "r");
    if (arquivo == NULL) {
        exibirLinha("Nenhum log encontrado.");
    } else {
        char linha[256];
        while (fgets(linha, sizeof(linha), arquivo)) {
            linha[strcspn(linha, "\n")] = '\0';
            exibirLinha("%s", linha);
        }
        fclose(arquivo);
    }
    exibirSeparador();
    pausarTela();
}

// =============================================================================
// FUNÇÕES DE LOGIN
// =============================================================================

bool fazerLogin(void) {
    char login[50];
    char senha[50];
    bool logado = false;

    limparTela();
    exibirCabecalho("ACESSO AO SISTEMA");

    exibirLinha("Informe seu usuario e senha para continuar.");
    exibirSeparador();
    printf("\n  Login: ");
    fgets(login, 50, stdin);
    login[strcspn(login, "\n")] = 0; // Remove o '\n' do final da string

    printf("  Senha: ");
    fgets(senha, 50, stdin);
    senha[strcspn(senha, "\n")] = 0; // Remove o '\n' do final da string

    NodeUsuario *aux = listaUsuarios; // Cria um ponteiro auxiliar para percorrer a lista de usuarios
    while (aux != NULL) { // Loop enquanto nao chegar ao final da lista
        // Verifica por copia se o login e senha correspondem ao usuario
        if (strcmp(aux->dados.login, login) == 0 && strcmp(aux->dados.senha, senha) == 0) {
            usuarioLogado = aux->dados; // Copia os dados do usuário para a global
            logado = true; // Atualiza o logado
            printf("\nBem-vindo, %s!\n", usuarioLogado.nome);
            break;
        }
        aux = aux->proximo; // Vai para o proximo usuario
    }

    if (!logado) { // Se nao encontrar o usuario
        printf("\n>> ERRO: Login ou senha incorretos. Tente novamente.\n");
    }
    return logado; // Retorna true se logado, false se nao logado
}


