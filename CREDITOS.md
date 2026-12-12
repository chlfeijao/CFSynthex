# Créditos do CFSynthex

- **Mario Maggi e Elka** — projeto e fabricação do Elka Synthex original,
  respectivamente. O painel, os controles e o letreiro do instrumento são
  referências visuais. [Acervo EBOARDMUSEUM](https://www.eboardmuseum.com/elka-synthex_en.html)
- **pecostm32** — [Elka_Synthex_Emulator](https://github.com/pecostm32/Elka_Synthex_Emulator),
  commit `ccee4ffd2b07c107808aebcfbfb1eb82eda01d5a`, GPL-3.0.
  A memória do emulador em JavaScript foi usada para conferir os 40 presets da ROM.
- **Joakim Eriksson e contribuidores** — [Scintilla para FM-1](https://github.com/joakimeriksson/scintilla-fm1),
  commit `276f501e31ab75e89956e9fe667ffc5728eb6662`, GPL-3.0-only.
  O motor em C e o banco integrado são a base do port. O motor deriva do
  [synthex-web](https://github.com/joakimeriksson/ai-smarthome/tree/master/audio/software-synth/synthex),
  de Joakim Eriksson, sob BSD-2-Clause (aviso em `LICENSE-synthex-web`).
- **Paul Wiffen** — timbre Laser Harp (Ring mod.) associado ao Synthex original.
  [Scintilla para FM-1](https://github.com/joakimeriksson/scintilla-fm1)
- **inMusic Brands, Inc.** — [MPC Plugin Builder SDK](https://github.com/inmusic-software/mpc-plugin-builder-sdk),
  commit `c2a720c87dd68cec2d95fe0382099f9b279c3707`, licença MIT.
- **Referências visuais e históricas** — fotos do painel no EBOARDMUSEUM,
  imagens de referência fornecidas no projeto e
  [resenha da Electronics & Music Maker, dezembro de 1982](https://www.muzines.co.uk/articles/elka-synthex/4443).

O código do port segue a GPL-3.0-only. As licenças dos componentes de terceiros
são preservadas. A atribuição das referências visuais é independente da licença
do código.

## Efeitos e sequenciador no CFSynthex 0.4.0

- **Chris Johnson / Airwindows** — [TapeDelay2](https://www.airwindows.com/tapedelay2/),
  MIT. O processamento de ponto flutuante foi adaptado a partir do commit
  `f06250c08225d4040af3addab2026e99779ef42e` para uso sem o wrapper VST original.
- **Jatin Chowdhury / ChowDSP** — [BBDDelay](https://github.com/jatinchowdhury18/BBDDelay)
  (`eb219742ff53b15e11efbaf9bc38b002610cf9b9`) e
  [ChowPhaser](https://github.com/jatinchowdhury18/ChowPhaser)
  (`31eac4df747e9a778a6efe53d461f526343cb61d`), BSD-3-Clause.
  O port usa o núcleo linear e filtros do BBD e as seções de fase e feedback
  do phaser, com controles próprios e sem JUCE.
- **Julian Parker e Till Bovermann** — [Greyhole no Faust](https://faustlibraries.grame.fr/libs/reverbs/#regreyhole),
  MIT. **Julius O. Smith III** e **GRAME** — [bibliotecas Faust](https://github.com/grame-cncm/faustlibraries),
  incluindo o flanger e blocos auxiliares. Os avisos STK-4.3, MIT, LGPL com
  exceção Faust e os demais avisos constam em `licenses/Faust-Debian-copyright.txt`.
  As fontes dos wrappers e as bibliotecas da distribuição Faust 2.79.3
  estão em `dsp/`.
- **Sean Costello / Valhalla DSP** — Supermassive e Space Modulator
  foram referências sonoras para Diffuse Echo e Space Mod, DSPs próprios.
- **Elka** — o [manual do Synthex](https://static1.squarespace.com/static/5b8ede67f8370ad56d7d0d50/t/61ba427ae1ce1873a4215f14/1639596671034/Elka-Synthex-User-Manual.pdf)
  orientou o fluxo do sequenciador de quatro linhas.

Os avisos de atribuição e textos de licença dos efeitos portados acompanham
o código em `licenses/`.

## Fotografia da Home

**Matt Friedman** — [Elkasynthex.jpg](https://commons.wikimedia.org/wiki/File:Elkasynthex.jpg),
[CC BY 3.0](https://creativecommons.org/licenses/by/3.0/). A fotografia foi
redimensionada e centralizada sobre um suporte claro, com o fundo original.
O arquivo original acompanha o código em `artwork/synthex.jpg`.

## VST3

- **Filipe Coelho e contribuidores** — [DISTRHO Plugin Framework](https://github.com/DISTRHO/DPF), revisão `4238e1c7f0351bbe488d79f0899c540543ac7583`, licença ISC. O framework e sua camada travesty hospedam o motor no formato VST3.
