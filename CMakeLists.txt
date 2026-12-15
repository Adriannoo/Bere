cmake_minimum_required(VERSION 3.16)
project(Bere LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(BERE_WERROR "Tratar avisos como erros (usado na CI)" OFF)
option(BERE_SANITIZE "Compilar com AddressSanitizer e UndefinedBehaviorSanitizer" OFF)

# Opcoes comuns a todos os alvos
add_library(bere_opcoes INTERFACE)
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(bere_opcoes INTERFACE -Wall -Wextra -Wpedantic -Wstrict-prototypes)
    if(BERE_WERROR)
        target_compile_options(bere_opcoes INTERFACE -Werror)
    endif()
    if(BERE_SANITIZE)
        target_compile_options(bere_opcoes INTERFACE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(bere_opcoes INTERFACE -fsanitize=address,undefined)
    endif()
endif()
if(NOT WIN32)
    # isatty, sleep e mkdir sao POSIX: com C11 estrito precisam ser habilitados
    target_compile_definitions(bere_opcoes INTERFACE _DEFAULT_SOURCE)
endif()

# Nucleo: regras puras, sem entrada/saida. E o que os testes exercitam.
add_library(bere_nucleo STATIC nucleo/dinheiro.c nucleo/regras.c nucleo/livro.c nucleo/sha256.c)
target_include_directories(bere_nucleo PUBLIC nucleo)
target_link_libraries(bere_nucleo PUBLIC bere_opcoes)
if(NOT MSVC)
    target_link_libraries(bere_nucleo PUBLIC m)
endif()

# Aplicacao de terminal
add_executable(bere bere_4.c plataforma.c)
target_link_libraries(bere PRIVATE bere_nucleo)

if(EMSCRIPTEN)
    # Versao web: o mesmo programa em WebAssembly, com o terminal do navegador
    # (xterm.js + xterm-pty). Asyncify pausa o programa no fgets/scanf sem travar a pagina.
    set_target_properties(bere PROPERTIES SUFFIX ".mjs")
    target_link_options(bere PRIVATE
        -sASYNCIFY -sFORCE_FILESYSTEM -sALLOW_MEMORY_GROWTH -sENVIRONMENT=web
        -sEXPORTED_RUNTIME_METHODS=FS
        "--js-library=${CMAKE_SOURCE_DIR}/web/vendor/emscripten-pty.js")
endif()

# Testes
enable_testing()
add_executable(teste_nucleo tests/teste_nucleo.c)
target_link_libraries(teste_nucleo PRIVATE bere_nucleo)
add_test(NAME nucleo COMMAND teste_nucleo)

add_executable(teste_livro tests/teste_livro.c)
target_link_libraries(teste_livro PRIVATE bere_nucleo)
add_test(NAME livro COMMAND teste_livro)

add_executable(teste_sha256 tests/teste_sha256.c)
target_link_libraries(teste_sha256 PRIVATE bere_nucleo)
add_test(NAME sha256 COMMAND teste_sha256)
