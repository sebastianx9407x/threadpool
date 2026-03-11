#!/usr/bin/env python3
"""
Comprehensive test runner for the threadpool project.

Builds the project, runs all test executables with various thread counts,
validates correctness, and reports timing.

Usage:
    python3 run_tests.py [-v] [-t TEST_NAME]

Options:
    -v          Verbose output (show stdout/stderr from test executables)
    -t NAME     Run only tests whose name contains NAME
"""
import argparse
import os
import subprocess
import sys
import time

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
PROJECT_DIR = os.path.dirname(SCRIPT_DIR)
BUILD_DIR = os.path.join(PROJECT_DIR, "build")

THREAD_COUNTS = [1, 2, 4, 8]

# Known expected values for validation
EXPECTED_FIB = {
    10: 55,
    20: 6765,
    30: 832040,
}

EXPECTED_NQUEENS = {
    4: 2,
    5: 10,
    8: 92,
}


class TestResult:
    def __init__(self, name, passed, elapsed_ms, message=""):
        self.name = name
        self.passed = passed
        self.elapsed_ms = elapsed_ms
        self.message = message


def build_project(verbose):
    """Build the project using cmake and make."""
    print("=" * 60)
    print("Building project...")
    print("=" * 60)

    os.makedirs(BUILD_DIR, exist_ok=True)

    cmake_cmd = ["cmake", ".."]
    make_cmd = ["make", "-j4"]

    for cmd in [cmake_cmd, make_cmd]:
        result = subprocess.run(
            cmd,
            cwd=BUILD_DIR,
            capture_output=not verbose,
            text=True,
            timeout=120,
        )
        if result.returncode != 0:
            print(f"Build FAILED: {' '.join(cmd)}")
            if not verbose and result.stderr:
                print(result.stderr)
            sys.exit(1)

    print("Build successful.\n")


def run_executable(exe_name, args, timeout=120, verbose=False):
    """Run a test executable and return (returncode, stdout, stderr, elapsed_ms)."""
    exe_path = os.path.join(BUILD_DIR, exe_name)
    if not os.path.exists(exe_path):
        return (-1, "", f"Executable not found: {exe_path}", 0)

    start = time.time()
    try:
        result = subprocess.run(
            [exe_path] + args,
            capture_output=True,
            text=True,
            timeout=timeout,
        )
        elapsed_ms = int((time.time() - start) * 1000)
        return (result.returncode, result.stdout, result.stderr, elapsed_ms)
    except subprocess.TimeoutExpired:
        elapsed_ms = int((time.time() - start) * 1000)
        return (-1, "", "TIMEOUT", elapsed_ms)


def parse_output_value(stdout, key):
    """Parse 'key = value' from stdout lines. Returns value string or None."""
    for line in stdout.splitlines():
        if line.strip().startswith(key):
            parts = line.split("=", 1)
            if len(parts) == 2:
                return parts[1].strip()
    return None


# ---------------------------------------------------------------------------
# Individual test suites
# ---------------------------------------------------------------------------

def test_basic(verbose):
    """Test basic task execution and multiple tasks."""
    results = []

    for threads in THREAD_COUNTS:
        rc, stdout, stderr, elapsed = run_executable(
            "test_basic", ["-threads", str(threads)], verbose=verbose
        )

        name = f"basic (threads={threads})"
        if rc != 0:
            results.append(TestResult(name, False, elapsed, stderr.strip()))
            if verbose:
                print(f"  stdout: {stdout}")
            continue

        result1 = parse_output_value(stdout, "test1_result")
        tasks_done = parse_output_value(stdout, "test2_tasks_completed")
        correct = parse_output_value(stdout, "test2_all_correct")

        ok = (result1 == "42" and tasks_done == "200" and correct == "true")
        msg = "" if ok else f"result1={result1}, tasks={tasks_done}, correct={correct}"
        results.append(TestResult(name, ok, elapsed, msg))

    return results


def test_concurrent(verbose):
    """Test that tasks run concurrently."""
    results = []

    # Only test with >= 2 threads (concurrency doesn't apply to 1 thread)
    for threads in [t for t in THREAD_COUNTS if t >= 2]:
        rc, stdout, stderr, elapsed = run_executable(
            "test_concurrent", ["-threads", str(threads), "-tasks", "20"],
            verbose=verbose,
        )

        name = f"concurrent (threads={threads})"
        if rc != 0:
            results.append(TestResult(name, False, elapsed, stderr.strip()))
            continue

        concurrency = parse_output_value(stdout, "max_concurrency")
        passed = "passed" in stdout.lower()
        msg = f"max_concurrency={concurrency}"
        results.append(TestResult(name, passed, elapsed, msg))

    return results


def test_fibonacci(verbose):
    """Test fibonacci correctness."""
    results = []

    for val, expected in EXPECTED_FIB.items():
        for threads in [1, 4]:
            rc, stdout, stderr, elapsed = run_executable(
                "test_fibonacci", ["-val", str(val), "-threads", str(threads)],
                verbose=verbose,
            )

            name = f"fibonacci(n={val}, threads={threads})"
            if rc != 0:
                results.append(TestResult(name, False, elapsed, stderr.strip()))
                continue

            # Parse fib(N) = VALUE
            actual = None
            for line in stdout.splitlines():
                if line.startswith("fib("):
                    actual = int(line.split("=")[1].strip())
                    break

            ok = (actual == expected)
            msg = "" if ok else f"expected {expected}, got {actual}"
            results.append(TestResult(name, ok, elapsed, msg))

    return results


