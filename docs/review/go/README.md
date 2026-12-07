[Comece aqui](../start-here.pt-BR.md) · [1 Licença e IA](../../CONTRIBUTING.pt-BR.md) · [2 Guia do revisor](../README.pt-BR.md) · [3 Fork](https://github.com/fernandozuher/morfo/fork) · **4 Seu port** · Consulta: [Decisões](../../decisions.pt-BR.md) · [Perguntas em aberto](../../open-questions.pt-BR.md)

# Revisão do port de Go

Esta é a página do port: a ordem das etapas, o estado de cada uma e um exemplo de
resposta em Go. Comece pela linha 0 da tabela e siga a ordem. O autor mantém a
coluna "Estado" atualizada.

Em Go, cada módulo do morfo é um pacote: `nullish`, por exemplo, é o pacote
`go/morfonullish`. A exceção são `io-input` e `io-output`, que ficam no mesmo
pacote, `go/morfoio`.

Nenhuma decisão já tomada vale para o port de Go inteiro. As que valem para um
módulo, e as perguntas ainda em aberto sobre ele, estão citadas na abertura desse
módulo.

## Ordem e estado

Os módulos vêm do que tem menos funções para o que tem mais. Uma família numerada
(`Read2` a `Read8`, `ReduceMany2` a `ReduceMany8`) conta como uma função. Estado em
branco quer dizer que o roteiro ainda não foi publicado.

| Ordem | Entrada ou módulo | Funções | Estado |
|---|---|---|---|
| 0 | [Entrada do port](port-entry.md) | | não revisado |
| 1 | `nullish` ([abertura](nullish/opening.md)) | 2 | não revisado |
| 2 | `strings` | 2 | |
| 3 | `search` | 2 | |
| 4 | `sets` | 4 | |
| 5 | `io-output` | 4 | |
| 6 | `combinatorics` | 4 | |
| 7 | `io-input` | 9 | |
| 8 | `math` | 13 | |
| 9 | `collections` | 19 | |

## Um exemplo de "discordo" em Go

O caso é inventado, só para mostrar a forma: o campo de que se discorda, o que
deveria ser, e a função da biblioteca padrão que mostra isso.

Suponha que o roteiro da abertura de um módulo dissesse:

> **Nome:** `CountIf`.

Uma resposta completa seria:

> - [x] discordo
>
> - **Campo:** Nome.
> - **Como deveria ser:** `CountFunc`.
> - **Função da biblioteca padrão que mostra isso:** em Go, a função que recebe um
>   predicado termina em `Func`: `slices.IndexFunc`, `slices.ContainsFunc`.
