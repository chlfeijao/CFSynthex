# Compilação e recuperação / Build and recovery

A tag `v1.1.4` contém o código C/C++, o SDK MPC, o wrapper VST3 com a cópia
do DPF utilizada, os recursos de interface e as fontes dos manuais. O lançamento
traz links diretos para os ZIPs, os dois PDFs e os hashes SHA-256, versionados
na branch `downloads-v1.1.4`.

## Obter a revisão / Check out the release

```sh
git clone --branch v1.1.4 https://github.com/chlfeijao/CFSynthex.git
cd CFSynthex
```

O ZIP de código-fonte do lançamento é um arquivo dessa mesma tag. O código
reconstruído da 1.1.4 usa os recursos da interface da 1.1.3 aprovada. O histórico
anterior e a tag `v1.1.3-mpc` preservam o lançamento anterior.

## MPC

Toolchain usada: Zig 0.15.2 e Python 3. O build gera os binários ARM de 32
e 64 bits. Copia o ícone e a interface de `plugins/CFSynthex/skins`, que é a
fonte visual desta edição.

```sh
python3 tools/build.py plugins/CFSynthex --zig /path/to/zig
python3 tools/package.py plugins/CFSynthex --out dist
```

## Desktop VST3

O DPF está em `desktop/third-party/DPF`, revisão
`4238e1c7f0351bbe488d79f0899c540543ac7583`. Use Bash, Zig 0.15.2 e Python 3.

```sh
mkdir -p dist/vst3-build
ZIG=/path/to/zig desktop/build-vst3.sh x86_64-windows-gnu dist/vst3-build/CFSynthex-win.vst3
ZIG=/path/to/zig desktop/build-vst3.sh aarch64-macos dist/vst3-build/CFSynthex-mac-arm64
ZIG=/path/to/zig desktop/build-vst3.sh x86_64-macos dist/vst3-build/CFSynthex-mac-intel
python3 desktop/package-vst3.py dist/vst3-build dist
```

O VST3 usa a interface de parâmetros da DAW. Os binários são compilações
cruzadas, e o pacote macOS é Universal e sem notarização Apple. O teste
`desktop/check-vst3.cpp` usa o ABI VST3 no Linux. As instruções de instalação
estão em `desktop/README.md`.

## Manuais / Manuals

As fontes dos manuais e as figuras necessárias estão em `docs/manual`.
Instale as dependências Python e as fontes DejaVu indicadas abaixo.
Os PDFs são gravados em `dist`, salvo se houver um diretório alternativo
em `CFSYNTHEX_MANUAL_OUT`.

```sh
python3 -m pip install -r docs/manual/requirements.txt
python3 docs/manual/build-pt.py
python3 docs/manual/build-en.py
```

Se a família DejaVu não estiver em `/usr/share/fonts/truetype/dejavu`,
defina `CFSYNTHEX_DEJAVU_FONT_DIR` para a pasta com DejaVu Sans Regular/Bold,
DejaVu Serif e DejaVu Sans Mono.

## Pastas de usuário / User data

Os timbres gravados no MPC são arquivos `.cfpatch` em `CFSynthex User`,
dentro da pasta instalada no SSD. Faça backup dessa pasta ao lado dos seus
projetos do MPC. Os timbres pessoais e os projetos do usuário ficam fora do
repositório público. O lançamento não importa os arquivos `.cfs` da edição 1.1.3.

Depois de baixar os artefatos do lançamento, use `sha256sum -c SHA256SUMS.txt`
na pasta com os arquivos para conferir a integridade.
