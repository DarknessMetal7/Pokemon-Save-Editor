# Fixando o PKSM-Core (item A3 da revisão da V2)

O `core/` é a pasta onde vive o PKSM-Core
(https://github.com/FlagBrew/PKSM-Core). **Não é um submódulo
git de verdade neste repositório**: o arquivo `.gitmodules`
existe, mas a árvore não tem a entrada `core` (gitlink, modo
160000) — o upload via interface web do GitHub não cria
submódulos. Por isso o checkout do Actions (`submodules:
recursive`) não baixa nada, e o workflow baixa o core com
`git clone` no passo "Clonar PKSM-Core" (ver
`.github/workflows/build.yml`).

O pin é o hash nesse passo do workflow — não é um gitlink e
não vive no `.gitmodules`. Para mudar o pin, edite o hash no
`build.yml`.

## Hash fixado (pin atual)

- **Commit:** `05f1be33c86d98ab379b7f0ae3db455e7782e50f`
  ("clang-format", 2026-09-06T14:41:03Z, por Bernardo Giordano).
- **Verificado em 2026-12-04 19:32 (-03), via API do GitHub.**
- **Observação não confirmada:** a página do repositório
  (crawl de 2026-12-04 22:15 UTC) mostrava "Current commit:
  `d9bca6fcdf622760a0aa963565b102276e2ae2a3`", mas a API do
  GitHub negou acesso (403) ao tentar confirmar às 22:35 UTC e
  a lista de commits buscada às 22:31 UTC ainda começava com
  `05f1be3`. **NÃO fixe em `d9bca6f` sem antes confirmar** com
  o comando abaixo — pode ser cache desatualizado da página.

## Para mudar o pin

```sh
# 1. Confirme o HEAD atual do core no GitHub:
git ls-remote https://github.com/FlagBrew/PKSM-Core.git HEAD

# 2. Edite o hash no passo "Clonar PKSM-Core" de
#    .github/workflows/build.yml e suba o workflow. O CI clona
#    o core nesse hash (com --recursive, trazendo memecrypto e
#    pcg-cpp) e o passo "Verificar submodulos" valida o clone.
```

## Build local

O `make` precisa da pasta `core/` com os fontes do core e do
`memecrypto`. Como não há submódulo, clone manualmente:

```sh
git clone --recursive https://github.com/FlagBrew/PKSM-Core core
git -C core checkout 05f1be33c86d98ab379b7f0ae3db455e7782e50f
git -C core submodule update --init --recursive
./tools/populate-romfs.sh
make
```

## Por que não mudar o `.gitmodules`

O `.gitmodules` aqui é só um registro de origem (de onde vem o
core e qual branch acompanhar). Sem gitlink na árvore ele não
faz o checkout baixar nada — e editar o `.gitmodules` às cegas
não cria o submódulo. Se um dia o repo passar a ser gerenciado
por git de verdade (clone local com `.git`), aí sim dá para
registrar o `core` como submódulo e fixar o pin como gitlink;
até lá, o pin vive no `build.yml`.

## Nota

Nosso shim só usa APIs de Gen 6/7 do core (PK6/PK7, Sav6/Sav7),
então as novidades de Gen 8/9 do core não nos afetam — mas um
core futuro pode mudar uma assinatura que usamos. Se o build
quebrar após uma mudança de pin, o primeiro suspeito é o core
ter andado: volte para o hash fixado acima.
