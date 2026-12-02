# CFSynthex

Sintetizador inspirado no Elka Synthex para AKAI MPC standalone.

O [guia do plugin](plugins/CFSynthex/README.md) descreve instalação, controles e testes.
Veja também os [créditos](CREDITOS.md) e a [licença do plugin](plugins/CFSynthex/LICENSE).

## Compilar

Na raiz do repositório, com as dependências do MPC Plugin Builder SDK instaladas:

```sh
python3 tools/build.py plugins/CFSynthex
python3 tools/package.py plugins/CFSynthex
```

A base do SDK corresponde à revisão `c2a720c87dd68cec2d95fe0382099f9b279c3707`.
