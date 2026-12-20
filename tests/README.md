# Ferro MVP 1 - Guia de Testes

## Como testar rapidamente

### Opção 1: Testar um único arquivo
```bat
cd C:\codagem\ias\compilador\MinGW\chibicc
fe.bat demo.fe
```

### Opção 2: Rodar toda a suite de testes
```bat
cd C:\codagem\ias\compilador\MinGW\chibicc
test_runner.bat
```

### Opção 3: Compilar manualmente
```bat
cd C:\codagem\ias\compilador\MinGW\chibicc
chibicc_test.exe meu_arquivo.fe -o meu_arquivo.exe
meu_arquivo.exe
echo %ERRORLEVEL%
```

## Arquivos de teste

| Arquivo | Descrição | Exit code esperado |
|---------|-----------|-------------------|
| `demo.fe` | Demo completa (todas as features) | 0 |
| `test_simple.fe` | `return 42` | 42 |
| `test_add.fe` | Aritmética básica | 30 |
| `test_while.fe` | Loop while (soma 0..9) | 45 |
| `test_ifconst.fe` | `if 0:` → else | 2 |
| `test_ifconst2.fe` | `if 1:` → then | 1 |
| `test_cmp.fe` | `x < y` (10 < 20) | 1 |
| `test_cmp2.fe` | `x > y` (10 > 20) falso → else | 2 |
| `test_cmp3.fe` | `x < y` (10 < 20) verdadeiro → then | 1 |
| `test_cmp4.fe` | `x >= y` (10 >= 20) falso → else | 2 |
| `test_const.fe` | `10 > 20` constante falso → else | 2 |
| `test_retcmp.fe` | `return x > y` (falso) | 0 |
| `test_return.fe` | if/elif/else com returns | 2 |
| `test_print.fe` | print com strings, números, True/False | 0 |
| `test_print2.fe` | print com múltiplos args | 0 |
| `test_cport.fe` | cport puts() - chamada de função C | 0 |
| `test_nested.fe` | Recursão (factorial) | 20 |
| `test_pass.fe` | palavra-chave pass | 0 |
| `test_mvp1.fe` | MVP básico x+y | 30 |
| `helloWorld.fe` | Hello World | 0 |

## Como criar seu próprio teste

1. Crie um arquivo `.fe`:
```python
def main():
    x = 10
    y = 20
    print(c"x + y =", x + y)
    return x + y
```

2. Compile e execute:
```bat
fe.bat meu_teste.fe
```

3. O exit code do programa fica em `%ERRORLEVEL%`

## Sintaxe suportada (MVP 1)

```python
# Comentário
cport puts(s)           # Declara função C externa

def minha_funcao(n):    # Função com parâmetro
    if n <= 1:          # if sem parênteses
        return 1
    elif n < 10:
        return 2
    else:
        return 3

def main():             # Função principal
    x = 10              # Variável implícita (primeira atribuição declara)
    y = 20
    z = x + y           # Expressões
    
    print(c"texto", x, y)   # print com múltiplos args, estilo Python
    print(x)                # print com parênteses também funciona
    
    if x > y:           # Operadores: > < >= <= == !=
        pass            # pass = no-op
    
    while x > 0:        # Loop while
        x = x - 1
    
    b = True            # Booleanos
    if b:
        print(c"verdadeiro")
    
    return z            # Return explícito
```
