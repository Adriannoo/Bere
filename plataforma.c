#include "plataforma.h"
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <stdarg.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif
#ifdef _WIN32
#include <direct.h>
#include <io.h>
#include <windows.h>
#else
#include <unistd.h>
#endif

#if !defined(S_ISDIR) && defined(_S_IFDIR)
#define S_ISDIR(modo) (((modo) & _S_IFMT) == _S_IFDIR)
#endif

bool prepararPastaDados(void) {
#ifdef _WIN32
    int resultado = _mkdir("dados");
#else
    int resultado = mkdir("dados", 0700);
#endif
    if (resultado == 0) return true;
    if (errno == EEXIST) {
        struct stat pasta;
        if (stat("dados", &pasta) == 0 && S_ISDIR(pasta.st_mode)) return true;
    }
    perror("Nao foi possivel preparar a pasta de dados");
    return false;
}

bool sincronizarArquivo(FILE *arquivo) {
    // fflush so entrega os dados ao sistema operacional; fsync/_commit pede a gravacao no disco
    if (fflush(arquivo) != 0) return false;
#ifdef _WIN32
    return _commit(_fileno(arquivo)) == 0;
#else
    return fsync(fileno(arquivo)) == 0;
#endif
}

bool horaLocal(time_t instante, struct tm *destino) {
#ifdef _WIN32
    return localtime_s(destino, &instante) == 0;
#else
    return localtime_r(&instante, destino) != NULL;
#endif
}

bool dataHoraAtualISO(char *buffer, size_t tamanho) {
    struct tm local;
    if (!horaLocal(time(NULL), &local)) return false;
    return strftime(buffer, tamanho, "%Y-%m-%dT%H:%M:%S", &local) > 0;
}

void limparTela(void) {
    fflush(stdout);
#ifdef _WIN32
    HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO tela;
    if (!GetConsoleScreenBufferInfo(console, &tela)) return;
    DWORD tamanho = (DWORD)tela.dwSize.X * tela.dwSize.Y;
    DWORD escritos;
    COORD inicio = {0, 0};
    FillConsoleOutputCharacterA(console, ' ', tamanho, inicio, &escritos);
    FillConsoleOutputAttribute(console, tela.wAttributes, tamanho, inicio, &escritos);
    SetConsoleCursorPosition(console, inicio);
#else
    if (isatty(STDOUT_FILENO)) printf("\033[2J\033[H");
#endif
}

void pausarTela(void) {
    printf("\nPressione Enter para continuar...");
    fflush(stdout);
    int caractere;
    while ((caractere = getchar()) != '\n' && caractere != EOF) {}
}

void aguardarSegundos(unsigned int segundos) {
#if defined(__EMSCRIPTEN__)
    emscripten_sleep(segundos * 1000); // devolve o controle ao navegador (Asyncify)
#elif defined(_WIN32)
    Sleep(segundos * 1000);
#else
    sleep(segundos);
#endif
}


static void corDestaque(bool ativar) {
#ifdef _WIN32
    HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO tela;
    if (!GetConsoleScreenBufferInfo(console, &tela)) return;
    static WORD corOriginal;
    static bool inicializada = false;
    if (!inicializada) { corOriginal = tela.wAttributes; inicializada = true; }
    WORD destaque = (corOriginal & 0xF0) | FOREGROUND_GREEN | FOREGROUND_BLUE | FOREGROUND_INTENSITY;
    SetConsoleTextAttribute(console, ativar ? destaque : corOriginal);
#else
    if (isatty(STDOUT_FILENO)) printf(ativar ? "\033[36m" : "\033[0m");
#endif
}

void exibirSeparador(void) {
    corDestaque(true);
    printf("+----------------------------------------------------------------------------+\n");
    corDestaque(false);
}

void exibirLinha(const char *formato, ...) {
    char texto[512];
    va_list argumentos;
    va_start(argumentos, formato);
    vsnprintf(texto, sizeof(texto), formato, argumentos);
    va_end(argumentos);
    printf("| %-74.74s |\n", texto);
}

void exibirCabecalho(const char *titulo) {
    exibirSeparador();
    corDestaque(true);
    exibirLinha("MERCADO DONA BERE");
    corDestaque(false);
    exibirLinha("%s", titulo);
    exibirSeparador();
}

void exibirValor(const char *rotulo, Centavos valor) {
    char texto[TAMANHO_TEXTO_CENTAVOS];
    exibirLinha("%-49.49s R$ %20s", rotulo, formatarCentavos(valor, texto, sizeof texto));
}
