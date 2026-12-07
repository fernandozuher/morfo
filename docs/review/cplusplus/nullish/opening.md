# Abertura do módulo `nullish`: C++

O módulo faz uma coisa: devolve o primeiro valor que não está ausente. Ele tem duas
funções, que diferem no que conta como ausente.

**O que ler:** no [documento do módulo](../../../modules/nullish.md), que está em
inglês: as seções "Semantics" e "The falsy set" (linhas 18 a 76), a linha de C++ nas
duas tabelas de "Signature parity" (linhas 115 e 132) e as notas "Mixed-type call
sites" (linhas 152 a 163) e "Deduction in C++ follows the first argument only"
(linhas 179 a 185). No código, só a declaração de cada função (nome, parâmetros,
retorno): em `cplusplus/MorfoLibrary/morfo.nullish-or_if_nullptr.ixx`, as quatro
sobrecargas, nas linhas 37 a 39, 56 a 58, 70 a 72 e 87 a 89; em
`cplusplus/MorfoLibrary/morfo.nullish-or_if_falsy.ixx`, as linhas 100 a 103. O corpo
fica para a etapa das funções.

Como responder e enviar está em ["Como enviar"](../../README.pt-BR.md#como-enviar), no
guia do revisor.

## Já decidido e ainda em aberto neste módulo

_Você não precisa apontar nem relatar o que está nesta parte._

**Decisões tomadas:** nenhuma.

**Perguntas em aberto:**

- **`or_if_nullptr(nullptr, p)`, em C++, responde `nullptr`**: um `nullptr` solto em
  primeiro lugar cai na sobrecarga dos não anuláveis (`T` é `std::nullptr_t`, e não
  um tipo de ponteiro), que o devolve, ignorando `p`. O documento lista sobrecargas
  para ponteiros e para `T` não anulável, mas um `nullptr` na frente não é, por
  intenção, nenhum dos dois. A chamada deveria deduzir o tipo de ponteiro pelo
  resto, ou ser rejeitada?
- **`or_if_nullptr(optional<string>, "x")` compila em C++**: devolve a
  `std::string`, mas o comentário do arquivo diz "mixing an optional<std::string>
  with a string literal gives no viable overload". A sobrecarga de dois argumentos
  aceita qualquer reserva conversível para `T`. Qual é o contrato pretendido, o
  comentário ou a conversibilidade?
- **O `or_if_falsy` de C++ trata como truthy um `std::shared_ptr` nulo e um
  `std::unique_ptr` nulo**: nenhum dos dois é um ponteiro da linguagem, então caem
  em "everything else is truthy". O conjunto falsy do documento diz "a nil pointer",
  o que um leitor estenderia a um ponteiro inteligente que guarda nulo. Os ponteiros
  inteligentes deveriam ser julgados?
- **O `or_if_falsy` de C++ só olha strings de `char`**: `L""` e um `const wchar_t*`
  vazio são truthy, assim como `u8""`/`u""`/`U""`, porque só arrays e ponteiros de
  `char` passam pelo teste de string, enquanto `std::wstring` é julgada vazia pela
  variante de range. O documento diz que a string vazia é falsy. A família larga e a
  Unicode ficam fora do `or_if_falsy` de C++?
- **O `or_if_falsy` de C++ lê além do fim de um array de `char` sem terminador**:
  `char buf[3]{'a','b','c'}; or_if_falsy(buf, "x")` executa `std::string_view{buf}`,
  um `strlen` sem limite, onde testar `buf[0]` bastaria. Um array de `char` sem
  terminador é um valor que a função deveria aceitar?
- **A restrição do `or_if_falsy` de C++ admite chamadas que falham dentro do
  corpo**: `or_if_falsy(char_ptr, "x")` passa pela restrição (`decay_t<char[2]>` é
  `char*`, perdendo o `const` do elemento do array) e depois falha com um erro duro
  em `static_cast<char*>(const char[2])`, em vez de falhar por não haver sobrecarga
  viável. Vale apertar para `decay_t<const Rest>`?

## 1. As funções deste módulo

Cada função tem sete campos e uma resposta só: "concordo" vale para os sete.

Se você entende que a biblioteca padrão já resolve e a função é desnecessária neste
port, marque "discordo" no campo "Por que existe". Você não muda código por isso: o
autor decide depois, para os dez ports, e a abertura não fica travada.

### `or_if_nullptr`

**O que faz:** devolve o primeiro argumento que não é nulo: um ponteiro diferente de
`nullptr`, ou um `std::optional` que tem valor. Se todos forem nulos, devolve o
último.

**Nome:** `or_if_nullptr`. `nullptr` é a palavra de C++ para o ponteiro nulo; nas
outras linguagens a função leva a palavra de cada uma (`OrIfNil`, `or_if_none`). A
função aceita também `std::optional`, cuja ausência a linguagem chama de `nullopt`.
O `or` é o de `std::optional::value_or` e `std::optional::or_else`. Para o formato
`or_if_…` não há exemplo na biblioteca padrão.

**Parâmetros:** dois argumentos ou mais, em quatro sobrecargas: ponteiros de um
mesmo tipo; um `std::optional<T>` e uma reserva, que é outro `std::optional` ou um
valor conversível para `T`; três argumentos ou mais que começam por dois
`std::optional<T>`; e valores de um tipo que não pode ser nulo.

**Retorno:** depende da sobrecarga. Com ponteiros, um dos ponteiros (`T`). Com
`std::optional`, um `std::optional<T>` se o último argumento também é um, e um `T`
se o último é um valor simples. Com um tipo que não pode ser nulo, o primeiro
argumento.

**O que a função altera:** nada.

**Exemplo na biblioteca padrão:** `std::optional<T>::value_or(U&& default_value)`
devolve o valor guardado ou a reserva, convertida para `T`. Ele cobre um `optional`
e uma reserva; a biblioteca padrão não tem uma função que receba vários argumentos
e devolva o primeiro que não é nulo.

**Por que existe:** o módulo `nullish` existe nos dez ports por escolha do projeto
(`docs/architecture.md`). Ele não passa pela regra de inclusão dos outros módulos,
que só admite uma função em um port quando a biblioteca padrão não resolve, ou
resolve de um jeito que induz a erro. Em C++, dois casos já têm forma própria:
`opt.value_or(x)` para um `optional` e uma reserva, e `p ? p : q` para dois
ponteiros. A função junta os dois e aceita mais de dois argumentos.

**Sua resposta:**

- [ ] concordo
- [ ] discordo
- [ ] não sei

_Se marcou "discordo" ou "não sei", diga o campo (pode ser mais de um). Para um
"discordo", diga também como deveria ser e a função da biblioteca padrão que mostra
isso._

- **Campo:**
- **Como deveria ser:**
- **Função da biblioteca padrão que mostra isso** (ou o motivo, se não houver)**:**

**Decisão do autor:** _aceito, ou mantido e o motivo em uma linha._

### `or_if_falsy`

**O que faz:** devolve o primeiro argumento que não é falsy pela tabela do morfo:
`false`, zero de qualquer tipo numérico (`'\0'` incluído), um ponteiro nulo, um
`std::optional` vazio, uma string vazia e um contêiner vazio. Se todos forem falsy,
devolve o último.

**Nome:** `or_if_falsy`. "Falsy" não é palavra de C++: o documento do módulo explica
que o nome é o mesmo nos dez ports porque o conjunto do que conta como falsy é do
morfo, e não de cada linguagem.

**Parâmetros:** dois argumentos ou mais. Só o primeiro define o tipo do resultado;
os outros podem ter outro tipo, desde que convertam para ele. É o que deixa
`or_if_falsy(nome, "Anonymous")` compilar com um `std::string` e um literal.

**Retorno:** um valor do tipo do primeiro argumento, sem referência
(`std::decay_t<const T>`): `std::string` para um `std::string`, `const char*` para
um literal.

**O que a função altera:** nada.

**Exemplo na biblioteca padrão:** `std::optional<T>::value_or(U&& default_value)`
segue a mesma regra de tipos: o resultado tem o tipo do primeiro, e a reserva é
convertida para ele. A biblioteca padrão não tem uma função que faça isso com
vários argumentos.

**Por que existe:** como `or_if_nullptr`, por escolha do projeto, e não pela regra
de inclusão. Em C++, `a ? a : b` só serve para o que converte para `bool`, e um
`std::string` e um contêiner não convertem. Não há na linguagem nem na biblioteca
padrão uma forma que trate zero, string vazia e contêiner vazio como ausência.

**Sua resposta:**

- [ ] concordo
- [ ] discordo
- [ ] não sei

_Se marcou "discordo" ou "não sei", diga o campo (pode ser mais de um). Para um
"discordo", diga também como deveria ser e a função da biblioteca padrão que mostra
isso._

- **Campo:**
- **Como deveria ser:**
- **Função da biblioteca padrão que mostra isso** (ou o motivo, se não houver)**:**

**Decisão do autor:** _aceito, ou mantido e o motivo em uma linha._

## 2. Funções omitidas neste port

Nenhuma. O módulo tem duas funções, e o port de C++ tem as duas.

## 3. Funções de que você sentiu falta (opcional)

Pode ficar em branco. Uma sugestão não é respondida nesta revisão: fica registrada
aqui, e o autor decide depois.

- **Função sugerida:**
- **O que faz:**
- **Por que a biblioteca padrão não resolve:**

## Quando um "discordo" é aceito

Se o autor aceita um "discordo" seu de nome ou de assinatura, é você quem faz a
mudança, neste mesmo pull request, antes de a abertura ser aprovada. A troca afeta
mais de um lugar:

- o código da função e os testes do próprio port;
- o README do port e todas as ocorrências do nome em `docs/modules/nullish.md` e em
  `docs/architecture.md`;
- os testes gerados, que começam com "Generated by tests/shared/generate.py. Do not
  edit." Não os edite: mude a chamada de C++ em `tests/shared/ops.py` e rode
  `python3 tests/shared/generate.py`, que os reescreve.

## Quem revisou

**Revisado por:** _nome_, _data_

## Decisão do autor

_As decisões estão em cada item acima._

**Aprovado por:** _nome_, _data_
