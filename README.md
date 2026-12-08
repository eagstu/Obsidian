# Obsidian

Linguagem de programacao rapida e enxuta, com core escrito em C e CLI em Rust.

## Estado

**0.1.0-beta** — interpretador tree-walking completo, 20 funcoes nativas, REPL, CLI Rust via FFI.

## Instalar

```bash
git clone https://github.com/eagstu/Obsidian
cd Obsidian

make
./obsidian examples/hello.obs
```

Ou via Rust (compila o core C e o CLI junto):

```bash
cargo build --release
./target/release/obsidian examples/fib.obs
```

## Usar

```bash
./obsidian arquivo.obs
./obsidian -e 'print("oi\n")'
./obsidian --repl
```

## A linguagem

```text
let x = 10
fn dobro(n) { return n * 2 }

if (x > 5) { print("maior\n") } else { print("menor\n") }

while (x > 0) { x = x - 1 }

for (let i = 0; i < 10; i = i + 1) { print(str(i) + " ") }

let lista = [1, 2, 3]
let mapa = { nome: "EAG", ano: 2026 }
mapa.idade = 5
lista[0] = 99

let dobros = map(lista, fn(n) { return n * 2 })
```

Tipos: `int`, `float`, `str`, `bool`, `nil`, `array`, `map`, `fn`.

## As 20 funcoes da beta

| Funcao | Faz |
| --- | --- |
| `print(v)` | imprime sem quebrar linha |
| `len(v)` | tamanho de str, array ou map |
| `push(arr, v)` | adiciona no fim |
| `pop(arr)` | remove e retorna o ultimo |
| `map(arr, fn)` | transforma cada item |
| `filter(arr, fn)` | filtra por predicado |
| `reduce(arr, fn, ini)` | reduz a um valor |
| `range(a, b, passo)` | gera array de inteiros |
| `keys(m)` | chaves de um map |
| `values(m)` | valores de um map |
| `type(v)` | nome do tipo |
| `str(v)` | converte para string |
| `num(s)` | converte para numero |
| `abs(n)` | valor absoluto |
| `min(...) / max(...)` | minimo e maximo |
| `sum(arr)` | soma do array |
| `sort(arr)` | ordena numeros ou strings |
| `contains(c, v)` | busca em str, array ou map |
| `split(s, sep)` | divide string em array |

## Estrutura

```text
src/obsidian.h   tipos compartilhados
src/lexer.c      lexer
src/parser.c     parser (Pratt)
src/interp.c     interpretador + funcoes nativas
src/main.c       binario C
src/lib.rs       bindings FFI Rust
src/main.rs      CLI Rust
build.rs         integra C via crate cc
.github/         CI (build e testes no GitHub Actions)
```

## Licenca

MIT
