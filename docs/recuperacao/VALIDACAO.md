# Validação e retomada — 1.1.4

## O que tem evidência registrada

| Item | Estado da 1.1.4 |
| --- | --- |
| Fonte recuperável | Tag `v1.1.4`, commit `76f6fc359b3f1d4b1dca41ac7a26c8057520aeed`, contém arquivos C/C++, SDK, dependências, skin, ferramentas e fontes dos manuais. |
| MPC 32 e 64 bits | SDK validou o pacote. Em emulação ARM, cada binário passou 19 verificações do host-sim, incluindo MIDI e renderização. |
| Motor de áudio e interface de parâmetros | Teste em Linux cobriu os 80 presets, edição por camada, posição de controles, FX/Q-Link no motor, persistência User, encerramento de PLAY e retorno de estado. |
| Sequenciador | Testes em Linux cobriram notas, ligações, pausas, exclusão, gate, tempo real, estado e FOLLOW KEYS. Um host simulado recebeu o desligamento de PLAY e a atualização da interface sem LOOP. |
| VST3 | O teste pelo ABI VST3 no Linux tocou a 44,1, 48 e 96 kHz. Os binários Windows e macOS foram compilados e empacotados com as arquiteturas esperadas. |
| Documentação | Manuais PT e EN de 23 páginas. As fontes e figuras foram usadas para regenerar os dois PDFs na preparação do lançamento. |
| Publicação | Downloads públicos conferidos contra SHA-256. O GitHub recusou o upload nativo de anexos; os arquivos foram guardados na branch `downloads-v1.1.4` e vinculados ao lançamento público. |

O responsável declarou a versão encerrada. Os testes registrados acima
continuam distintos de uma matriz de homologação em todos os modelos MPC,
DAWs e sistemas. Os VST3 de desktop usam o editor de parâmetros da DAW. O
bundle macOS Universal foi distribuído sem notarização Apple. Um editor
próprio para desktop, importação de `.cfs` e instalações em outras versões
do macOS exigiriam planejamento e validação novos.

## Reexecutar os testes existentes

Partindo da raiz do repositório, com C++17 e Zig 0.15.2:

```bash
p=plugins/CFSynthex
python3 tools/build.py "$p" --zig /path/to/zig
python3 tools/package.py "$p" --out dist

c++ -std=c++17 -O2 -I"$p/src" "$p/tests/check_sequencer.cpp" -o /tmp/cf-check-sequencer
/tmp/cf-check-sequencer

c++ -std=c++17 -O2 -pthread -Iframework -I"$p/src" \
  "$p/tests/check_engine.cpp" "$p/src/engine_synth.cpp" "$p/src/engine_voice.cpp" \
  "$p/src/Effects.cpp" "$p/src/TapeDelay2.cpp" "$p/src/BBDDelayLine.cpp" \
  -o /tmp/cf-check-engine
/tmp/cf-check-engine

.sdk-tools/host_sim "$p/build/native/cfsynthex.so" test --notes 60,64,67

c++ -std=c++17 -O2 -Idesktop/third-party/DPF/distrho/src \
  desktop/check-vst3.cpp -ldl -o /tmp/cf-check-vst3
ZIG=/path/to/zig desktop/build-vst3.sh x86_64-linux-gnu.2.31 /tmp/CFSynthex.so
/tmp/cf-check-vst3 /tmp/CFSynthex.so
```

O teste host-sim ARM usa a mesma fonte em `tools/host-sim/host_sim.cpp`,
compilada para a arquitetura do binário. Use QEMU user-mode e a libc
correspondente ao alvo, em um ambiente de teste que possa ler os
arquivos da versão. A emulação valida o carregamento e o DSP, enquanto
o MPC físico valida o transporte, a interação e a atualização visual.

## Regressões a verificar ao retomar

1. **Timbres e Q-Links.** Alterne banco e programa na HOME e confirme o nome
   no seletor superior. Teste Upper e Lower, o reflexo dos valores dos
   pots, o rotary principal, os quatro Q-Links e a posição inicial em FX SET.
2. **Sequenciador.** Comece pela pista 1, registre notas e pausas em Step e
   tempo real, troque EVENT PAGE e limpe a pista selecionada. A grade deve
   responder sem sair da tela. Confirme PLAY sem LOOP e o LED apagando ao
   fim. Com LOOP, teste parar por PLAY e por STOP / READY. Alterne FOLLOW
   KEYS durante a execução e confira KEY SET e SEQ SPLIT.
3. **SSD e estado.** Salve um som em slot vazio, confirme nome e destino,
   tente sobrescrever com Cancelar e depois com Confirmar. Reabra e
   recarregue. Preserve o banco antigo ao testar instalação.
4. **Desktop.** Escaneie o VST3 em uma DAW Windows x64 e em macOS Intel e
   Apple Silicon. Abra uma faixa, toque MIDI, compare 44,1/48/96 kHz,
   confira programa, automação, MIDI Learn, reabertura do projeto e saída
   após descarregar a instância. Registre DAW, versão, OS e arquitetura.
5. **Release.** Antes de divulgar, confira nome de pasta, manifesto,
   arquiteturas, créditos, tag, fonte correspondente e os hashes
   recuperados pelo link público. Guarde as duas versões do manual e
   regenere os PDFs se houver mudança de interface.

## Lições para manutenção

- Compilar uma base antiga com o número novo não garante que ela
  preservou a interface e as funções aprovadas. Compare recursos e
  comportamento com a referência antes de substituir um pacote.
- Um elemento desenhado pode ter o vínculo errado no host. Teste tanto o
  índice/ID e o processamento quanto a atualização do LED, do label ou
  da posição do controle no aparelho.
- Preserve o checkout/tarball de fonte, assets, licenças e scripts no
  mesmo marco que os binários. O instalador sozinho não recupera o
  fonte, e logs de outra sessão não substituem o histórico Git.
- Ao retomar para a 1.1.5 ou outra revisão, parta de uma branch isolada,
  mantenha intactas as tags publicadas e registre os testes reais antes
  de declarar equivalência em hardware ou DAW.
