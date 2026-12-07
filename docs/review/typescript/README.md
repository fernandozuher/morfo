[Comece aqui](../start-here.pt-BR.md) · [1 Licença e IA](../../CONTRIBUTING.pt-BR.md) · [2 Guia do revisor](../README.pt-BR.md) · [3 Fork](https://github.com/fernandozuher/morfo/fork) · **4 Seu port** · Consulta: [Decisões](../../decisions.pt-BR.md) · [Perguntas em aberto](../../open-questions.pt-BR.md)

# Revisão do port de TypeScript

Esta é a página do port: a ordem das etapas, o estado de cada uma e um exemplo de
resposta em TypeScript. Comece pela linha 0 da tabela e siga a ordem. O autor mantém
a coluna "Estado" atualizada.

Em TypeScript, o port é um pacote só, em `typescript/`, com um arquivo por função em
`typescript/src/`: `or_if_nullish.ts`, por exemplo, exporta `orIfNullish`. Os
módulos são os de `docs/modules/`.

## O que se revisa aqui

Este port tem as mesmas funções do [port de JavaScript](../javascript/README.md), e
quem o revisa já revisou aquele. Por isso a revisão de TypeScript olha só o que
muda:

- **A entrada do port e a abertura de cada módulo** são respondidas por inteiro. Os
  tipos fazem parte da declaração, e a declaração é o assunto da abertura.
- **O roteiro de cada função** cobre só o que difere do arquivo de JavaScript: os
  tipos e, se houver, o trecho do corpo que é diferente.

Comece este port depois de terminar o de JavaScript.

Uma decisão já tomada vale para o port inteiro:

- **Os nomes de arquivo são em `snake_case`.** `lower_bound.ts` exporta `lowerBound`,
  e o costume em TypeScript é `kebab-case` ou o próprio nome exportado. Os arquivos
  seguem os nomes das operações nos documentos dos módulos, que são os mesmos nos
  dez ports.

As decisões que valem para um módulo, e as perguntas ainda em aberto sobre ele,
estão citadas na abertura desse módulo.

## Ordem e estado

A ordem é a do port de JavaScript: do módulo que tem menos funções para o que tem
mais. As formas de uma mesma função (`read(parser)`, `read(n, parser)`) contam como
uma. Estado em branco quer dizer que o roteiro ainda não foi publicado.

| Ordem | Entrada ou módulo | Funções | Estado |
|---|---|---|---|
| 0 | [Entrada do port](port-entry.md) | | não revisado |
| 1 | `nullish` ([abertura](nullish/opening.md)) | 2 | não revisado |
| 2 | `io-output` | 2 | |
| 3 | `strings` | 4 | |
| 4 | `search` | 4 | |
| 5 | `combinatorics` | 4 | |
| 6 | `io-input` | 4 | |
| 7 | `math` | 14 | |
| 8 | `collections` | 24 | |

O módulo `sets` não existe neste port: a linguagem já tem `Set.prototype.isSubsetOf`
e os métodos vizinhos.

## Um exemplo de "discordo" em TypeScript

O caso é inventado, só para mostrar a forma: o campo de que se discorda, o que
deveria ser, e a função da biblioteca padrão que mostra isso.

Suponha que o roteiro da abertura de um módulo dissesse:

> **Parâmetros:** um array de valores (`values: T[]`).

Uma resposta completa seria:

> - [x] discordo
>
> - **Campo:** Parâmetros.
> - **Como deveria ser:** `values: Iterable<T>`.
> - **Função da biblioteca padrão que mostra isso:** as funções da biblioteca padrão
>   que só percorrem a entrada aceitam qualquer iterável: `Array.from(iterable)`,
>   `new Set(iterable)`, `new Map(iterable)`.
