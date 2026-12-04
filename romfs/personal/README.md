# romfs/personal/ — tabelas Personal do PKSM-Core

Esta pasta vai dentro do romfs do app (`.3dsx` e `.cia`) e o
PKSM-Core lê daqui as tabelas Personal em tempo de execução
(`romfs:/personal/`, ver `include/PKSMCORE_CONFIG.h`).

**Os arquivos `personal*` NÃO ficam no repositório.** Eles vêm do
submódulo `core/` (pasta `personals/` do PKSM-Core) e são copiados
para cá:

- no GitHub Actions: pelo workflow (`.github/workflows/build.yml`,
  passo "Copiar dados personal do core p/ romfs"), ANTES do `make`;
- localmente: rode `./tools/populate-romfs.sh` na raiz do repo
  (precisa do submódulo clonado: `git clone --recursive`).

São 12 arquivos: `personal1`, `personal2`, `personal3`,
`personal4`, `personal5`, `personal6`, `personal7`, `personal7b`,
`personal8`, `personal8a`, `personal9` e `personal9a`. O mínimo
para X/Y/ORAS/Sun/Moon/USUM seria `personal6` e `personal7`, mas
o build copia todos.

**Sem estes arquivos o app compila, mas o clone e o nível 100
falham no 3DS**: o core lança exceção ao abrir a tabela, o shim
retorna erro e o app restaura o `.bak` (foi o bug C2 da revisão
da V2). O `.gitkeep` existe só para a pasta vazia entrar no git.
