# CFSynthex 0.5.5

Instrumento VST2 para o AKAI MPC Key 61 em modo standalone. O motor do
Scintilla processa MIDI e produz áudio estéreo a 44,1 kHz. São 80 timbres
integrados, incluindo Ring mod. (Laser Harp), com controles de volume,
seleção de timbre e ajustes relativos de corte e ressonância. O instrumento
responde a notas, velocity conforme o timbre, sustain e pitch bend de ±2 semitons.
A troca de timbre limpa as vozes e caudas em curso.

## Instalação

1. Use MPC OS 3.10.1 ou posterior no Key 61.
2. Em **Preferences → Enhancements (Beta)**, ative **Enable Enhancements**
   e **External Plugin Support**.
3. Copie a pasta inteira **Scintilla Port - VST - CFSynthex** para
   **VST2 Plugins** na raiz de um cartão SD ou pendrive.
4. Use a taxa de 44,1 kHz. Crie uma faixa de instrumento e escolha **CFSynthex** em **External VST Plugins**.
   Selecione um dos timbres e salve o projeto da maneira habitual.

## Origem e escopo

- O ZIP fornecido contém uma emulação JavaScript do painel e do 6502, sem
  síntese sonora. Os 40 primeiros timbres do Scintilla usam os mesmos 1.000
  bytes de dados de presets encontrados no início da ROM do ZIP. O script
  `verify_rom.py` confere essa correspondência. Os outros 40 timbres vêm das
  memórias do Scintilla.
