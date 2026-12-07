[Comece aqui](start-here.pt-BR.md) · [1 Licença e IA](../CONTRIBUTING.pt-BR.md) · **2 Guia do revisor** · [3 Fork](https://github.com/fernandozuher/morfo/fork) · [4 Seu port](#os-ports) · Consulta: [Decisões](../decisions.pt-BR.md) · [Perguntas em aberto](../open-questions.pt-BR.md)

# Guia do revisor

Este guia explica como funciona a revisão de um port: as etapas, as respostas que
você pode dar, como enviar e quem aprova. Os detalhes de cada campo estão nos
próprios roteiros.

Este arquivo é a tradução de [README.md](README.md), que está em inglês. Se os dois
divergirem, vale o texto em inglês.

## Onde você trabalha

O repositório do morfo tem os dez ports, e você trabalha em um fork dele. Você edita
os roteiros do seu port e, quando corrige algo, o código do port.

Antes do fork, aceite o convite do autor para o repositório: ele chega por e-mail e
aparece no GitHub. O morfo é público para leitura, mas só quem foi convidado abre
issues e pull requests.

As funções de um port são agrupadas em **módulos**, como `nullish`, `strings` e
`math`. O que cada função deve fazer está em `docs/modules/`, um documento por
módulo, em inglês, como o código.

## O caminho

```
port
├─ entrada do port
└─ para cada módulo, um de cada vez
    ├─ abertura do módulo
    ├─ funções, uma por vez
    └─ fechamento do módulo
```

Cada etapa é um arquivo que você responde, chamado **roteiro de revisão**, e termina
com a aprovação do autor. As funções de um módulo só começam depois que a abertura
dele for aprovada, para ninguém revisar o corpo de uma função cujo nome ou
assinatura ainda pode mudar.

| Etapa | O que você lê do código | O que você faz |
|---|---|---|
| Entrada do port | A seção do README do port que diz como rodar os testes. | Roda os testes. |
| Abertura do módulo | Só a declaração de cada função. O corpo, não. | Confere nome, parâmetros e retorno de cada função. |
| Função | O arquivo da função e os testes que o roteiro cita. | Confere o comportamento, o custo, os erros e os testes. |
| Fechamento do módulo | Nenhum código; só os roteiros já respondidos. | Responde uma pergunta, e o módulo está encerrado. |

Espere a aprovação de uma etapa antes de começar a próxima. O port está revisado
quando todos os módulos estão encerrados. Não há uma revisão final do port inteiro.

## Os ports

Cada port em revisão tem a sua página, com a ordem dos módulos e o estado de cada
etapa:

- [C++](cplusplus/README.md)
- [Go](go/README.md)
- [JavaScript](javascript/README.md)
- [TypeScript](typescript/README.md), revisado depois do de JavaScript, só no que
  ele tem de diferente

Os outros ports ganham a sua página quando a revisão deles for preparada.

## O roteiro de revisão

O roteiro já vem preenchido. Para uma função, por exemplo, ele diz o que ela
garante, quanto custa e por quê, como falha e qual teste verifica cada coisa,
apontando as linhas do código. Você não procura: você confere.

Os roteiros do seu port ficam em `docs/review/<linguagem>/`, com uma pasta por
módulo. O autor publica primeiro o roteiro da abertura de um módulo e, depois de
aprová-la, os das funções. Os moldes em branco estão em [templates/](templates/);
você não precisa lê-los.

## As respostas

Cada parte do roteiro traz as respostas possíveis. A mais comum é uma de três:

- **concordo**;
- **discordo**;
- **não sei**. É uma resposta válida, melhor do que um "concordo" por educação.

Um "discordo" só vale se vier com a justificativa que o roteiro pede. A página do
seu port traz um exemplo completo. Sem a justificativa, ele volta para você
completar.

As partes marcadas "(opcional)" podem ficar em branco, e isso é uma resposta
completa. Não pedimos que você procure o que pôr nelas.

## Como enviar

- **Um pull request por roteiro**, do seu fork para o `main` do morfo, cada um em um
  branch próprio. Você responde editando o próprio arquivo: marca as caixas,
  preenche a coluna "Sua resposta" das tabelas e põe o seu nome e a data no fim.
- **As mensagens dos commits e o título do pull request são em inglês.** Por
  exemplo: `docs(review): go, port entry answered`. As respostas do roteiro são em
  português. Na descrição, diga se você usou IA.
- **Cada commit leva o seu e-mail real.** Confira com `git config user.email`. O CI
  recusa um commit cujo e-mail de autor termina em `noreply.github.com`. Esse
  e-mail fica público no histórico do morfo.
- **Correções e mudanças vão no mesmo pull request** do roteiro em que apareceram: a
  correção de um erro, com um teste que falha sem ela; a reescrita de uma função,
  sem mudar o comportamento; e a troca de nome que o autor aceitou na abertura. O
  roteiro diz como fazer cada uma.
- **Depois do merge, atualize o seu fork** e só então comece o próximo roteiro.

## O que o autor faz

O autor lê o pull request e comenta no código, pelo GitHub. Seguem perguntas e
respostas até a aprovação. Para cada resposta sua que não confirma o roteiro, ele
escreve a decisão no próprio roteiro:

- **aceito**: algo muda, no código ou no documento do módulo;
- **mantido**: fica como está, com o motivo em uma linha.

Cada observação sua ele classifica como erro (trava a função até ser corrigido),
pergunta (decidida depois, para os dez ports) ou sugestão.

O merge do pull request é a aprovação, e só o autor aprova: o GitHub não deixa um
pull request entrar no `main` sem a aprovação dele. Cada roteiro passa por três
estados:

| Estado | O que significa |
|---|---|
| **Não revisado** | O roteiro está sem respostas. |
| **Revisado** | Você abriu o pull request, com as respostas, o seu nome e a data. |
| **Aprovado** | O autor fez o merge. É o fim. |

Um port sem revisor de fora é revisado pelo próprio autor. Como quem escreve não é
quem aprova, os roteiros desse port param em **revisado pelo autor**.

O CI roda em cada pull request, e o autor só aprova com ele verde. Os seus commits
entram no morfo como você os fez, com o seu nome e o seu e-mail.

## O que fica fora

- **A formatação.** O CI confere nos ports que têm formatador; em C e C++ ela é
  feita à mão, por decisão do autor.
- **O que já foi decidido.** A página do seu port e a abertura de cada módulo citam
  as decisões que o autor já tomou e que valem ali. Elas não são reabertas. A lista
  completa está em [decisions.pt-BR.md](../decisions.pt-BR.md).
- **O que uma função deveria fazer.** Se o documento do módulo não diz nada sobre
  um caso, ou você discorda dele, escreva nas observações do roteiro da função. O autor decide
  depois, para os dez ports de uma vez, e isso não trava a função. A abertura de
  cada módulo cita as perguntas já conhecidas que valem para ele; não é preciso
  relatá-las de novo. A lista completa está em
  [open-questions.pt-BR.md](../open-questions.pt-BR.md).
- **O resto do port.** O README e o build são usados uma vez, na entrada. Exemplos,
  configuração e comentários gerais não entram nesta revisão.
