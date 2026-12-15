#ifndef DINHEIRO_H
#define DINHEIRO_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Valores monetarios sempre em centavos inteiros: R$ 49,80 e guardado como 4980.
// Assim nao ha erro de arredondamento de ponto flutuante em troco, caixa e relatorios.
typedef int64_t Centavos;

// Tamanho minimo do buffer de formatarCentavos (sinal, 17 digitos, ponto, 2 decimais e '\0').
#define TAMANHO_TEXTO_CENTAVOS 24

// Converte texto com ate duas casas decimais ("49", "49,8", "49.80", " 0,05 ")
// para centesimos inteiros. Aceita virgula ou ponto, sem sinal e sem separador de milhar.
// Retorna false para texto vazio, invalido ou grande demais.
bool lerValorDecimal(const char *texto, int64_t *centesimos);

// Formata centavos como "49.80" ou "-12.30" no buffer informado.
// Retorna o proprio buffer para uso direto em printf.
const char *formatarCentavos(Centavos valor, char *buffer, size_t tamanho);

// Preco de venda a partir do custo e da margem em centesimos de ponto percentual
// (35,5% = 3550). Arredonda meio centavo para cima.
Centavos calcularPrecoVenda(Centavos precoCompra, int64_t margemCentesimos);

// Converte um valor float gravado pela versao antiga dos arquivos para centavos.
Centavos centavosDeFloatLegado(float valor);

#endif
