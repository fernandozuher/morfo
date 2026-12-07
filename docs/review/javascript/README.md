[Comece aqui](../start-here.pt-BR.md) · [1 Licença e IA](../../CONTRIBUTING.pt-BR.md) · [2 Guia do revisor](../README.pt-BR.md) · [3 Fork](https://github.com/fernandozuher/morfo/fork) · **4 Seu port** · Consulta: [Decisões](../../decisions.pt-BR.md) · [Perguntas em aberto](../../open-questions.pt-BR.md)

# Revisão do port de JavaScript

Esta é a página do port: a ordem das etapas, o estado de cada uma e um exemplo de
resposta em JavaScript. Comece pela linha 0 da tabela e siga a ordem. O autor mantém
a coluna "Estado" atualizada.

Em JavaScript, o port é um pacote só, em `javascript/`, com um arquivo por função em
`javascript/src/`: `or_if_nullish.js`, por exemplo, exporta `orIfNullish`. Os
módulos são os de `docs/modules/`.

Quem revisa este port revisa depois o de TypeScript, só no que ele tem de diferente.
A [página do port de TypeScript](../typescript/README.md) diz como.

Uma decisão já tomada vale para o port inteiro:

- **Os nomes de arquivo são em `snake_case`.** `lower_bound.js` exporta `lowerBound`,
  e o costume em JavaScript é `kebab-case` ou o próprio nome exportado. Os arquivos
  seguem os nomes das operações nos documentos dos módulos, que são os mesmos nos
  dez ports.

As decisões que valem para um módulo, e as perguntas ainda em aberto sobre ele,
estão citadas na abertura desse módulo.

## Ordem e estado

Os módulos vêm do que tem menos funções para o que tem mais. As formas de uma mesma
função (`read(parser)`, `read(n, parser)`) contam como uma. Estado em branco quer
dizer que o roteiro ainda não foi publicado.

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

## Um exemplo de "discordo" em JavaScript

O caso é inventado, só para mostrar a forma: o campo de que se discorda, o que
deveria ser, e a função da biblioteca padrão que mostra isso.

Suponha que o roteiro da abertura de um módulo dissesse:

> **Nome:** `isSubset`.

Uma resposta completa seria:

> - [x] discordo
>
> - **Campo:** Nome.
> - **Como deveria ser:** `isSubsetOf`.
> - **Função da biblioteca padrão que mostra isso:** em JavaScript, o método que
>   compara um conjunto com outro termina em preposição: `Set.prototype.isSubsetOf`,
>   `Set.prototype.isSupersetOf`, `Set.prototype.isDisjointFrom`.
