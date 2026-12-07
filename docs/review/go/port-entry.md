# Entrada do port: Go

Nesta etapa você roda os testes do port, para saber que o seu ambiente funciona
antes de revisar qualquer função. É também a única etapa que usa o README e o
build do port. Como responder e enviar está em
["Como enviar"](../README.pt-BR.md#como-enviar), no guia do revisor.

## Rodar os testes

Você só precisa da seção "Development" do [README do port](../../../go/README.md),
copiada abaixo. Ler o resto do README é opcional. O port pede Go 1.23 ou mais novo.
Na pasta `go/`, rode:

```bash
go build ./...
go vet ./...
go test ./...
go build -o .iodriver ./internal/iodriver && python3 ../tests/run_io.py go
gofmt -l .
```

A quarta linha roda os testes de entrada e saída em um processo real e precisa de
Python 3. A última não deve imprimir nada. A seção lista ainda `go run ./examples`,
que roda um exemplo e não faz parte desta etapa.

- [ ] funcionou: os cinco comandos terminaram sem erro, e o `gofmt` não imprimiu nada
- [ ] não funcionou

_Se não funcionou: qual comando, e qual erro apareceu. Envie assim mesmo; o autor
resolve antes do primeiro módulo._

**Onde você rodou:** _sistema operacional e versão do Go (`go version`)._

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
