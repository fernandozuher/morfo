[Comece aqui](review/start-here.pt-BR.md) · [1 Licença e IA](CONTRIBUTING.pt-BR.md) · [2 Guia do revisor](review/README.pt-BR.md) · [3 Fork](https://github.com/fernandozuher/morfo/fork) · [4 Seu port](review/README.pt-BR.md#os-ports) · Consulta: **Decisões** · [Perguntas em aberto](open-questions.pt-BR.md)

# Decisões tomadas

Ao ler o código do morfo, você vai encontrar escolhas que dão vontade de questionar.
Por exemplo: o projeto não tem um `.clang-format`, e o código de C e de C++ é
formatado à mão. Várias escolhas como essa já foram questionadas em uma revisão
anterior, feita por IA e já encerrada, e o autor decidiu sobre cada uma. Este
documento lista essas decisões e o motivo de cada uma.

Você não precisa ler a lista inteira. A página do seu port cita as decisões que
valem para o port todo, e o roteiro da abertura de cada módulo cita as que valem
para ele. Se você estranhar no código uma escolha que está aqui, não precisa
apontá-la: uma decisão tomada não é reaberta na primeira revisão.

Cada item traz, em negrito, a decisão; depois, o que chama a atenção nela e o motivo
de ter ficado assim. Um item que começa com **Agora não** marca uma mudança que o
autor concorda que poderia ser feita, mas adiou. Ela também fica fora da primeira
revisão.

Este arquivo é a tradução de [decisions.md](decisions.md), que está em inglês. Se os
dois divergirem, vale o texto em inglês.

## Em mais de um port

- **O código de C e de C++ é formatado à mão.** Quem abre o projeto pode sentir falta
  de um `.clang-format`, já que em outros ports o CI confere a formatação. Ele não
  existe de propósito: o clang-format não consegue manter o layout das tabelas
  `_Generic` de C, e mudaria mais da metade dos arquivos desse port.
- **Os comentários acima das funções continuam longos, em C++, C# e Rust.**
  Eles são longos, muitas vezes maiores que o código que acompanham, e repetem parte
  do que está em `docs/modules/`. A sugestão de reduzi-los a poucas linhas e um link
  já foi feita. O autor preferiu que o contrato da função e o motivo dele fiquem ao
  lado do código.

## C

- **As funções de C não aceitam tipos `unsigned`, com exceção de
  `morfo_saturating_add` e `morfo_saturating_sub`.** Quem escreve C guarda tamanhos e
  hashes em `size_t` e `uint64_t`, e pode sentir falta de `morfo_sum` ou `morfo_max`
  para esses tipos. O port trabalha com um conjunto fechado de tipos (`int`, `long`,
  `long long`, `double` e `float`), e o README de C diz isso uma vez: um `size_t` é
  convertido na chamada.
- **`morfo_sign` aceita `char`.** Onde `char` não tem sinal (Linux em ARM), um `char`
  acima de 127 é positivo e o sinal dele é 1; onde tem (x86, macOS), o mesmo byte é
  negativo e o sinal é -1. A sugestão de tirar a variante de `char` já foi feita. Ela
  fica, e `sign.h` e o README dizem o que a função responde em cada caso.
- **Nem toda função de C aceita `char`.** `morfo_count` e `morfo_partition` aceitam,
  por exemplo, e `morfo_sort` e `morfo_unique` não, o que pode parecer falta de
  regra. A lista fica como está, e o README diz quais funções recebem texto.
- **A biblioteca de C não tem regras de instalação.** Não há `install()` no CMake nem
  suporte a `find_package`, então ela não pode ser instalada no sistema. O uso
  previsto é incluir a pasta no próprio projeto com `add_subdirectory`, e o README
  diz isso.
- **Agora não: um único estilo de macro.** Alguns arquivos repetem o mesmo corpo de
  função uma vez por tipo, e outros usam uma macro que gera os corpos. O autor
  concorda que um estilo só seria melhor, e adiou a mudança.
- **Agora não: uma única macro de laço em `reduce_many.h`.** O arquivo tem sete
  macros com o mesmo laço, que só diferem no número de operações. O autor concorda
  que uma macro só bastaria, e adiou a mudança.

## C++

- **`int n = morfo::read();` fica.** A chamada não diz o tipo que vai ler: quem diz é
  a declaração da variável. Isso funciona porque `read()` devolve um objeto
  intermediário, um proxy, que se converte para o tipo pedido, e pode surpreender
  quem lê. O autor manteve a forma, e `docs/modules/io-input.md` descreve o proxy.
- **`lcm` usa `__builtin_mul_overflow`, e não `ckd_mul`.** A primeira é uma extensão
  do GCC e do Clang, e C++26 tem `ckd_mul` para o mesmo fim, então a troca parece
  natural. Mas o `ckd_mul` da libstdc++ não é `constexpr`, e `lcm` é: com a troca,
  `lcm` deixaria de funcionar em tempo de compilação no GCC.
- **`line_view` continua copiável.** Para isso ela guarda o seu stream em um
  `std::shared_ptr`, o que custa uma alocação; uma visão que só pudesse ser movida
  guardaria o stream como membro, sem alocar. O autor manteve a cópia: uma cópia da
  visão continua a leitura de onde a original está.
- **Os arquivos de módulo têm a extensão `.ixx`.** É a extensão do MSVC, que este
  port não usa; o Clang e o GCC documentam `.cppm`. A extensão fica, e o README diz
  que ela é só um nome: o CMake compila os arquivos que o projeto lista, com
  qualquer extensão.

## C#

- **Agora não: matemática genérica.** `Gcd`, `Lcm`, `BitWidth` e o par de saturação
  são escritos uma vez por tipo, então uma sequência de `uint` ou de `BigInteger`
  não tem `Gcd`. Com `IBinaryInteger<T>`, uma função só serviria a todos os tipos
  inteiros. O autor concorda, e adiou a mudança.
- **Agora não: uma única forma para a superfície pública.** Hoje ela tem quatro: uma
  classe de extensão por função, uma classe estática com fábrica (`Counter.Of`), uma
  classe estática cujos métodos repetem o nome dela (`Saturating.SaturatingAdd`) e
  uma classe por módulo (`Coalesce`, `Reader`, `Writer`). O autor concorda que uma
  forma só seria melhor, e adiou a mudança.

## Go

- **O erro do flush em `Println` e `PrintlnSeq` é descartado.** As duas funções
  terminam com `defer w.Flush()` sem olhar o erro, então uma escrita em um disco
  cheio falha em silêncio; o port de Rust entra em pânico no mesmo caso. O autor
  manteve assim, como quase todo código faz com o erro que `fmt.Println` devolve, e
  `docs/modules/io-output.md` diz o que uma escrita que falha faz em cada port.
- **`isFloat` testa `one/2 != 0`, em vez de usar `reflect`.** A função descobre se o
  tipo é de ponto flutuante dividindo 1 por 2: em um tipo inteiro o resultado é 0, e
  em um de ponto flutuante é 0,5. Parece um truque, já que `reflect` diria o mesmo de
  forma direta. Mas o compilador reduz a divisão a uma constante para cada tipo, e
  com `reflect` um `Sum` de inteiros fica mais lento.

## Java

- **Não há `readInt()`, `readLong()`, `readDouble()` nem `readString()`.** Quem
  conhece `java.util.Scanner` espera esses nomes. No morfo, ler um token é sempre
  `read(parser)`, como em `read(Integer::parseInt)`. Uma consequência é que
  `System.out.println(Reader.read(Integer::parseInt))` não compila, e o README diz
  que uma leitura é atribuída a uma variável antes de ser impressa.
- **Não há `readInts(n)`, `readLongs(n)` nem `readDoubles(n)`.** Uma linha pode ser
  lida para um `int[]`, com `readLnInts()`, mas `n` tokens são lidos só para uma
  `List<Integer>`, e por isso a sugestão dessas três funções já foi feita. O autor
  manteve `read(n, parser)` como a única forma de ler uma quantidade de tokens.
- **Agora não: uma classe por módulo.** Hoje a superfície pública tem três formas:
  uma classe por função com um método do mesmo nome (`OrIfFalsy.orIfFalsy`), uma
  classe por função com `of` (`Counter.of`, `Gcd.ofInts`) e uma classe por módulo
  (`Sequences`, `Search`, `Sets`). O autor concorda que uma classe final por módulo
  seria melhor, e adiou a mudança.

## JavaScript e TypeScript

- **Os nomes de arquivo são em `snake_case`.** `lower_bound.js` exporta `lowerBound`,
  e o costume em JavaScript é `kebab-case` ou o próprio nome exportado. Os
  arquivos seguem os nomes das operações nos documentos dos módulos, que são os
  mesmos nos dez ports.
- **O `reduceMany` de TypeScript tem uma sobrecarga por aridade.** São oito, e uma
  única assinatura variádica seria mais curta. Ela não serve aqui: as operações e os
  valores iniciais vêm intercalados nos argumentos, e uma assinatura variádica não
  consegue tipar isso.

## Python

- **`readln` só aceita quatro contêineres: `list`, `tuple`, `set` e `frozenset`.**
  Pode parecer uma restrição sem necessidade, já que `readln(int, deque)` lança
  `TypeError`. O conjunto fica fechado: cada contêiner tem a sua sobrecarga de tipo,
  e um teste garante a recusa dos outros.
- **As seis funções mais antigas aceitam parâmetros pelo nome.** `read(int, n=3)`
  funciona, enquanto as funções mais novas só aceitam parâmetros por posição, e são
  dois estilos no mesmo pacote. As seis ficam como estão, porque há testes que
  garantem as chamadas pelo nome.

## Ruby

- **`zip_longest` recebe `fill` como terceiro argumento posicional.** Com isso,
  `Morfo.zip_longest(a, b, c)` não junta três listas, como em Python: usa `c` como
  preenchimento. Um argumento nomeado, `fill:`, evitaria a confusão. O autor manteve
  a posição, porque todo port que tem a função recebe `fill` como terceiro
  argumento.

## Rust

- **`or_if_none` e `or_if_falsy` recebem slices.** As outras funções do crate recebem
  um `IntoIterator` por valor, então estas duas destoam. `docs/modules/nullish.md`
  diz o motivo: o slice faz o papel da lista de argumentos, que Rust não tem sintaxe
  para receber em quantidade variável.
- **O expoente de `mod_pow` tem o tipo da base.** Com isso, uma base `u8` não pode
  ser elevada a mais de 255, enquanto o `pow` da biblioteca padrão recebe um `u32`
  seja qual for a base. A função recebe a base, o expoente e o módulo no mesmo tipo,
  e o autor manteve assim.
- **`distinct` chama `contains` e depois `insert`.** Isso calcula o hash de cada
  valor mantido duas vezes. A alternativa, chamar só `insert` com uma cópia do valor,
  custaria uma cópia por valor repetido. O comentário ao lado do laço diz isso.
