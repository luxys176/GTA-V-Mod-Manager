# GTA V Mod Manager

Homebrew para PS4 com GoldHEN, com interface navegável pelo DualShock 4 e suporte inicial ao mod Velora.

## Estado do projeto

- Interface PS4 e navegação pelo controle: implementadas.
- Região USA (CUSA00419) e Europa (CUSA00411): seleção e persistência implementadas.
- Velora SPRX e ZIP: incorporados ao executável durante o build.
- Núcleo de instalação/desinstalação: implementado em branch de desenvolvimento; requer validação no console.
- Geração de PKG: automatizada no GitHub Actions; o artefato só é publicado se a compilação e a criação do pacote terminarem com sucesso.

## Uso no PS4

1. Instale o PKG pelo instalador de pacotes do GoldHEN.
2. Abra o GTA V Mod Manager.
3. Entre em **Configurações** e escolha a região correta do GTA V.
4. Entre em **Instalar Mods** e pressione X novamente para instalar o Velora.
5. Para remover o Velora, entre em **Mods** e pressione X novamente.

O instalador tenta preservar os dados e o plugin que já existiam, guardando-os em `/data/GTAVModManager/backups`. A seção correspondente do `plugins.ini` é editada sem substituir as configurações de outras regiões.

## Requisitos

- PS4 compatível com homebrew e GoldHEN.
- GTA V instalado com Title ID CUSA00419 ou CUSA00411.
- O caminho do plugin é `/data/GoldHEN/plugins/Velora.sprx`.
- Os dados do mod são instalados em `/data/Velora`.

## Build

O workflow **Build GTA V Mod Manager** compila o `eboot.bin`, gera `sce_sys/param.sfo`, cria o PKG e publica o artefato `GTA-V-Mod-Manager-PKG`.

A branch de desenvolvimento é `feature/velora-installer`. A `main` permanece separada até a validação.

## Aviso

A criação bem-sucedida do PKG não comprova, sozinha, que o instalador funciona no console. A instalação real do Velora deve ser testada primeiro com backup disponível e com a região correta selecionada. O workflow também verifica a estrutura do pacote antes de publicar o artefato e valida o PKG final com a ferramenta oficial do OpenOrbis.
