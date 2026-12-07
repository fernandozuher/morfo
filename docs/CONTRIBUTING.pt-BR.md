[Comece aqui](review/start-here.pt-BR.md) · **1 Licença e IA** · [2 Guia do revisor](review/README.pt-BR.md) · [3 Fork](https://github.com/fernandozuher/morfo/fork) · [4 Seu port](review/README.pt-BR.md#os-ports) · Consulta: [Decisões](decisions.pt-BR.md) · [Perguntas em aberto](open-questions.pt-BR.md)

# Como contribuir com o morfo

O morfo é público, e nenhuma versão dele foi lançada ainda. Qualquer pessoa pode ler
o código. Por enquanto, só abre issues e envia pull requests quem o autor convidou
para revisar um port. Este documento diz qual licença vale para o que você
escrever, como você pode usar IA e o que está aberto para contribuição agora.

Este arquivo é a tradução de [CONTRIBUTING.md](CONTRIBUTING.md), que está em inglês.
Se os dois divergirem, vale o texto em inglês.

## Licença das contribuições

Ao enviar uma mudança, você concorda que ela seja distribuída com o morfo sob a
licença MIT, a que está em [LICENSE](../LICENSE). Você continua sendo o autor da sua
contribuição, e o seu nome fica no commit.

Não há nada para assinar. Ao enviar um pull request, você concorda com isso.

Todo commit leva o e-mail real do seu autor. Um endereço terminado em
`noreply.github.com` não é aceito, e o CI confere isso em cada pull request. O
e-mail fica público no histórico do morfo.

## Uso de IA

O que se pede do revisor:

1. **As respostas de um roteiro de revisão são suas.** O roteiro é o arquivo que
   você responde em cada etapa da revisão. "Concordo", "discordo" e "não sei" são a
   sua leitura, e não a de uma IA. O morfo já passou por uma revisão
   feita por IA; o que esta revisão acrescenta é o julgamento de uma pessoa.
2. **Para escrever uma correção, a IA é permitida**, desde que você tenha lido e
   entendido cada linha e consiga responder às perguntas do autor sobre ela.
3. **Diga no pull request quando você a usou.**

O que o morfo declara sobre si mesmo:

1. O código foi escrito pelo autor com ajuda de IA.
2. Uma revisão por IA foi feita e encerrada. As decisões que o autor tomou a partir
   dela estão em [decisions.pt-BR.md](decisions.pt-BR.md), e não são reabertas.
3. Os roteiros de revisão são preparados com IA e lidos pelo autor antes de serem
   enviados. O que vem preenchido é uma afirmação a conferir, e não um fato: é para
   isso que existe a resposta "discordo".

## O que está aberto agora: a primeira revisão

Nenhuma pessoa aprovou o código ainda. É o que a primeira revisão faz, um port por
vez, um módulo por vez, uma função por vez. Cada etapa é
pequena, tem uma lista fixa de coisas a conferir e termina com a aprovação do autor.

Como ela funciona está no [guia do revisor](review/README.pt-BR.md). Quem chega agora
começa por [review/start-here.md](review/start-here.pt-BR.md).

Os roteiros de revisão, a página de cada port e as respostas a eles estão em
português nesta primeira revisão, porque os primeiros revisores falam português. O
código, os testes, as mensagens de commit e os documentos dos módulos estão em
inglês e continuam assim. Este documento, a página inicial, o guia do revisor e as
duas listas de consulta, as
[decisões](decisions.pt-BR.md) e as [perguntas em aberto](open-questions.pt-BR.md),
existem nos dois idiomas.

## Mudanças depois da primeira revisão

A política para as mudanças posteriores (uma correção em uma função já aprovada, uma
mudança no que uma função faz, uma função nova) será escrita quando a primeira
revisão terminar. Até lá, uma sugestão de função nova ou uma pergunta sobre o que
uma função deveria fazer fica registrada no roteiro respondido, e o autor decide
depois. Ela não trava a revisão. As perguntas já conhecidas estão em
[open-questions.pt-BR.md](open-questions.pt-BR.md).

## Em que esta política se baseia

A política segue o modelo de três projetos com os quais o autor contribui.

- **Go**: o que uma função deveria fazer não se discute dentro de uma revisão de
  código. É uma proposta, decidida à parte.
- **Rust**: uma API é instável até alguém aprová-la conferindo uma lista fixa. Aqui,
  uma função só está pronta quando o roteiro dela foi respondido e aprovado.
- **LLVM e libc++**: quem escreve uma mudança não é quem a aprova; a correção de um
  erro vem com um teste que falha sem ela; uma pessoa responde pelo que uma IA
  ajudou a escrever.
