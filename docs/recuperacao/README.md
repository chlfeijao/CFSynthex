# Recuperação do CFSynthex 1.1.4

**Estado registrado:** 1.1.4 encerrada pelo responsável do projeto. Este
registro serve para abrir outra sessão, reconstruir a revisão ou retomar
manutenção sem depender da conversa original. O código distribuído fica na
tag `v1.1.4`. Esta documentação de continuidade fica em `main`.

## Por onde começar

| Arquivo | O que preserva |
| --- | --- |
| [Decisões do projeto](DECISOES.md) | Interface, comportamento aprovado, escopo e histórico da reconstrução. |
| [Mapa técnico](MAPA-TECNICO.md) | Arquivos de entrada, parâmetros, fluxo áudio/GUI, dados e compatibilidade. |
| [Validação e retomada](VALIDACAO.md) | Testes repetíveis, evidência da 1.1.4 e pontos que exigem aparelho ou DAW. |
| [Manifesto de artefatos](artefatos.json) | Repositório, commits imutáveis, URLs e hashes SHA-256. |
| [Compilação e recuperação](../BUILD-AND-RECOVERY.md) | Toolchain, empacotamento e ferramentas que regeneram os manuais. |
| [Créditos e licenças](../../CREDITOS.md) | Origem do motor, dos efeitos e dos recursos de interface. |

## Restaurar em outro computador

1. Clone o [repositório público](https://github.com/chlfeijao/CFSynthex). Leia
   estes arquivos em `main` e abra o código da tag `v1.1.4` em uma árvore
   separada se precisar comparar com a edição distribuída.
2. A partir de `main`, execute
   `python3 tools/recover-release.py /caminho/para/backup`. O comando
   restaura o fonte, o MPC, os dois VST3 e os dois PDFs e valida cada hash.
   Para comparar também com o MPC anterior, acrescente `--include-reference`.
3. Para reconstruir, use o ZIP de código-fonte recuperado ou a tag e siga
   o guia de compilação. Em uma máquina sem rede, use o backup já baixado e
   confira sua integridade com o manifesto.
4. Restaure os projetos do MPC e a pasta pessoal `CFSynthex User`
   separadamente. Copie-a somente para a instalação correspondente ao
   formato dos timbres.

Os arquivos do lançamento foram preservados no Git na branch
`downloads-v1.1.4`. As URLs usam o commit dessa branch para que a revisão
continue identificável mesmo se a branch avançar. O ZIP da 1.1.4 recompõe
o projeto publicado. O fonte exato da 1.1.3 continua sem localização
confirmada.

## Começar uma nova sessão

> Vamos manter o CFSynthex 1.1.4, tag v1.1.4, como base. Leia
> docs/recuperacao/DECISOES.md, MAPA-TECNICO.md e VALIDACAO.md antes de editar.
> Preserve o uid Swk6, a ordem dos parâmetros e os arquivos do banco User.
> Confira o que a revisão realmente faz nos testes, mostre uma prova antes
> de compilar alterações visuais que exijam aprovação e entregue links
> diretos para os arquivos publicados no GitHub.
