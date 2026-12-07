# Entrada do port: C++

Nesta etapa você roda os testes do port, para saber que o seu ambiente funciona
antes de revisar qualquer função. É também a única etapa que usa o README e o
build do port. Como responder e enviar está em
["Como enviar"](../README.pt-BR.md#como-enviar), no guia do revisor.

## Rodar os testes

Você só precisa da seção "Development" do
[README do port](../../../cplusplus/README.md). Ler o resto do README é opcional. O
port pede Clang 22 ou mais novo com libc++, CMake 4.4 ou mais novo e Ninja; o
[BUILDING.md](../../../cplusplus/BUILDING.md) diz como apontar o build para o seu
compilador. Na pasta `cplusplus/`, rode:

```bash
cmake --preset clang && cmake --build --preset clang
ctest --test-dir build/clang --output-on-failure
MORFO_IO_BUILD=build/clang python3 ../tests/run_io.py cpp
```

A seção do README lista as duas primeiras linhas. A terceira é o que o CI roda a
mais: os testes de entrada e saída em um processo real, que precisam de Python 3. A
seção lista ainda `./build/clang/MorfoClient/MorfoClient`, que roda um exemplo e
não faz parte desta etapa.

- [ ] funcionou: os três comandos terminaram sem erro
- [ ] não funcionou

_Se não funcionou: qual comando, e qual erro apareceu. Envie assim mesmo; o autor
resolve antes do primeiro módulo._

**Onde você rodou:** _sistema operacional, versão do Clang (`clang++ --version`) e
do CMake (`cmake --version`)._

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
