# Fixando o submódulo PKSM-Core (item A3 da revisão da V2)

O `core/` é um submódulo git apontando para
https://github.com/FlagBrew/PKSM-Core, branch `master`
(ver `.gitmodules`). Um submódulo flutuante em `master` significa
que cada checkout pode trazer um core diferente — e o core está
em desenvolvimento ativo (depois de set/2026 ganhou suporte a
Gen 9, Legends: Arceus e SwSh, entre outros). Por isso, depois do
primeiro build verde, o submódulo deve ser fixado num commit
conhecido.

## Hash verificado

- **Verificado em 2026-12-04 19:32 (-03), via API do GitHub:**
  HEAD = `05f1be33c86d98ab379b7f0ae3db455e7782e50f`
  ("clang-format", 2026-09-06T14:41:03Z, por Bernardo Giordano).
  Este é o candidato a pin.
- **Observação não confirmada:** a página do repositório
  (crawl de 2026-12-04 22:15 UTC) mostrava "Current commit:
  `d9bca6fcdf622760a0aa963565b102276e2ae2a3`", mas a API do
  GitHub negou acesso (403) ao tentar confirmar às 22:35 UTC e
  a lista de commits buscada às 22:31 UTC ainda começava com
  `05f1be3`. **NÃO fixe em `d9bca6f` sem antes confirmar** com
  o comando abaixo — pode ser cache desatualizado da página.

## Procedimento para fixar (depois do primeiro build verde)

```sh
# 1. Confirme o HEAD atual do core no GitHub:
git ls-remote https://github.com/FlagBrew/PKSM-Core.git HEAD

# 2. Com o repositório clonado (com submódulos), fixe o core:
cd core
git checkout 05f1be33c86d98ab379b7f0ae3db455e7782e50f
cd ..
git add core
git commit -m "Fixa PKSM-Core em 05f1be3 (build verde)"

# 3. Verifique que o build do Actions continua verde e atualize
#    este arquivo com o hash fixado e a data.
```

## Por que não mudar o `.gitmodules` agora

O pin de um submódulo é um **gitlink** (a entrada `core` no
índice do git), não o `.gitmodules`: o `.gitmodules` só diz
*de onde* clonar e *qual branch* acompanhar; o commit fixado
vive no índice do repositório e só pode ser registrado com o
submódulo clonado localmente. Não há clone local aqui (só o
workspace, sem `.git` do projeto), então alterar o
`.gitmodules` às cegas não fixaria nada — e poderia quebrar o
checkout recursivo do Actions. Registrar o hash aqui e fixar
depois do primeiro build verde é o caminho certo.

## Nota

Nosso shim só usa APIs de Gen 6/7 do core (PK6/PK7, Sav6/Sav7),
então as novidades de Gen 8/9 do core não nos afetam — mas um
core futuro pode mudar uma assinatura que usamos. Se o build
quebrar após um `git submodule update`, o primeiro suspeito é
o core ter andado: volte para o hash fixado acima.
