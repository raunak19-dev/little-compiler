#!/usr/bin/env bash
set -euo pipefail

LC="./lc"
TMP_SRC="$(mktemp /tmp/lc_test_XXXXXX.lc)"
TMP_BIN="$(mktemp /tmp/lc_bin_XXXXXX)"
TMP_ERR="$(mktemp /tmp/lc_err_XXXXXX.txt)"
PASS=0
FAIL=0

cleanup() {
    rm -f "$TMP_SRC" "$TMP_BIN" "$TMP_ERR" out.s out
}
trap cleanup EXIT

run_compile() {
    local src="$1"
    printf "%s\n" "$src" > "$TMP_SRC"
    "$LC" "$TMP_SRC" > /dev/null
    gcc out.s -o "$TMP_BIN"
}

assert_exit() {
    local name="$1"
    local src="$2"
    local expected="$3"
    run_compile "$src"
    set +e
    "$TMP_BIN" > /dev/null
    local actual=$?
    set -e
    if [ "$actual" -eq "$expected" ]; then
        printf "  [PASS] %s (exit=%d)\n" "$name" "$actual"
        PASS=$((PASS + 1))
    else
        printf "  [FAIL] %s (expected exit=%d, got=%d)\n" "$name" "$expected" "$actual"
        FAIL=$((FAIL + 1))
    fi
}

assert_stdout() {
    local name="$1"
    local src="$2"
    local expected="$3"
    run_compile "$src"
    local actual
    actual="$("$TMP_BIN")"
    if [ "$actual" = "$expected" ]; then
        printf "  [PASS] %s (stdout='%s')\n" "$name" "$actual"
        PASS=$((PASS + 1))
    else
        printf "  [FAIL] %s (expected='%s', got='%s')\n" "$name" "$expected" "$actual"
        FAIL=$((FAIL + 1))
    fi
}

assert_error() {
    local name="$1"
    local src="$2"
    printf "%s\n" "$src" > "$TMP_SRC"
    set +e
    "$LC" "$TMP_SRC" > /dev/null 2> "$TMP_ERR"
    local status=$?
    set -e
    if [ "$status" -ne 0 ]; then
        printf "  [PASS] %s (error: %s)\n" "$name" "$(cat "$TMP_ERR")"
        PASS=$((PASS + 1))
    else
        printf "  [FAIL] %s (expected compile error)\n" "$name"
        FAIL=$((FAIL + 1))
    fi
}

echo "=== Little Compiler Test Suite ==="

echo "-- Arithmetic & Precedence --"
assert_exit "simple int literal" "int main() { return 42; }" 42
assert_exit "precedence 10+20*3" "int main() { return 10 + 20 * 3; }" 70
assert_exit "parentheses (10+20)*3" "int main() { return (10 + 20) * 3; }" 90
assert_exit "left-assoc sub 20-5-3" "int main() { return 20 - 5 - 3; }" 12
assert_exit "left-assoc div 100/5/2" "int main() { return 100 / 5 / 2; }" 10
assert_exit "unary minus 10+-3" "int main() { return 10 + -3; }" 7
assert_exit "nested unary -(-42)" "int main() { return -(-42); }" 42
assert_exit "negated division (-20)/4+10" "int main() { return (-20) / 4 + 10; }" 5

echo "-- Local Variables & Assignments --"
assert_exit "uninitialized defaults to 0" "int main() { int x; return x; }" 0
assert_exit "self reassign x=x+5" "int main() { int x = 10; x = x + 5; return x; }" 15
assert_exit "5 locals (>16B alignment)" "int main() { int a=1; int b=2; int c=3; int d=4; int e=5; return a+b+c+d+e; }" 15
assert_exit "implicit return 0" "int main() { int x = 9; }" 0

echo "-- Printf & .rodata Strings --"
assert_stdout "plain string" 'int main() { printf("Hello Little Compiler!"); return 0; }' "Hello Little Compiler!"
assert_stdout "multi-arg expressions" 'int main() { int a = 10; int b = 30; printf("a=%d b=%d sum=%d", a, b, a + b); return 0; }' "a=10 b=30 sum=40"
assert_stdout "negative int format" 'int main() { int x = -25; printf("x=%d", x); return 0; }' "x=-25"
assert_stdout "max 6 ABI registers" 'int main() { printf("%d,%d,%d,%d,%d", 1, 2, 3, 4, 5); return 0; }' "1,2,3,4,5"

echo "-- Comparisons & Control Flow --"
assert_exit "eq true (5==5)" "int main() { return 5 == 5; }" 1
assert_exit "neq true (5!=6)" "int main() { return 5 != 6; }" 1
assert_exit "lt true (3<5)" "int main() { return 3 < 5; }" 1
assert_exit "lte true (5<=5)" "int main() { return 5 <= 5; }" 1
assert_exit "gt false (2>9)" "int main() { return 2 > 9; }" 0
assert_exit "gte true (9>=9)" "int main() { return 9 >= 9; }" 1
assert_exit "if/else if/else chain" "int main() { int x = 2; if (x == 1) { return 10; } else if (x == 2) { return 20; } else { return 30; } }" 20
assert_exit "empty if block" "int main() { int x = 1; if (x == 1) {} return 7; }" 7
assert_exit "while sum 1..10" "int main() { int s = 0; int i = 1; while (i <= 10) { s = s + i; i = i + 1; } return s; }" 55
assert_exit "nested while 3x4" "int main() { int c = 0; int i = 0; while (i < 3) { int j = 0; while (j < 4) { c = c + 1; j = j + 1; } i = i + 1; } return c; }" 12

echo "-- Example Programs --"
assert_exit "examples/math.lc" "$(cat examples/math.lc)" 80
assert_exit "examples/vars.lc" "$(cat examples/vars.lc)" 70
assert_stdout "examples/text.lc" "$(cat examples/text.lc)" "Value of c is 40 "
assert_stdout "examples/loops.lc" "$(cat examples/loops.lc)" "$(printf 'Fibonacci: 0 1 1 2 3 5 8 \nFactorial(5) = 120\nCheck: PASS')"

echo "-- Semantic Error Checks --"
assert_error "undefined variable in return" "int main() { return x; }"
assert_error "undefined variable in assign" "int main() { x = 5; return 0; }"
assert_error "duplicate variable declaration" "int main() { int a = 1; int a = 2; return a; }"

echo ""
echo "Summary: $PASS passed, $FAIL failed"
[ "$FAIL" -eq 0 ]
