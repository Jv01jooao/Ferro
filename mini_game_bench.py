#!/usr/bin/env python3
"""
Mini Game Benchmark: Prime Number Finder Race
More iterations for reliable benchmarking.
"""

import time
import statistics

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


def run_benchmark(iterations: int = 10) -> dict:
    times = []
    total_primes = 0
    total_sum = 0
    
    for it in range(iterations):
        round_total_primes = 0
        round_total_sum = 0
        
        start_time = time.perf_counter()
        
        for round_num in range(1, 6):
            start = round_num * 1000
            end = start + 2000
            
            primes = find_primes_in_range(start, end)
            round_total_primes += len(primes)
            round_total_sum += prime_sum(primes)
        
        end_time = time.perf_counter()
        elapsed_ms = (end_time - start_time) * 1000
        times.append(elapsed_ms)
        
        total_primes = round_total_primes
        total_sum = round_total_sum
        
        print(f"Iteration {it+1}: {elapsed_ms:.2f} ms")
    
    return {
        'times': times,
        'total_primes': total_primes,
        'total_sum': total_sum,
        'mean': statistics.mean(times),
        'stdev': statistics.stdev(times) if len(times) > 1 else 0,
        'min': min(times),
        'max': max(times)
    }


def main():
    print("=" * 60)
    print("PYTHON BENCHMARK: Prime Number Finder Race")
    print("=" * 60)
    print(f"Running 10 iterations of 5 rounds each...")
    print()
    
    results = run_benchmark(10)
    
    print()
    print("=" * 60)
    print("BENCHMARK RESULTS (Python)")
    print("=" * 60)
    print(f"Total primes per run: {results['total_primes']}")
    print(f"Total sum per run:    {results['total_sum']}")
    print(f"Mean time:            {results['mean']:.2f} ms")
    print(f"Std deviation:        {results['stdev']:.2f} ms")
    print(f"Min time:             {results['min']:.2f} ms")
    print(f"Max time:             {results['max']:.2f} ms")
    print(f"Times:                {[f'{t:.2f}' for t in results['times']]}")
    
    return results


if __name__ == "__main__":
    main()