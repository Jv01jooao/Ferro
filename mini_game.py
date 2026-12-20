#!/usr/bin/env python3
"""
Mini Game: Prime Number Finder Race
A simple computational game that finds prime numbers in a range.
Exercises: loops, function calls, array/list operations, math.
"""

import time
import sys

def is_prime(n: int) -> bool:
    """Check if a number is prime."""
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
    """Find all primes in range [start, end)."""
    primes = []
    for n in range(start, end):
        if is_prime(n):
            primes.append(n)
    return primes


def prime_sum(primes: list) -> int:
    """Sum all primes in list."""
    total = 0
    for p in primes:
        total += p
    return total


def prime_count(primes: list) -> int:
    """Count primes in list."""
    return len(primes)


def play_game(rounds: int = 3) -> dict:
    """Play the prime finder game for multiple rounds."""
    results = {
        'total_primes': 0,
        'total_sum': 0,
        'rounds': []
    }
    
    for round_num in range(1, rounds + 1):
        # Each round searches a different range
        start = round_num * 1000
        end = start + 2000
        
        round_start = time.perf_counter()
        primes = find_primes_in_range(start, end)
        round_end = time.perf_counter()
        
        round_sum = prime_sum(primes)
        round_count = prime_count(primes)
        
        results['total_primes'] += round_count
        results['total_sum'] += round_sum
        results['rounds'].append({
            'round': round_num,
            'range': (start, end),
            'primes_found': round_count,
            'prime_sum': round_sum,
            'time_ms': (round_end - round_start) * 1000
        })
        
        print(f"Round {round_num}: Range [{start}, {end}) -> {round_count} primes, sum={round_sum}, time={round_end - round_start:.4f}s")
    
    return results


def main():
    print("=" * 50)
    print("PYTHON: Mini Game - Prime Number Finder Race")
    print("=" * 50)
    
    game_start = time.perf_counter()
    results = play_game(5)  # 5 rounds
    game_end = time.perf_counter()
    
    print("\n" + "=" * 50)
    print("GAME RESULTS")
    print("=" * 50)
    print(f"Total rounds: {len(results['rounds'])}")
    print(f"Total primes found: {results['total_primes']}")
    print(f"Total prime sum: {results['total_sum']}")
    print(f"Total game time: {(game_end - game_start) * 1000:.2f} ms")
    print(f"Average round time: {((game_end - game_start) / len(results['rounds'])) * 1000:.2f} ms")
    
    return results


if __name__ == "__main__":
    main()