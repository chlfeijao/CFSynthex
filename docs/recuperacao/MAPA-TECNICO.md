# Mapa técnico — CFSynthex 1.1.4

## Onde editar

| Parte | Arquivos |
| --- | --- |
| Empacotamento MPC | `plugins/CFSynthex/plugin.json`, `icon.png`, `tools/build.py`, `tools/package.py`, `tools/validate.py` |
| Instrumento e integração com o host | `plugins/CFSynthex/src/ScintillaMPC.cpp`, `framework/mpc_plugin.h`, `framework/mpc_vst2_abi.h` |
| Parâmetros | `plugins/CFSynthex/src/panel.inc`; níveis de configuração da página FX em `src/effect_knobs.inc` |
| GUI e controles físicos | `plugins/CFSynthex/skins/TUI.json`, `skins/Q-Links.json`, PNGs da skin e `assets/images/synthex_panel.png` |
| DSP | `plugins/CFSynthex/src/engine/`, unidades `engine_synth.cpp` e `engine_voice.cpp`, `Effects.cpp`, `src/fx/`, código e avisos em `dsp/` e `licenses/` |
| Sequenciador / banco User | `plugins/CFSynthex/src/Sequencer.hpp`, `src/UserBank.hpp` |
| Desktop | `desktop/CFSynthexVST3.cpp`, `desktop/DistrhoPluginInfo.h`, `desktop/build-vst3.sh`, `desktop/package-vst3.py`, DPF vendorizado em `desktop/third-party/DPF` |
| Manuais | `docs/manual/build-pt.py`, `docs/manual/build-en.py`, `docs/manual/images`, `docs/manual/requirements.txt` |

O motor usa 44,1 kHz como taxa nativa. O wrapper VST3 converte os buffers de
áudio e os tempos de eventos MIDI para essa taxa e mantém continuidade
entre blocos. No MPC, instância e processamento são mediados pelo SDK VST2.
`VERSION` na raiz pertence ao SDK. A versão do produto MPC está em
`plugin.json`, `makeInfo()` e no código do wrapper VST3.

## Interface e contrato dos parâmetros

As abas, em ordem, são HOME, PATCHES, LFO 1, TUNING, OSC 1, OSC 2, GLIDE,
NOISE, FILTER, FILTER ENV, AMP ENV, CHORUS, LFO 2, SEQ e FX. A fonte
autoritativa da apresentação final é a pasta `skins`. O
`make_skin.py` gera uma interface anterior e não deve sobrescrever essa pasta.

A interface MPC se conecta ao instrumento por índices VST e condições
`IndexedEnabling`. A compatibilidade exige preservar os índices existentes
e os IDs textuais do estado. Confira o efeito em `TUI.json`, em
`Q-Links.json` e nas tabelas de escolhas se acrescentar parâmetros. A
1.1.4 manteve a tabela de 458 posições da 1.1.3 e acrescentou:

| Índice VST (base zero) | ID | Uso |
| --- | --- | --- |
| 437 | `seq_play` | Comando PLAY do usuário |
| 458 | `seq_playing` | Leitura transitória do LED de PLAY |
| 459 | `home_timbre_name` | Leitura transitória do nome Upper na HOME |
| 460 | `seq_follow_keys` | Chave persistente da transposição pelo teclado |

O instrumento distingue valores efetivos exibidos e edições armazenadas.
`cachePanelValues` resolve o painel pelo patch e camada, e
`hostParameterValue` oferece essa leitura ao host. O estado preserva
a intenção de herdar o preset ou sobrescrever um parâmetro. Essa separação
evita gravar as posições restauradas como novas edições de som.

O MPC pode manter um valor na interface até a próxima navegação. Ao mudar
as leituras do sequenciador, do nome do timbre e do editor de FX, o código
publica o valor e solicita atualização do host. O PLAY usa um botão de
entrada e uma imagem de estado independente. Uma regressão comum é
vincular o LED apenas ao valor do último toque, deixando-o aceso após o fim
natural da sequência.

Na interface, `vintage_age` mostra 0–50 anos em passos de 5. Internamente,
o parâmetro continua em 0–100 com passo 10 para preservar a representação
dos estados da reconstrução.

## Estado e arquivos pessoais

- O chunk do SDK usa o cabeçalho `MPCP` e IDs textuais de parâmetros.
  `saveExtraState` e `loadExtraState` registram o sequenciador. Os
  eventos codificam nota ou pausa, velocidade e duração. O sequenciador
  mantém também referência e limite de transposição.
- O UserBank grava `001.cfpatch` a `128.cfpatch` em `CFSynthex User`.
  O formato atual tem a assinatura `CFS1`, um snapshot de timbre e o índice
  do timbre-base. Escrita em disco acontece em uma thread de apoio, com
  arquivo temporário, confirmação de sobrescrita e substituição ao final.
  Antes de mudar a estrutura, planeje versão e migração do formato.
- O VST3 salva o estado do projeto e as associações MIDI Learn nos estados
  `project` e `midi_cc`. O editor genérico depende do host para expor os
  controles e encaminhar MIDI CC.
- Evite alocar memória, fazer I/O ou adquirir locks no callback de áudio.
  Ao mudar a comunicação com a interface, preserve a atualização em
  tempo real e teste a troca de programas durante reprodução.

## Identidades e referências de build

- Nome e pasta do MPC vêm do manifesto. O uid `Swk6` identifica a família
  do instrumento para instalação e projetos que já o usam.
- SDK MPC na revisão `c2a720c87dd68cec2d95fe0382099f9b279c3707` e
  Scintilla de referência na revisão `276f501e31ab75e89956e9fe667ffc5728eb6662`.
  O wrapper VST3 inclui DPF `4238e1c7f0351bbe488d79f0899c540543ac7583`.
- Zig 0.15.2 gerou os binários. O alvo ARM32 é
  `arm-linux-gnueabihf.2.31` com Cortex-A17. O alvo ARM64 é
  `aarch64-linux-gnu.2.31` com Cortex-A55. O VST3 Windows usa
  `x86_64-windows-gnu`, e o bundle macOS combina `x86_64-macos` e
  `aarch64-macos`. A versão distribuída do bundle pede macOS 13 ou superior.
- Os manuais foram gerados com as versões de Pillow e ReportLab fixadas
  em `docs/manual/requirements.txt`, mais DejaVu. Os arquivos PNG de
  referência já estão no repositório.