- O DSP deriva de [scintilla-fm1](https://github.com/joakimeriksson/scintilla-fm1)
  no commit `276f501e31ab75e89956e9fe667ffc5728eb6662`. O port mantém o DSP
  em ponto fixo, dá a cada instância suas próprias áreas de trabalho e
  integra MIDI, automação, estado e interface pelo SDK da MPC.
- Este port cobre o instrumento e o banco de timbres. O painel completo do
  Synthex em uma única tela e o firmware do FM-1 ficam fora do escopo do port.
- O nome exibido no host é **CFSynthex**, com **Scintilla Port** como
  identificação provisória do fabricante. O projeto é independente da Akai.

## Compilação e licença

Na raiz do SDK incluído, execute `python3 tools/build.py 'plugins/CFSynthex'`.
O SDK usa Zig e pode baixá-lo na primeira compilação. Para conferir o banco
com o anexo, execute `python3 'plugins/CFSynthex/verify_rom.py' caminho/do/anexo.zip`.

O port e o motor seguem a GPL-3.0-only. Consulte `LICENSE` na pasta do
plugin-fonte. O SDK da inMusic segue a licença MIT, incluída na raiz do SDK.

## Interface e créditos

**HOME** mostra a foto do Elka Synthex e um teclado indicador A0–C8.
As 52 teclas brancas e 36 pretas mostram notas MIDI recebidas quando o host
atualiza os parâmetros de exibição. A foto de Matt Friedman mantém o fundo
original e está sob CC BY 3.0. O navegador abre tocando no nome ou em Timbres.
Selecione um dos quatro bancos de ROM ou quatro de memórias e toque no patch.
**Voltar** fecha o navegador. O banco lista dez patches por vez.

**PROGRAM** seleciona timbres independentes para Upper e Lower, a camada exibida,
afinação, modo Single/Split/Double, polifonia, ponto de divisão, balanço e Master.
**OSC**, **VCF**, **VCA**, **LFO 1**, **LFO 2**, **GLIDE** e **PERF** agrupam
os controles como no painel de hardware. Em páginas de edição, escolha Upper
ou Lower antes de mover os controles.

Os arquivos em `skins/` já estão prontos para o build. Para regenerá-los,
instale Pillow e rode `python3 plugins/CFSynthex/make_skin.py plugins/CFSynthex/build/params.json`
na raiz do SDK. A arte do letreiro e a foto usadas pelo script estão em `artwork/`.

Veja `CREDITOS.md` para autoria do sintetizador original, do motor e das
referências. O identificador VST foi preservado da versão anterior.
Como o nome e a pasta de instalação mudaram, a recuperação de projetos
criados com o nome anterior precisa ser verificada no MPC.

## Verificação do motor

No Linux, a partir da raiz do SDK, rode o teste dos timbres, do uníssono,
do corte imediato via MIDI e do isolamento de instâncias:

```sh
c++ -std=c++17 -O2 -pthread -Iframework -Iplugins/CFSynthex/src \
    plugins/CFSynthex/tests/check_engine.cpp plugins/CFSynthex/src/engine_synth.cpp \
    plugins/CFSynthex/src/engine_voice.cpp \
    plugins/CFSynthex/src/Effects.cpp plugins/CFSynthex/src/TapeDelay2.cpp \
    plugins/CFSynthex/src/BBDDelayLine.cpp -o plugins/CFSynthex/build/check_engine
plugins/CFSynthex/build/check_engine
```

O letreiro e a interface foram validados no pacote pelo SDK. A renderização
da interface, o toque, a seleção de presets e o desempenho no Key 61 físico
ainda precisam ser confirmados no aparelho.

## Programação sonora

Em **PROGRAM**, selecione os dois timbres. **Follow Upper** mantém o timbre
base de Lower ligado ao de Upper. Cada camada guarda seus próprios ajustes de
osciladores, filtro, envelopes, LFO, glide e chorus. **Patch** deixa o ajuste
original em vigor. Escolher outro timbre no navegador mantém as edições da
camada, enquanto carregar um dos programas de fábrica pelo host restaura as
duas camadas ao estado inicial. Os ajustes das versões anteriores continuam
disponíveis como base de compatibilidade. Salve ambos os timbres e suas
edições no projeto ou no preset do MPC.

Os parâmetros de atividade MIDI e da grade do sequenciador são indicadores
transitórios. O pacote inclui a pequena adaptação do framework do SDK e do
host_sim para esses parâmetros de leitura, que ficam fora dos chunks salvos.

Na página OSC, cada oscilador tem sua própria seleção por camada.
**P** recupera a forma do patch ou a edição anterior, **SQR** fixa a largura
em 50%, **PUL** permite ajustar a largura e **X-PWM** usa o outro oscilador.
Se o patch não definir profundidade de PWM cruzado, X-PWM inicia em 50%.
Ring Mod continua usando a saída de OSC 2 do motor.

## Encoders do MPC

Toque no pot ou fader para selecioná-lo e gire o encoder principal.
Em Screen Mode, selecione os bancos de quatro Q-Links no MPC. O primeiro
banco de Program controla Master Tune, Fine Tune, Split Point e Balance.
O primeiro banco de SEQ controla Frequency, Gate, Sequence e Loop.
Os bancos são fixos por aba e alguns agrupam Upper e Lower separadamente.

## Sequenciador

Para reproduzir desde o início e na tonalidade gravada, toque em **PLAY**.
**RESET** para a sequência e volta ao início.

Abra **SEQ** pela tecla de função dedicada. Pressione a mesma tecla novamente
para **SEQ CFG**. A grade mostra 16 eventos da linha por vez, com oito páginas
e destaque de reprodução. Escolha a linha em **Sequence** e pressione **Write**.
Também é possível escolher a linha depois de armar Write. A primeira entrada
substitui a gravação anterior dessa linha. Cada linha comporta até 128
eventos, com durações de várias pulsações.

- **Step** — toque notas para inseri-las. **Beats Rests** acrescenta uma pausa,
  ou prolonga a última nota se você a mantiver pressionada. **Delete**
  retira o último evento da gravação. Pressione **Write** para terminar.
- **Real Time** — arme **Write** e **Stop Ready**, então toque a primeira nota
  ou pressione **Beats Rests** para começar com uma pausa. As linhas já
  gravadas e habilitadas tocam durante a gravação. A entrada é monofônica
  por linha e quantizada pela **Frequency**.
- **Reproduzir** — sem Write, pressione **Stop Ready** e toque uma nota na
  zona de disparo para iniciar e transpor, ou use **Beats Rests** para tocar
  no tom original. **Frequency** ajusta a velocidade e **Gate** a abertura.
  Use **Play Line 1–4**, **Loop** e **Reset Seq** para controlar a reprodução.
- **SEQ CFG** — acione **Key Set** e toque a nota de referência. Use
  **Seq Split** e toque a nota mais alta da zona de disparo. O padrão MIDI
  é referência 36 e corte 48. Configure **Line 1–4 Voice** para distribuir
  as linhas entre Upper, Lower e Both quando o instrumento estiver em Split.

O banco e a referência de transposição são salvos no projeto/preset do MPC.
O sequenciador toca o próprio sintetizador. Sincronismo externo por pulsos,
reprodução exata dos retriggers legato do hardware e cassete ficam fora
desta versão.

## Efeitos

Ao abrir SET, os knobs numéricos recebem os valores efetivos do efeito.
Em Screen Mode, os Q-Links controlam esses mesmos parâmetros em bancos de
quatro. A edição de chorus acompanha Upper ou Lower conforme a camada selecionada.


A tecla **FX** abre uma lista fixa de nove efeitos. Use os botões **Off** e **On**
para desligar ou ligar cada efeito. **Auto** indica que ainda não há substituição
manual. **SET** abre exclusivamente os controles do efeito daquela linha.
**← FX** volta à lista. Os controles de chorus seguem a camada selecionada
em PROGRAM. Os demais efeitos são aplicados ao sinal combinado.

A lista inclui chorus I/II/III, reverb Scintilla, TapeDelay2, BBD, Greyhole,
flanger Faust, ChowPhaser, Diffuse Echo e Space Mod. Os efeitos novos começam
em bypass nos 80 timbres. Diffuse Echo e Space Mod são algoritmos próprios
inspirados nas referências da Valhalla. O BBD usa o núcleo linear do ChowDSP
com reconstrução e realimentação.

Para regenerar o C++ de Greyhole e do flanger, instale Faust 2.79.3 e execute
`sh plugins/CFSynthex/dsp/generate.sh` na raiz do SDK. O C++ gerado acompanha
o código-fonte e o build do plugin usa esses arquivos diretamente.
