# CFSynthex


## CFSynthex 1.1.4

[Notas do lançamento](https://github.com/chlfeijao/CFSynthex/releases/tag/v1.1.4) · [Hashes SHA-256](https://raw.githubusercontent.com/chlfeijao/CFSynthex/48ce728b51df0c46f80b5258ff71ef72058c5012/downloads/SHA256SUMS.txt)

- [MPC 3.10.1, ARM de 32 e 64 bits](https://raw.githubusercontent.com/chlfeijao/CFSynthex/48ce728b51df0c46f80b5258ff71ef72058c5012/downloads/CFSynthex-1.1.4-MPC.zip)
- [VST3 para Windows x64](https://raw.githubusercontent.com/chlfeijao/CFSynthex/48ce728b51df0c46f80b5258ff71ef72058c5012/downloads/CFSynthex-1.1.4-VST3-Windows-x64.zip)
- [VST3 para macOS Universal](https://raw.githubusercontent.com/chlfeijao/CFSynthex/48ce728b51df0c46f80b5258ff71ef72058c5012/downloads/CFSynthex-1.1.4-VST3-macOS-Universal.zip)
- [Manual em português](https://raw.githubusercontent.com/chlfeijao/CFSynthex/48ce728b51df0c46f80b5258ff71ef72058c5012/downloads/CFSynthex-Manual-PT.pdf) · [English user manual](https://raw.githubusercontent.com/chlfeijao/CFSynthex/48ce728b51df0c46f80b5258ff71ef72058c5012/downloads/CFSynthex-Manual-EN.pdf)
- [Código-fonte para recuperação](https://raw.githubusercontent.com/chlfeijao/CFSynthex/48ce728b51df0c46f80b5258ff71ef72058c5012/downloads/CFSynthex-1.1.4-Fonte.zip) · [Instruções de recuperação](docs/BUILD-AND-RECOVERY.md) · [Decisões e continuidade](docs/recuperacao/README.md)

![Tela HOME do MPC](docs/manual/images/home.png)
![Sequenciador do MPC](docs/manual/images/sequencer.png)


Esta reconstrução usa o código disponível do CFSynthex como base. No sequenciador,
**Clear Track** apaga a pista selecionada e libera a nota que essa pista estiver
tocando. Em **TUNING**, **Vintage** ativa variações de afinação e de frequência
de corte por voz. **Age** vai de 0 a 50 anos em passos de 5.
Aos 50 anos, a variação por oscilador pode chegar a ±18 cents e a frequência
de corte do filtro pode variar em até ±1,2 semitom por voz.
A escala em anos representa a intensidade do modelo de tolerâncias.

Ao selecionar um timbre, o painel mostra os valores de síntese e efeitos
do som carregado. Upper e Lower têm leituras de parâmetros independentes.

Na HOME, o LCD ao lado de **TIMBRES** mostra o nome do programa Upper ativo.
Na tela SEQ, as notas, **CLEAR TRACK** e **EVENT PAGE** atualizam a leitura
sem trocar de tela. A edição em FX atualiza as posições ao abrir cada efeito
e ao trocar de timbre.

O LED de **PLAY** acompanha o estado do sequencer por um indicador
somente de leitura. Com **LOOP** desligado, ele apaga
ao fim da sequência. Com **LOOP** ligado, tocar em **PLAY** novamente ou em
**STOP / READY** encerra a reprodução e apaga o LED.

O build de MPC usa os recursos das 15 telas da edição 1.1.3 e a ordem de
seus 458 parâmetros originais, seguidos do indicador de PLAY. A pasta `plugins/CFSynthex/skins` é a fonte da interface
desta edição. O script `make_skin.py` pertence à interface anterior.

O banco User disponibiliza 128 posições e carrega automaticamente os sons
salvos em `CFSynthex User`, dentro da pasta instalada no SSD. A reconstrução
grava arquivos `.cfpatch`. A leitura dos arquivos `.cfs` da edição 1.1.3
ainda não foi implementada. Guarde os arquivos anteriores para migração.

Esta edição é uma candidata de teste para MPC. A resposta visual no aparelho
e a equivalência sonora com a edição 1.1.3 ainda precisam ser confirmadas.
O projeto contém o alvo VST2 do SDK MPC.

Sintetizador inspirado no Elka Synthex para AKAI MPC standalone.

O [guia do plugin](plugins/CFSynthex/README.md) descreve instalação, controles e testes.
Veja também os [créditos](CREDITOS.md) e a [licença do plugin](plugins/CFSynthex/LICENSE).

## Telas do CFSynthex 1.0.0

![Tela inicial do CFSynthex 1.0.0](docs/screenshots/1.0.0/home.png)

[Veja a galeria completa com 29 telas e estados](docs/screenshots/1.0.0/README.md).

## Compilar

Na raiz do repositório, com as dependências do MPC Plugin Builder SDK instaladas:

```sh
python3 tools/build.py plugins/CFSynthex
python3 tools/package.py plugins/CFSynthex
```

A base do SDK corresponde à revisão `c2a720c87dd68cec2d95fe0382099f9b279c3707`.