def test_nqueens(verbose):
    """Test n-queens correctness."""
    results = []

    for n, expected in EXPECTED_NQUEENS.items():
        for threads in [1, 4]:
            rc, stdout, stderr, elapsed = run_executable(
                "test_nqueens", ["-n", str(n), "-threads", str(threads)],
                verbose=verbose,
            )

            name = f"nqueens(n={n}, threads={threads})"
            if rc != 0:
                results.append(TestResult(name, False, elapsed, stderr.strip()))
                continue

            actual = None
            for line in stdout.splitlines():
                if "solutions" in line and "=" in line:
                    actual = int(line.split("=")[1].strip())
                    break

            ok = (actual == expected)
            msg = "" if ok else f"expected {expected}, got {actual}"
            results.append(TestResult(name, ok, elapsed, msg))

    return results


def test_psum(verbose):
    """Test parallel sum."""
    results = []

    for threads in THREAD_COUNTS:
        for size in [10000, 1000000]:
            rc, stdout, stderr, elapsed = run_executable(
                "test_psum",
                ["-threads", str(threads), "-size", str(size)],
                verbose=verbose,
            )

            name = f"psum (size={size}, threads={threads})"
            if rc != 0:
                results.append(TestResult(name, False, elapsed, stderr.strip()))
                continue

            expected_sum = parse_output_value(stdout, "expected_sum")
            parallel_sum = parse_output_value(stdout, "parallel_sum")
            ok = (expected_sum is not None and expected_sum == parallel_sum)
            msg = "" if ok else f"expected={expected_sum}, got={parallel_sum}"
            results.append(TestResult(name, ok, elapsed, msg))

    return results


def test_mergesort(verbose):
    """Test parallel mergesort."""
    results = []

    for threads in THREAD_COUNTS:
        for size in [10000, 100000]:
            rc, stdout, stderr, elapsed = run_executable(
                "test_mergesort",
                ["-threads", str(threads), "-size", str(size), "-seed", "42"],
                timeout=180,
                verbose=verbose,
            )

            name = f"mergesort (size={size}, threads={threads})"
            if rc != 0:
                results.append(TestResult(name, False, elapsed, stderr.strip()))
                continue

            sorted_val = parse_output_value(stdout, "sorted")
            matches = parse_output_value(stdout, "matches_expected")
            ok = (sorted_val == "true" and matches == "true")
            msg = "" if ok else f"sorted={sorted_val}, matches={matches}"
            results.append(TestResult(name, ok, elapsed, msg))

    return results


def test_quicksort(verbose):
    """Test parallel quicksort."""
    results = []

    for threads in THREAD_COUNTS:
        for size in [10000, 100000]:
            rc, stdout, stderr, elapsed = run_executable(
                "test_quicksort",
                ["-threads", str(threads), "-size", str(size), "-seed", "42"],
                timeout=180,
                verbose=verbose,
            )

            name = f"quicksort (size={size}, threads={threads})"
            if rc != 0:
                results.append(TestResult(name, False, elapsed, stderr.strip()))
                continue

            sorted_val = parse_output_value(stdout, "sorted")
            matches = parse_output_value(stdout, "matches_expected")
            ok = (sorted_val == "true" and matches == "true")
            msg = "" if ok else f"sorted={sorted_val}, matches={matches}"
            results.append(TestResult(name, ok, elapsed, msg))

    return results


# ---------------------------------------------------------------------------
# Main
# ---------------------------------------------------------------------------

ALL_TESTS = {
    "basic": test_basic,
    "concurrent": test_concurrent,
    "fibonacci": test_fibonacci,
    "nqueens": test_nqueens,
    "psum": test_psum,
    "mergesort": test_mergesort,
    "quicksort": test_quicksort,
}


def main():
    parser = argparse.ArgumentParser(description="Threadpool test runner")
    parser.add_argument("-v", "--verbose", action="store_true",
                        help="Verbose output")
    parser.add_argument("-t", "--test", type=str, default=None,
                        help="Filter tests by name substring")
    args = parser.parse_args()

    build_project(args.verbose)

    # Filter tests
    tests_to_run = {}
    for name, func in ALL_TESTS.items():
        if args.test is None or args.test.lower() in name.lower():
            tests_to_run[name] = func

    if not tests_to_run:
        print(f"No tests matched filter: '{args.test}'")
        sys.exit(1)

    all_results = []
    total_passed = 0
    total_failed = 0

    for suite_name, suite_func in tests_to_run.items():
        print("=" * 60)
        print(f"Running: {suite_name}")
        print("=" * 60)

        results = suite_func(args.verbose)
        all_results.extend(results)

        for r in results:
            status = "PASS" if r.passed else "FAIL"
            timing = f"{r.elapsed_ms}ms"
            extra = f"  ({r.message})" if r.message else ""
            print(f"  [{status}] {r.name} [{timing}]{extra}")

            if r.passed:
                total_passed += 1
            else:
                total_failed += 1

        print()

    # Summary
    print("=" * 60)
    print("SUMMARY")
    print("=" * 60)
    print(f"  Passed: {total_passed}")
    print(f"  Failed: {total_failed}")
    print(f"  Total:  {total_passed + total_failed}")
    print()

    if total_failed > 0:
        print("SOME TESTS FAILED")
        sys.exit(1)
    else:
        print("ALL TESTS PASSED")
        sys.exit(0)


if __name__ == "__main__":
    main()
