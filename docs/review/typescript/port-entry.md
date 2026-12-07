# Entrada do port: TypeScript

Nesta etapa você roda os testes do port, para saber que o seu ambiente funciona
antes de revisar qualquer função. É também a única etapa que usa o README e o
build do port. Como responder e enviar está em
["Como enviar"](../README.pt-BR.md#como-enviar), no guia do revisor.

## Rodar os testes

Você só precisa da seção "Development" do
[README do port](../../../typescript/README.md). Ler o resto do README é opcional.
O port pede Node 26 ou mais novo. Na pasta `typescript/`, rode:

```bash
npm ci
npm run build
npm test
python3 ../tests/run_io.py typescript
npx prettier --check .
```

A seção do README lista a segunda e a terceira linhas. As outras três são o que o CI
roda a mais: a primeira instala as dependências de desenvolvimento (o compilador de
TypeScript entre elas), a quarta roda os testes de entrada e saída em um processo
real e precisa de Python 3, e a última não deve apontar nenhum arquivo. A seção
lista ainda `npm run test:unit`, `npm run format` e `npm run example:basic`, que não
fazem parte desta etapa.

- [ ] funcionou: os cinco comandos terminaram sem erro
- [ ] não funcionou

_Se não funcionou: qual comando, e qual erro apareceu. Envie assim mesmo; o autor
resolve antes do primeiro módulo._

**Onde você rodou:** _sistema operacional e versão do Node (`node --version`)._

**Algo errado ou faltando no README (opcional):** _o que você notou ao segui-lo._

## Licença

O que você escrever nesta revisão fica sob a licença descrita em
[CONTRIBUTING.pt-BR.md](../../CONTRIBUTING.pt-BR.md), que traz também as regras de
uso de IA. Ao enviar um pull request, você concorda com isso.

## Quem revisou

**Revisado por:** _nome_, _data_

## Decisão do autor

_Preenchido pelo autor._

**Aprovado por:** _nome_, _data_
