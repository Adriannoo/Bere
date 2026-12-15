#ifndef PLATAFORMA_H
#define PLATAFORMA_H
#include <stdbool.h>
#include <stdio.h>
#include <time.h>
#include "dinheiro.h"
bool prepararPastaDados(void);
// Forca a gravacao no disco (fflush + fsync/_commit). Retorna false em erro.
bool sincronizarArquivo(FILE *arquivo);
// Data e hora local em "AAAA-MM-DDTHH:MM:SS" (buffer de pelo menos 20 bytes).
bool dataHoraAtualISO(char *buffer, size_t tamanho);
// Hora local de forma reentrante (localtime_r/localtime_s). Retorna false em erro.
bool horaLocal(time_t instante, struct tm *destino);
void limparTela(void);
void pausarTela(void);
void aguardarSegundos(unsigned int segundos);
void exibirSeparador(void);
void exibirLinha(const char *formato, ...);
void exibirCabecalho(const char *titulo);
void exibirValor(const char *rotulo, Centavos valor);
#endif
