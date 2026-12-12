# CFSynthex VST3 1.1.4

O VST3 usa o mesmo motor do MPC e expõe os controles pela interface de parâmetros
da DAW. A skin touchscreen do MPC permanece no pacote MPC.

- Windows x64: copie a pasta `CFSynthex.vst3` para
  `C:\Program Files\Common Files\VST3` e solicite nova busca de plugins na DAW.
- macOS 13 ou posterior, Intel e Apple Silicon: copie `CFSynthex.vst3` para
  `~/Library/Audio/Plug-Ins/VST3` e solicite nova busca de plugins.
  O pacote de teste não tem assinatura Developer ID nem notarização Apple.

Em uma faixa de instrumento, selecione CFSynthex e envie MIDI para a faixa.
No editor de parâmetros da DAW, escolha um timbre e ajuste os controles.
Para MIDI Learn, ajuste o parâmetro de destino, acione **MIDI Learn** e mova
um controle MIDI CC. Use **MIDI Clear** para apagar as associações.
A DAW precisa encaminhar MIDI CC para o instrumento.

O SDK DPF de Filipe Coelho e contribuidores está em `third-party/DPF`.
Revisão de origem: `4238e1c7f0351bbe488d79f0899c540543ac7583`.
Consulte o arquivo LICENSE incluído.

Compile a partir da raiz com Zig 0.15.2:

```sh
desktop/build-vst3.sh x86_64-windows-gnu /tmp/CFSynthex.vst3
desktop/build-vst3.sh aarch64-macos /tmp/CFSynthex-arm64
desktop/build-vst3.sh x86_64-macos /tmp/CFSynthex-intel
```

O teste de integração `check-vst3.cpp` usa o ABI VST3 no Linux e envia
notas MIDI a 44,1, 48 e 96 kHz. Os binários de Windows e macOS são
compilações cruzadas e precisam de teste em uma DAW nesses sistemas.
