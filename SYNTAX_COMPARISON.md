# Syntax Comparison: Python vs Ferro (Mini Game)

## Prime Number Finder Game - Side by Side

### Python Version
```python
def is_prime(n: int) -> bool:
    if n < 2:
        return False
    if n == 2:
        return True
    if n % 2 == 0:
        return False
    i = 3
    while i * i <= n:
        if n % i == 0:
            return False
        i += 2
    return True


def find_primes_in_range(start: int, end: int) -> list:
    primes = []
    for n in range(start, end):
        if is_prime(n):
            primes.append(n)
    return primes


def prime_sum(primes: list) -> int:
    total = 0
    for p in primes:
        total += p
    return total
```

### Ferro Version
```ferro
def is_prime(n: int) -> bool:
    if n < 2:
        return False
    if n == 2:
        return True
    if n % 2 == 0:
        return False
    
    i = 3
    while i * i <= n:
        if n % i == 0:
            return False
        i = i + 2
    return True


def find_primes_in_range(start: int, end: int) -> int:
    count = 0
    n = start
    while n < end:
        if is_prime(n):
            count = count + 1
        n = n + 1
    return count


def prime_sum_range(start: int, end: int) -> int:
    total = 0
    n = start
    while n < end:
        if is_prime(n):
            total = total + n
        n = n + 1
    return total
```

---

## Key Syntax Differences

| Feature | Python | Ferro |
|---------|--------|-------|
| **Function definition** | `def name(params) -> type:` | `def name(params) -> type:` |
| **Type annotations** | `n: int`, `-> bool` | `n: int`, `-> bool` |
| **Boolean literals** | `True`, `False` | `True`, `False` |
| **Variable assignment** | `x = 5` | `x = 5` |
| **Increment** | `i += 2` | `i = i + 2` |
| **For loop** | `for n in range(a, b):` | `while n < b: n = n + 1` |
| **List append** | `primes.append(n)` | Manual counter (no dynamic lists) |
| **Return** | `return value` | `return value` |
| **Comments** | `# comment` | `// comment` |
| **Print** | `print(f"...")` | `print("...", var, "...")` |
| **Time measurement** | `time.perf_counter()` | `cport clock(): long` |
| **Module import** | `import time` | `import` not needed for cport |

---

## Benchmark Results

### Test Configuration
- **Task**: Find primes in ranges [1000,3000), [2000,4000), [3000,5000), [4000,6000), [5000,7000)
- **Rounds per iteration**: 5
- **Iterations**: 10
- **Hardware**: Same machine, Windows/MinGW x64

### Results

| Language | Mean Time | Min | Max | Std Dev | Relative Speed |
|----------|-----------|-----|-----|---------|----------------|
| **Ferro** | **2.2 ms** | ~2 ms | ~3 ms | ~0.4 ms | **1.0x (baseline)** |
| **Python** | **21.2 ms** | 14.2 ms | 27.6 ms | 4.6 ms | **~9.6x slower** |

### Summary
- **Ferro is ~9-10x faster** than Python for this computational workload
- Both produce identical results: 1212 primes, sum = 4,757,028
- Ferro compiles to native x64 code via chibicc → GCC
- Python runs interpreted with CPython 3.x

---

## Why Ferro is Faster

1. **Native compilation**: Ferro → C → x64 machine code (via GCC)
2. **No interpreter overhead**: Direct CPU execution
3. **Static typing**: No runtime type checks
4. **Simple runtime**: No GC, no dynamic dispatch for primitives
5. **Optimized loops**: GCC optimizes while loops efficiently

---

## Ferro Advantages for This Use Case

- ✅ C-like performance with Python-like syntax
- ✅ Static typing catches bugs at compile time
- ✅ Direct C FFI via `cport` for library access
- ✅ Module system for code organization
- ✅ Compiles to standalone .exe (no runtime needed)

## Python Advantages

- ✅ Dynamic lists (`append`, `len`, slicing)
- ✅ Rich standard library
- ✅ REPL for exploration
- ✅ Cross-platform without recompilation
- ✅ Huge ecosystem