# Abertura do módulo `nullish`: TypeScript

O módulo faz uma coisa: devolve o primeiro valor que não está ausente. Ele tem duas
funções, que diferem no que conta como ausente. As duas fazem o mesmo que as do port
de JavaScript; o que esta abertura acrescenta são os tipos.

**O que ler:** no [documento do módulo](../../../modules/nullish.md), que está em
inglês: as seções "Semantics" e "The falsy set" (linhas 18 a 76), a linha de
TypeScript nas duas tabelas de "Signature parity" (linhas 124 e 141) e a nota
"Mixed-type call sites" (linhas 152 a 163), que explica o tipo dos parâmetros. No
código, só a declaração de cada função (nome, parâmetros, retorno):
`typescript/src/or_if_nullish.ts`, linhas 15 a 17, e
`typescript/src/or_if_falsy.ts`, linhas 46 a 48. O corpo fica para a etapa das
funções.

Como responder e enviar está em ["Como enviar"](../../README.pt-BR.md#como-enviar), no
guia do revisor.

## Já decidido e ainda em aberto neste módulo

_Você não precisa apontar nem relatar o que está nesta parte._

**Decisões tomadas:** nenhuma.

**Perguntas em aberto:**

- **`orIfFalsy` e o que é um contêiner vazio.** `nullish.md`: "any list, array, map,
  set or other container with no elements" é falsy, e um contêiner com elementos é
  truthy. `orIfFalsy(new Uint8Array(0), 'f')` responde o typed array vazio (truthy;
  um `ArrayBuffer` vazio também), enquanto um objeto simples que só tem uma chave
  Symbol ou uma propriedade não enumerável (`orIfFalsy({[Symbol('a')]: 1}, 'f')`)
  responde `'f'` (falsy), embora tenha conteúdo. Um `Map` vazio vindo de outro realm
  também é truthy, já que `instanceof` falha entre realms. Quais desses contam?
  (Nenhum é garantido por teste.)
- **`orIfFalsy()` e `orIfNullish()`, em TS, têm tipo `never` sem argumentos.**
  `T[number]` de `[]` é `never`, enquanto `nullish.md` promete "the language's empty
  answer" e a resposta em tempo de execução é `undefined`. A chamada vazia deveria
  ter tipo `undefined`, ou ser recusada?

## 1. As funções deste módulo

Cada função tem sete campos e uma resposta só: "concordo" vale para os sete.

Se você entende que a biblioteca padrão já resolve e a função é desnecessária neste
port, marque "discordo" no campo "Por que existe". Você não muda código por isso: o
autor decide depois, para os dez ports, e a abertura não fica travada.

Nas duas funções deste módulo há o que conferir nesse campo. Os operadores `??` e
`||` da linguagem fazem quase o mesmo que elas, e o campo "Por que existe" de cada
uma diz em que ela difere do operador.

### `orIfNullish`

**O que faz:** devolve o primeiro argumento que não é `null` nem `undefined`. Se
todos forem, devolve o último; sem argumentos, devolve `undefined`.

**Nome:** `orIfNullish`, como em JavaScript. "Nullish" é a palavra da linguagem para
o par `null` e `undefined`, a mesma do operador `??` (*nullish coalescing*). Para o
formato `orIf…` não há exemplo na biblioteca padrão.

**Parâmetros:** qualquer número de valores, cada um com o seu tipo (`...values: T`,
com `T extends readonly unknown[]`). `T` é uma tupla, e não um array de um tipo só,
para que a chamada aceite argumentos de tipos diferentes.

**Retorno:** a união dos tipos dos argumentos (`T[number]`).

**O que a função altera:** nada.

**Exemplo na biblioteca padrão:** `Math.max(...values: number[])` recebe qualquer
número de argumentos, todos de um tipo. Para argumentos de tipos diferentes, a
biblioteca padrão usa a mesma tupla genérica em
`Promise.all<T extends readonly unknown[] | []>(values: T)`.

**Por que existe:** o módulo `nullish` existe nos dez ports por escolha do projeto
(`docs/architecture.md`). Ele não passa pela regra de inclusão dos outros módulos,
que só admite uma função em um port quando a biblioteca padrão não resolve, ou
resolve de um jeito que induz a erro. Em TypeScript, `a ?? b ?? c` dá a mesma
resposta que `orIfNullish(a, b, c)`. A diferença é uma só: o operador só avalia `b`
se `a` for nulo, e a função recebe todos os argumentos já avaliados.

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

### `orIfFalsy`

**O que faz:** devolve o primeiro argumento que não é falsy pela tabela do morfo:
`false`, `null`, `undefined`, zero (`0`, `-0`, `0n`), `""` e um contêiner vazio
(array, `Map`, `Set` ou objeto simples sem chaves). Se todos forem falsy, devolve o
último; sem argumentos, devolve `undefined`.

**Nome:** `orIfFalsy`, como em JavaScript. O conjunto do que é falsy aqui é o do
morfo, e não o do operador `||`. O documento do módulo explica que por isso o nome
é o mesmo nos dez ports.

**Parâmetros:** qualquer número de valores, cada um com o seu tipo (`...values: T`,
com `T extends readonly unknown[]`), como em `orIfNullish`.

**Retorno:** a união dos tipos dos argumentos (`T[number]`).

**O que a função altera:** nada.

**Exemplo na biblioteca padrão:** os mesmos de `orIfNullish`: `Math.max` para a
forma de receber vários argumentos, e `Promise.all` para a tupla genérica.

**Por que existe:** como `orIfNullish`, por escolha do projeto, e não pela regra de
inclusão. O operador `||` difere em dois pontos. Para ele, um array, um `Map`, um
`Set` e um objeto vazios são truthy, e para `orIfFalsy` são falsy. Para ele, `NaN` é
falsy, e para `orIfFalsy` é truthy. Além disso, como `??`, o operador não avalia o
que vem depois do primeiro valor aceito.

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

Nenhuma. O módulo tem duas funções, e o port de TypeScript tem as duas.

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
  edit." Não os edite: mude a chamada de TypeScript em `tests/shared/ops.py` e rode
  `python3 tests/shared/generate.py`, que os reescreve;
- o port de JavaScript, se a troca for de nome: as duas funções têm o mesmo nome
  nos dois ports.

## Quem revisou

**Revisado por:** _nome_, _data_

## Decisão do autor

_As decisões estão em cada item acima._

**Aprovado por:** _nome_, _data_
