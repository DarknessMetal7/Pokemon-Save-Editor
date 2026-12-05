#pragma once

/* Configuracao do PKSM-Core (ver README do core, secao "Usage in
 * another project"): o core procura este arquivo no include path.
 * Definimos o que o core exige:
 *   _PKSMCORE_LANG_FOLDER: pasta de onde as strings de idioma do
 *   core sao carregadas em tempo de execucao.
 *   _PKSMCORE_PERSONAL_FOLDER: pasta de onde as tabelas Personal
 *   (personal1..personal9a) sao carregadas em tempo de execucao.
 *
 * ATENCAO — a pasta personal E OBRIGATORIA, e a falta dela ja
 * quebrou este projeto uma vez (revisao da V2, item C2): o core
 * le as tabelas Personal para praticamente tudo que importa no
 * clone e na edicao — setAbility(slot), level() (EXP pela taxa de
 * crescimento), baseFriendship() e o PersonalXYORAS/PersonalSMUSUM
 * usado pelo PK6/PK7. Sem os arquivos, readPersonal() lanca
 * std::runtime_error ("Could not open personal file..."); o shim
 * captura a excecao e retorna erro, o app restaura o .bak e nada
 * e clonado — o app nao quebra, mas o clone e o nivel 100 nao
 * funcionam. Os arquivos NAO ficam no repositorio: eles vem do
 * submodulo core/ (pasta personals/ do PKSM-Core) e sao copiados
 * para romfs/personal/ pelo workflow do GitHub Actions ANTES do
 * make (ver .github/workflows/build.yml) e, localmente, pelo
 * script tools/populate-romfs.sh. Sao 12 arquivos: personal1,
 * personal2, personal3, personal4, personal5, personal6,
 * personal7, personal7b, personal8, personal8a, personal9 e
 * personal9a. O minimo para X/Y/ORAS/Sun/Moon/USUM seria
 * personal6 e personal7, mas o build copia todos.
 *
 * Nosso app NAO usa as strings do core (nomes de especies, golpes,
 * natures etc. vem de source/database.c, em pt-BR na interface e
 * com os nomes oficiais em ingles), entao nenhum arquivo precisa
 * existir na pasta de idiomas hoje. Se um dia alguma funcao do core
 * que precise de strings for usada (ex.: i18n::species), copie a
 * pasta strings/ do repositorio do PKSM-Core para romfs:/strings/
 * (pastas por idioma: eng, fre, ger, ita, jpn, kor, spa, chs, cht
 * — nao existe pasta de portugues no core).
 * _PKSMCORE_GETLINE_FUNC: definido abaixo como "__getline" (ver
 * comentario apos este bloco). Opcionais nao definidos:
 * (o app e single-thread; o padrao com thread_local funciona no 3DS)
 * e _PKSMCORE_EXTRA_LANGUAGES (nao usado). */
#define _PKSMCORE_LANG_FOLDER "romfs:/strings/"
#define _PKSMCORE_PERSONAL_FOLDER "romfs:/personal/"

/* Build #11 (run 47448987210): o -D_GNU_SOURCE=1 do Makefile NAO
 * resolveu o erro do template load<T> do core
 * (core/source/i18n/i18n_internal.hpp, macro _PKSMCORE_GETLINE_FUNC):
 * o "getline" padrao nao e declarado no TU mesmo com o flag. O
 * proprio PKSM contorna isso definindo a macro como "__getline"
 * (o simbolo interno da newlib — a getline.c da newlib implementa
 * __getline, que chama __getdelim) no 3ds/include/PKSMCORE_CONFIG.h
 * dele. O core respeita a definicao: i18n_internal.hpp inclui este
 * arquivo antes do #define padrao da macro. Sem isto, o GCC 14 do
 * devkitARM rejeita o template ("there are no arguments to
 * 'getline' that depend on a template parameter [-Wtemplate-body]").
 * O -D_GNU_SOURCE=1 continua no Makefile (o PKSM tambem o define)
 * para as demais funcoes POSIX do core. */
#ifndef _PKSMCORE_GETLINE_FUNC
#define _PKSMCORE_GETLINE_FUNC __getline
#endif
