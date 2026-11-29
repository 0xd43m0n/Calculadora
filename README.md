# Calculadora em C com GTK

![CI](https://github.com/handyman0/Calculadora/actions/workflows/ci.yml/badge.svg)

Calculadora simples em C com interface gráfica GTK 3. A lógica de cálculo fica
isolada da interface (`src/calc_core.c`) e é coberta por testes automatizados.

## Funcionalidades

- Soma, subtração, multiplicação e divisão **com precedência** (`2+3x4 = 14`)
- Decimais e números negativos (`-5x-2 = 10`)
- **Reaproveita o resultado**: depois de `=`, um operador continua a conta com
  o resultado (precisão total, sem arredondar o que está na tela); um dígito começa conta nova
- `=` repetido repete a última operação (`2+3==` → 8)
- `±` troca o sinal, `%` divide por 100, `⌫` apaga o último dígito, `C` limpa tudo
- Divisão por zero e overflow mostram `Erro` até apertar `C`
- Suporte a teclado (dígitos, `+ - * /`, `%`, `Enter`, `Backspace`, `Esc`)

## Estrutura

```
src/calc_core.[ch]   lógica da calculadora (sem dependência de GTK)
src/main.c           interface GTK
tests/test_calc.c    testes da lógica
Makefile             build e testes
```

## Pré-requisitos

- `gcc`, `make`, `pkg-config`
- GTK 3 (Debian/Ubuntu: `sudo apt install libgtk-3-dev`)

## Como usar

```bash
git clone https://github.com/handyman0/Calculadora.git
cd Calculadora
make          # compila
./calc        # executa
make test     # roda os testes (com AddressSanitizer/UBSan)
```

## Testes

`make test` roda ~2,7 milhões de verificações: casos fixos, 300 mil expressões
aleatórias comparadas com um avaliador de referência independente, 100 mil
sequências que reaproveitam o resultado, casos extremos (overflow, 100 mil
operações seguidas, `=` repetido) e fuzz de teclas aleatórias.

## Contribuições

Contribuições são bem-vindas! Abra um Pull Request explicando as mudanças.
O CI roda `make test` e `make calc` a cada push.

## Licença

MIT — veja [LICENSE](LICENSE).
