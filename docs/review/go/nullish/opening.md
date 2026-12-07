# Abertura do módulo `nullish`: Go

O módulo faz uma coisa: devolve o primeiro valor que não está ausente. Ele tem duas
funções, que diferem no que conta como ausente.

**O que ler:** no [documento do módulo](../../../modules/nullish.md), que está em
inglês: as seções "Semantics" e "The falsy set" (linhas 18 a 76), os dois itens de
Go em "What each port cannot express" (linhas 79 a 93) e a linha de Go nas duas
tabelas de "Signature parity" (linhas 118 e 135). No código, só a declaração de cada
função (nome, parâmetros, retorno): `go/morfonullish/or_if_nil.go`, linha 21, e
`go/morfonullish/or_if_falsy.go`, linha 24. O corpo fica para a etapa das funções.

Como responder e enviar está em ["Como enviar"](../../README.pt-BR.md#como-enviar), no
guia do revisor.

## Já decidido e ainda em aberto neste módulo

Nenhum item das duas listas (decisões tomadas e perguntas em aberto) trata de
`nullish` em Go.

## 1. As funções deste módulo

Cada função tem sete campos e uma resposta só: "concordo" vale para os sete.

Se você entende que a biblioteca padrão já resolve e a função é desnecessária neste
port, marque "discordo" no campo "Por que existe". Você não muda código por isso: o
autor decide depois, para os dez ports, e a abertura não fica travada.

Nas duas funções deste módulo há o que conferir nesse campo. `cmp.Or`, que existe
desde Go 1.22, faz quase o mesmo que elas, e o documento do módulo não o menciona.
O campo "Por que existe" de cada uma diz em que ela difere de `cmp.Or`.

### `OrIfNil`

**O que faz:** devolve o primeiro ponteiro que não é `nil`. Se todos forem `nil`, ou
se não houver argumento, devolve `nil`.

**Nome:** `OrIfNil`. O `Or` é o de `cmp.Or`, da biblioteca padrão, que também devolve
"o primeiro que serve". O `Nil` é a palavra de Go para a ausência; nas outras
linguagens a função leva a palavra de cada uma (`or_if_none`, `orIfNull`). Para o
formato `OrIf…` não há exemplo na biblioteca padrão.

**Parâmetros:** qualquer número de ponteiros para um mesmo tipo (`vs ...*T`, com `T`
qualquer).

**Retorno:** um dos ponteiros recebidos, ou `nil` (`*T`).

**O que a função altera:** nada.

**Exemplo na biblioteca padrão:** `cmp.Or[T comparable](vals ...T) T` recebe
qualquer número de valores de um tipo e devolve um deles. Nenhuma função da
biblioteca padrão é declarada com `...*T`; `cmp.Or` aceita ponteiros porque `*T` é
comparável. O motivo de serem ponteiros está no documento do módulo: um ponteiro é a
única ausência que uma função genérica de Go consegue testar.

**Por que existe:** o módulo `nullish` existe nos dez ports por escolha do projeto
(`docs/architecture.md`). Ele não passa pela regra de inclusão dos outros módulos,
que só admite uma função em um port quando a biblioteca padrão não resolve, ou
resolve de um jeito que induz a erro. Em Go, `cmp.Or(p, q)` também devolve o
primeiro ponteiro que não é `nil`, porque um ponteiro é comparável e o seu valor
zero é `nil`.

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

### `OrIfFalsy`

**O que faz:** devolve o primeiro argumento que não é o valor zero do seu tipo
(`0`, `""`, `false`, `nil`). Se todos forem zero, devolve o último; sem argumentos,
devolve o valor zero.

**Nome:** `OrIfFalsy`. O `Or` é o de `cmp.Or`. "Falsy" não é palavra de Go: o
documento do módulo explica que o nome é o mesmo nos dez ports porque o conjunto do
que conta como "falsy" é do morfo, e não de cada linguagem.

**Parâmetros:** qualquer número de valores de um mesmo tipo comparável (`vs ...T`,
com `T comparable`).

**Retorno:** um valor do mesmo tipo (`T`).

**O que a função altera:** nada.

**Exemplo na biblioteca padrão:** `cmp.Or[T comparable](vals ...T) T` tem a mesma
assinatura.

**Por que existe:** como `OrIfNil`, por escolha do projeto, e não pela regra de
inclusão. `cmp.Or` faz o mesmo em quase tudo. A diferença é uma só: quando todos os
argumentos são zero, `cmp.Or` devolve o valor zero do tipo e `OrIfFalsy` devolve o
último argumento. As duas respostas só se distinguem em ponto flutuante, que tem
dois zeros (`0.0` e `-0.0`).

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

Nenhuma. O módulo tem duas funções, e o port de Go tem as duas.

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
  edit." Não os edite: mude a chamada de Go em `tests/shared/ops.py` e rode
  `python3 tests/shared/generate.py`, que os reescreve.

## Quem revisou

**Revisado por:** _nome_, _data_

## Decisão do autor

_As decisões estão em cada item acima._

**Aprovado por:** _nome_, _data_
