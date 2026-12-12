# Decisões preservadas — 1.1.4

## Origem e distribuição

- CFSynthex é um instrumento independente, aberto e de distribuição livre,
  inspirado no Elka Synthex de Mario Maggi. O motor base é Scintilla para FM-1,
  de Joakim Eriksson e contribuidores. A ROM do emulador de pecostm32 serviu
  para conferir os primeiros 40 programas. Use [CREDITOS.md](../../CREDITOS.md)
  para atribuições de software, DSP e imagens.
- O MPC usa VST2 externo, com ARM32 e ARM64. A instalação vai em
  `VST2 Plugins/Synth Patch Vault - VST - CFSynthex` e usa o uid `Swk6`.
  O ícone entregue é o arquivo de 270 × 110 na raiz do pacote. Para o
  desktop, há VST3 Windows x64 e macOS Universal.
- Os links de entrega apontam para arquivos do próprio GitHub, sem
  intermediários. O lançamento público organiza os arquivos da branch de
  distribuição e os hashes. O repositório guarda as fontes e os recursos.

## Interface do MPC

- O visual aprovado usa metal escuro, laterais de madeira, botões claros
  com LED e pots com profundidade e escala numerada. A identidade aprovada
  traz CF bege, SYNTHEX cinza claro e sublinhado sob a marca inteira.
  Mantenha tamanhos consistentes de botões e pots entre as seções.
- HOME usa a imagem do Synthex em proporção. O seletor no canto superior
  direito exibe o nome do timbre ativo e abre a lista. BANK e PROGRAM
  continuam embaixo. A proposta final retirou o LCD sobre a foto e o
  teclado indicador de 88 teclas.
- PATCHES reúne Upper, Lower e o banco User. A seleção do timbre de uma
  camada deve atualizar a leitura do painel sem aplicar ao outro layer
  alterações do timbre antigo. A escolha Lower precisa funcionar pelo
  botão de aplicação. Preserve as 15 abas da versão publicada.
- O parâmetro físico principal deve acompanhar o controle tocado e os
  quatro Q-Links devem atualizar os controles associados na tela. A
  interface publicada traz os mapas por página.
- FX tem uma lista com liga/desliga e SET para abrir a configuração
  individual, com retorno à lista. Ao abrir SET, os knobs mostram os
  valores efetivos do efeito. Chorus Synthex fica no painel CHORUS.
- Mostre prova da disposição visual antes de compilar quando houver
  alteração que o responsável queira aprovar. As referências finais de
  HOME e SEQ estão em [docs/manual/images](../manual/images).

## Timbres, camadas e FX

- Banco de fábrica com 80 sons e banco User com 128 destinos. Os arquivos
  de patches ficam no SSD e carregam automaticamente pelo plug-in. Mostre
  o número e o nome no slot e peça confirmação antes de sobrescrever.
- Upper e Lower suportam modos Single, Split e Double. Layer Balance
  chega aos extremos de cada camada. O indicador de banco User e os
  estados do efeito devem refletir o conteúdo carregado.
- A seção usa reverb Scintilla, TapeDelay2, BBD Delay, Greyhole, Flanger,
  ChowPhaser, Diffuse Echo e Space Mod, além do Chorus Synthex na própria
  seção. Diffuse Echo e Space Mod são DSPs próprios inspirados em efeitos
  semelhantes. Não são binários ou código distribuído da Valhalla.
- Vintage é acionado por botão e regulado de 0 a 50 anos, de 5 em 5.
  O modelo aplica tolerâncias de afinação e de corte por voz, com efeito
  mais perceptível no máximo.
- O patch extra Laser Harp foi dispensado na reconstrução. A conversão
  Cherry Audio Elka-X dependia de um formato utilizável e não entrou na
  edição. O banco `.cfpatch` atual não importa diretamente o `.cfs`
  legado.

## Sequenciador

- Quatro pistas, com seleção na pista 1 por padrão e área de disparo
  inicial até MIDI 108. SEQ SPLIT permite alterar o limite. A grade
  mostra notas e pausas durante a gravação. CLEAR TRACK limpa a pista
  escolhida e atualiza a grade. As setas EVENT PAGE atualizam a leitura
  sem sair da tela.
- Em Step, BEATS / RESTS é momentâneo e insere uma pausa ou prolonga a
  nota quando ela está pressionada. O fluxo de tempo real preserva o
  comportamento de disparo por BEATS / RESTS. Mantenha separados os
  comandos PLAY, STOP / READY, LOOP e RESET.
- Sem LOOP, o fim da sequência encerra PLAY e apaga o LED. Com LOOP,
  pressionar PLAY de novo ou STOP / READY deve parar e apagar o LED.
  O LED indica reprodução efetiva.
- FOLLOW KEYS fica à direita de STOP / READY, na mesma linha e com o mesmo
  tamanho. Ligado, transpõe a sequência com notas na zona de disparo.
  Desligado, conserva as alturas gravadas. KEY SET define a referência.
- Foi solicitado estudar gravação ilimitada. O código final preservado
  tem capacidade de 128 eventos por pista, mostrados em oito páginas de
  16. Eventos podem durar várias pulsações. Trate qualquer expansão como
  mudança de formato que exige teste de compatibilidade.

## O que aconteceu na recuperação

1. O GitHub anterior guardava uma revisão de fonte mais antiga e o
   instalador MPC 1.1.3 compilado. As duas branches então examinadas
   diferiam somente pelo ZIP instalado, e os logs entregues pertenciam
   ao SynthexLab e ao CFSynclavier II.
2. Uma primeira compilação recompôs Clear Track e Vintage, mas saiu com
   outra interface e sem o banco User. Ela não substitui a aprovação da
   1.1.3. Não usá-la como base de release.
3. O pacote 1.1.3 aprovado forneceu skin, ícone e Q-Links. O binário
   original em emulação ARM permitiu conferir a ordem da interface e
   dos parâmetros. A 1.1.4 reuniu esses recursos com código reconstruído
   e passou a guardar o repositório completo sob uma tag.
4. Os VST3 desta versão usam o editor de parâmetros da DAW. O usuário
   encerrou a 1.1.4, e esse encerramento não equivale a teste em todas
   as DAWs, sistemas e revisões de MPC.

Não há evidência de que arquivar a conversa apagou o fonte. Para futuras
entregas, produza o ZIP de fonte a partir do commit/tag, preserve as
dependências e as fontes dos manuais, e valide o download publicado
contra o hash antes de encerrar.
