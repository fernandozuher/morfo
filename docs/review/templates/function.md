# Função `{função}`: {linguagem}

Molde do roteiro de uma função. O que está entre chaves é preenchido antes da
publicação; o que está em itálico é instrução para quem responde.

**Módulo:** `{módulo}` · **Arquivo:** `{caminho do arquivo}`

**O que ler:** o arquivo da função inteiro, os testes citados na parte 4 e, no
documento do módulo, `docs/modules/{módulo}.md`, {as seções e as linhas que tratam
desta função}. As linhas citadas são as do arquivo quando este roteiro foi
publicado.

Como responder e enviar está em "Como enviar", no guia do revisor
(`docs/review/README.md`).

**O que a função faz:** {uma frase.}

**Já decidido ou em aberto sobre esta função:** {os itens das duas listas que tratam
dela, ou "nada". Você não precisa apontá-los nem relatá-los.}

## 1. Comportamento

Uma linha para cada situação que o documento do módulo lista para esta função e que
vale neste port.

| Pergunta | O que o documento diz | Sua resposta |
|---|---|---|
| {a situação, em forma de pergunta} | {a resposta do documento} | _faz, não faz ou não sei_ |

_Se respondeu "não faz": em que caso, e o que a função devolveu em vez disso. A
correção vem neste pull request, com um teste que falha sem ela._

## 2. Complexidade

{Cada letra usada, definida: "**n** é o número de elementos da lista recebida."}

**Tempo:** {por exemplo, O(n).}
Por quê: {em uma ou duas frases, citando as linhas que dão esse custo.}

**Espaço extra:** {por exemplo, O(n), em no máximo duas alocações.}
Por quê: {em uma ou duas frases, citando as linhas.}

{Se o documento do módulo declara outro custo, os dois lado a lado: "o documento
declara X; a leitura do código dá Y". Se não declara nenhum: "custo não declarado no
documento".}

**Sua resposta:**

- [ ] concordo
- [ ] discordo
- [ ] não sei

_Se discorda: qual linha tem um custo diferente do que o roteiro afirma, e por quê._

## 3. Erros

{Um bloco como o que segue para cada forma de a função falhar. Se ela não tem como
falhar: "Esta função não falha.", e a resposta vale para essa afirmação.}

**Quando falha:** {a entrada que a função não pode atender.}

**Como falha:** {o que acontece, citando as linhas.}

**Exemplo na biblioteca padrão:** {a função ou operação da biblioteca padrão que
falha do mesmo jeito.}

**Sua resposta:**

- [ ] concordo
- [ ] discordo
- [ ] não sei

_Se discorda: como a função deveria falhar, e qual função da biblioteca padrão
mostra isso._

## 4. Testes

Cada coisa que as partes 1, 2 e 3 afirmam, e o teste que a verifica.

| O que a função garante | Teste que verifica | Sua resposta |
|---|---|---|
| {a afirmação} | {`NomeDoTeste`, em `arquivo`, ou "sem teste" e o motivo} | _verifica, não verifica ou não sei_ |

_Se respondeu "não verifica": o que o teste deixa passar._

## 5. Escrita

A função está bem escrita, clara e fácil de entender?

- [ ] está boa
- [ ] eu mudaria, e a mudança está neste pull request

_A mudança toca só esta função e não muda o comportamento: os testes do port passam
antes e depois. Se você acha que o comportamento está errado, isso é resposta da
parte 1._

## 6. Observações (opcional)

Qualquer coisa que você notou nesta função e que as perguntas acima não cobrem. Não
pedimos que você procure; deixar em branco é uma resposta completa.

## Quem revisou

**Revisado por:** _nome_, _data_

## Decisão do autor

_Preenchido pelo autor. Para cada item que não é "concordo", "faz", "verifica" ou
"está boa": aceito, ou mantido e o motivo em uma linha. Cada observação é separada
em erro (trava a função até ser corrigida), pergunta (o autor decide depois, para
todos os ports) ou sugestão (aceita ou recusada)._

**Aprovado por:** _nome_, _data_
