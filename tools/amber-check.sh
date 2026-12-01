#!/usr/bin/env bash
# Test the installed CLI, not just the raw compiler's staging template.
set -euo pipefail
if [[ $# != 1 ]]; then printf 'Usage: %s <installed-singularity>\n' "$0" >&2; exit 2; fi
root=$(cd -- "$(dirname -- "$0")/.." && pwd -P)
sdk=$(cd -- "$(dirname -- "$1")" && pwd -P)/$(basename -- "$1")
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
cd -- "$work"

HOST_CC=false CC=false "$sdk" check "$root/examples/amber.rn" >/dev/null
"$sdk" emit-c "$root/examples/amber.rn" -o table.c >/dev/null
"$sdk" emit-c "$root/examples/amber.rn" -o again.c >/dev/null
cmp table.c again.c
grep -F 'static const int64_t rn_amber_cells_0[]' table.c
grep -F 'INT64_MIN,' table.c
if grep -E 'RN_AMBER_STAGE|rn_amber_step|rn_array_alloc\(4\)|rn_array_literal\(' table.c; then
    printf 'Build-time builder or runtime allocation survived Amber lowering\n' >&2; exit 1
fi
output=$("$sdk" run --check-leaks "$root/examples/amber.rn" | tr -d '\r')
[[ $output == $'46\n-4\n-9223372036854775808' ]]

# Two imported images and a normal target-only C symbol. The host stage
# must neither link the target C file nor execute ordinary Ran code.
mkdir -p include
cat > include/frozen.rh <<'RN'
amber a: frozen [i64] = make(1);
amber fn make(out: [i64]) { out[0] = 40; }
RN
cat > mixed.rn <<'RN'
import "include/frozen.rh";
amber b: frozen [i64] = make_two(1);
unsafe extern "C" { fn target_only() -> i64; }
amber fn make_two(out: [i64]) { out[0] = 2; }
fn main() {
    let a_view = a;
    let ffi = unsafe { target_only() };
    print(a_view[0] + b[0] + ffi);
}
RN
cat > target.c <<'C'
#include <stdint.h>
int64_t target_only(void) { return 1; }
C
output=$("$sdk" run mixed.rn --c-source target.c | tr -d '\r')
[[ $output == 43 ]]

reject() {
    local code=$1; shift
    printf '%s\n' "$@" > reject.rn
    if HOST_CC=false "$sdk" check reject.rn > diagnostic 2>&1; then
        printf 'Expected rejection: %s\n' "$*" >&2; exit 1
    fi
    grep -Eq "reject\.rn:[0-9]+:[0-9]+: error: .*\\(Ran $code\\)" diagnostic || { cat diagnostic >&2; exit 1; }
}
valid_decl='amber t: frozen [i64] = make(1);'
valid_builder='amber fn make(out: [i64]) { out[0] = 42; }'
reject 108 "$valid_decl" "$valid_builder" 'fn main() { t[0] = 0; }'
reject 107 "$valid_decl" "$valid_builder" 'fn main() { let mut alias = t; alias[0] = 0; }'
reject 107 "$valid_decl" "$valid_builder" 'fn mutator(a: [i64]) { a[0] = 1; } fn main() { mutator(t); }'
reject 108 "$valid_decl" "$valid_builder" 'fn main() { free(t); }'
reject 115 "$valid_decl" 'amber fn make(out: [i64]) { print(1); } fn main() {}'
reject 115 'import "time";' "$valid_decl" 'amber fn make(out: [i64]) { out[0] = now_ms(); } fn main() {}'
reject 115 "$valid_decl" 'let mut n = 1;' 'amber fn make(out: [i64]) { n = 2; } fn main() {}'
reject 115 "$valid_decl" 'let n = 1;' 'amber fn make(out: [i64]) { out[0] = n; } fn main() {}'
reject 115 "$valid_decl" 'unsafe extern "C" { fn x() -> i64; }' 'amber fn make(out: [i64]) { out[0] = unsafe { x() }; } fn main() {}'
reject 115 "$valid_decl" 'amber fn make(out: [i64]) { make(out); } fn main() {}'
reject 115 "$valid_decl" 'fn effect() -> i64 { print(3); return 1; }' 'amber fn make(out: [i64]) { out[0] = effect(); } fn main() {}'
reject 115 "$valid_decl" "$valid_builder" 'fn main() { let t_copy = [0]; make(t_copy); }'
reject 115 'amber t: frozen [i64] = make(16385);' "$valid_builder" 'fn main() {}'
reject 115 "$valid_decl" 'amber fn make(n: i64) {} fn main() {}'

printf 'existing artifact\n' > preserved.c
if HOST_CC=false "$sdk" emit-c "$root/examples/amber.rn" -o preserved.c > diagnostic 2>&1; then exit 1; fi
grep -F 'Amber host compilation failed' diagnostic
[[ $(<preserved.c) == 'existing artifact' ]]

printf '%s\n' "$valid_decl" 'amber fn make(out: [i64]) { while (true) {} } fn main() {}' > budget.rn
HOST_CC=false "$sdk" check budget.rn >/dev/null
if "$sdk" emit-c budget.rn -o preserved.c > diagnostic 2>&1; then exit 1; fi
grep -F 'Amber: builder step budget exhausted' diagnostic
[[ $(<preserved.c) == 'existing artifact' ]]

printf '%s\n' "$valid_decl" 'amber fn make(out: [i64]) { out[0] = 9223372036854775807 + 1; } fn main() {}' > overflow.rn
if "$sdk" emit-c overflow.rn -o preserved.c > diagnostic 2>&1; then exit 1; fi
grep -F 'i64 overflow' diagnostic
[[ $(<preserved.c) == 'existing artifact' ]]

printf '%s\n' "$valid_decl" "$valid_builder" 'fn main() { print(t[1]); }' > bounds.rn
if "$sdk" run bounds.rn > diagnostic 2>&1; then exit 1; fi
grep -F 'frozen' diagnostic
printf 'OK: Amber is reproducible, bounded, read-only, and separate from target code.\n'
