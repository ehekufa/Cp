#!/usr/bin/env bash
# Seed with rn once, then use only the Ran compiler and system C toolchain.
set -euo pipefail
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
cc=${CC:-cc}

compile_c() {
    local source=$1 binary=$2
    local -a libraries=(-pthread -lm)
    if [[ $(uname -s) == Linux ]]; then libraries+=(-ldl); fi
    "$cc" -std=c11 -O2 -Werror -Werror=return-type -I "$root/runtime" \
        "$source" "$root/runtime/ran_runtime.c" "${libraries[@]}" -o "$binary"
}

emit() {
    local binary=$1 source=$2 reply code line column
    cp -- "$source" input.rn
    rm -f -- output.c
    reply=$(RAN_CHECK_LEAKS=1 "./$binary") || return 1
    if [[ $reply != 1 || ! -s output.c ]]; then
        {
            IFS= read -r code
            IFS= read -r line || line=
            IFS= read -r column || column=
        } <<< "$reply"
        if [[ $code =~ ^10[1-5]$ && $line =~ ^[0-9]+$ && $column =~ ^[0-9]+$ ]]; then
            printf '%s:%s:%s: bootstrap error %s\n' "$source" "$line" "$column" "$code" >&2
        else
            printf '%s: bootstrap produced no C output (%s)\n' "$source" "$reply" >&2
        fi
        return 1
    fi
}

cd "$root"
# Interpret the fixture with the full Ran toolchain for an independent oracle.
expected=$(cargo run --quiet -- run examples/bootstrap_core.rn --check-leaks)
[[ $expected == $'bootstrap core\n13' ]]
cargo run --quiet -- build compiler/bootstrap.rn --backend c -o "$work/stage1"
cd "$work"
seed="$root/compiler/bootstrap.rn"

emit stage1 "$seed"
mv output.c stage2.c
compile_c stage2.c stage2
emit stage2 "$seed"
mv output.c stage3.c
cmp stage2.c stage3.c
compile_c stage3.c stage3
emit stage3 "$seed"
cmp stage3.c output.c

fixture="$root/examples/bootstrap_core.rn"
emit stage2 "$fixture"
mv output.c fixture-stage2.c
emit stage3 "$fixture"
cmp fixture-stage2.c output.c
compile_c output.c fixture
actual=$(RAN_CHECK_LEAKS=1 ./fixture)
[[ $actual == "$expected" ]] || { printf 'Fixture expected:\n%s\nActual:\n%s\n' "$expected" "$actual" >&2; exit 1; }

# Reject malformed syntax with a source location and without an output artifact.
printf 'fn main() {\n    let x = ;\n}\n' > bad.rn
if emit stage3 bad.rn 2> diagnostic; then
    echo 'Malformed program unexpectedly emitted C' >&2
    exit 1
fi
grep -Fx 'bad.rn:2:13: bootstrap error 102' diagnostic
test ! -e output.c

printf 'import "module.rh";\nfn main() {}\n' > unsupported.rn
if emit stage3 unsupported.rn 2> diagnostic; then
    echo 'Unsupported import unexpectedly emitted C' >&2
    exit 1
fi
grep -Fx 'unsupported.rn:1:8: bootstrap error 105' diagnostic
test ! -e output.c

printf 'fn main() { print(9223372036854775807 + 1); }\n' > overflow.rn
emit stage3 overflow.rn
compile_c output.c overflow
status=0
./overflow > arithmetic.out 2> arithmetic.err || status=$?
test "$status" = 1
grep -F 'i64 overflow' arithmetic.err
printf 'OK: stage2 and stage3 rebuild themselves and emit identical C11.\n%s\n' "$actual"
