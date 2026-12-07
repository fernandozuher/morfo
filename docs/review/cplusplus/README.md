[Comece aqui](../start-here.pt-BR.md) · [1 Licença e IA](../../CONTRIBUTING.pt-BR.md) · [2 Guia do revisor](../README.pt-BR.md) · [3 Fork](https://github.com/fernandozuher/morfo/fork) · **4 Seu port** · Consulta: [Decisões](../../decisions.pt-BR.md) · [Perguntas em aberto](../../open-questions.pt-BR.md)

# Revisão do port de C++

Esta é a página do port: a ordem das etapas, o estado de cada uma e um exemplo de
resposta em C++. Comece pela linha 0 da tabela e siga a ordem. O autor mantém a
coluna "Estado" atualizada.

Em C++, cada módulo do morfo é um módulo da linguagem, e `import morfo;` traz todos:
`nullish`, por exemplo, é `morfo.nullish`, nos arquivos
`cplusplus/MorfoLibrary/morfo.nullish*.ixx`.

## Quem revisa este port

Este port ainda não tem revisor de fora: o autor responde os roteiros. Como quem
escreve não é quem aprova, os roteiros dele param no estado **revisado pelo autor**,
e não em "aprovado". O port continua aberto a um revisor, que retoma dos mesmos
roteiros.

Três decisões já tomadas valem para o port inteiro:

- **O código de C e de C++ é formatado à mão.** Quem abre o projeto pode sentir falta
  de um `.clang-format`, já que em outros ports o CI confere a formatação. Ele não
  existe de propósito: o clang-format não consegue manter o layout das tabelas
  `_Generic` de C, e mudaria mais da metade dos arquivos desse port.
- **Os comentários acima das funções continuam longos, em C++, C# e Rust.** Eles são
  longos, muitas vezes maiores que o código que acompanham, e repetem parte do que
  está em `docs/modules/`. A sugestão de reduzi-los a poucas linhas e um link já foi
  feita. O autor preferiu que o contrato da função e o motivo dele fiquem ao lado do
  código.
- **Os arquivos de módulo têm a extensão `.ixx`.** É a extensão do MSVC, que este
  port não usa; o Clang e o GCC documentam `.cppm`. A extensão fica, e o README diz
  que ela é só um nome: o CMake compila os arquivos que o projeto lista, com
  qualquer extensão.

As decisões que valem para um módulo, e as perguntas ainda em aberto sobre ele,
estão citadas na abertura desse módulo.

## Ordem e estado

Os módulos vêm do que tem menos funções para o que tem mais. As sobrecargas de uma
mesma função (`read<T>()`, `read(n)`) contam como uma. Estado em branco quer dizer
que o roteiro ainda não foi publicado.

| Ordem | Entrada ou módulo | Funções | Estado |
|---|---|---|---|
| 0 | [Entrada do port](port-entry.md) | | não revisado |
| 1 | `nullish` ([abertura](nullish/opening.md)) | 2 | não revisado |
| 2 | `io-output` | 2 | |
| 3 | `combinatorics` | 2 | |
| 4 | `sets` | 3 | |
| 5 | `io-input` | 4 | |
| 6 | `math` | 5 | |
| 7 | `collections` | 7 | |
| 8 | `strings` | 9 | |

O módulo `search` não existe neste port: a biblioteca padrão já tem
`std::ranges::lower_bound`, `upper_bound`, `binary_search` e `search`.

## Um exemplo de "discordo" em C++

O caso é inventado, só para mostrar a forma: o campo de que se discorda, o que
deveria ser, e a função da biblioteca padrão que mostra isso.

Suponha que o roteiro da abertura de um módulo dissesse:

> **Nome:** `count_when`.

Uma resposta completa seria:

> - [x] discordo
>
> - **Campo:** Nome.
> - **Como deveria ser:** `count_if`.
> - **Função da biblioteca padrão que mostra isso:** em C++, o algoritmo que recebe
>   um predicado termina em `_if`: `std::count_if`, `std::find_if`,
>   `std::remove_if`.
