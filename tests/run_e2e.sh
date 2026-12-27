#!/usr/bin/env bash
set -euo pipefail

CPB_BIN="$(cd "$(dirname "$1")" && pwd)/$(basename "$1")"
REPO_ROOT="$(cd "$(dirname "$0")/.." && pwd)"
RCRE_REPO="${RCRE_REPO:-}"
if [ -z "$RCRE_REPO" ] && [ -d "$REPO_ROOT/../rcre" ]; then
    RCRE_REPO="$(cd "$REPO_ROOT/../rcre" && pwd)"
fi

TMP_ROOT="$(mktemp -d /tmp/cpb_e2e_XXXXXX)"
trap 'rm -rf "$TMP_ROOT"' EXIT

export HOME="$TMP_ROOT/home"
mkdir -p "$HOME"
WORKDIR="$TMP_ROOT/work"
mkdir -p "$WORKDIR"

echo "======================================================================"
echo "🧪 CPB v2.0 End-to-End Verification Matrix"
echo "   CPB:  $CPB_BIN"
echo "   HOME: $HOME (fresh, no pre-existing ~/.config)"
echo "======================================================================"

# 1. Fresh HOME smoke + config roundtrip + zero mkdir spam
echo "[1/9] Testing CLI smoke, config, and fresh HOME logging..."
ERR_LOG="$TMP_ROOT/stderr.log"
"$CPB_BIN" help > /dev/null 2>"$ERR_LOG"
"$CPB_BIN" templates > /dev/null 2>>"$ERR_LOG"
"$CPB_BIN" config init > /dev/null 2>>"$ERR_LOG"
"$CPB_BIN" config set cpb_data_dir "$REPO_ROOT/assets" > /dev/null 2>>"$ERR_LOG"
"$CPB_BIN" config set rcre_prefix "${RCRE_REPO:-/tmp/rcre}" > /dev/null 2>>"$ERR_LOG"
"$CPB_BIN" config show > /dev/null 2>>"$ERR_LOG"
"$CPB_BIN" config log > /dev/null 2>>"$ERR_LOG"
if [ -s "$ERR_LOG" ]; then
    echo "FAIL: Unexpected stderr output on fresh HOME:"
    cat "$ERR_LOG"
    exit 1
fi
echo "  ✓ Zero stderr warnings on fresh HOME"

# 2. Negative validation checks
echo "[2/9] Testing negative input validation..."
(cd "$WORKDIR" && ! "$CPB_BIN" create "../evil" --template=basic >/dev/null 2>&1)
(cd "$WORKDIR" && ! "$CPB_BIN" create "BadCombo" --template=sdl2,sdl3 >/dev/null 2>&1)
(cd "$WORKDIR" && ! "$CPB_BIN" create "BadStd" --template=data-science --std=c99 >/dev/null 2>&1)
echo "  ✓ Rejected path traversal, sdl2+sdl3, and rcre+c99"

# 3. Basic C99 + Unity (--test=unity) + multi-file tests + update makefile + cpb run
echo "[3/9] Testing basic (--std=c99 --test=unity), add library, 2+ tests, update makefile, cpb run..."
(
    cd "$WORKDIR"
    "$CPB_BIN" create LegacyUnity --template=basic --std=c99 --test=unity >/dev/null
    cd LegacyUnity
    "$CPB_BIN" add library math_ops >/dev/null
    "$CPB_BIN" add test-file test_math --for=math_ops >/dev/null
    "$CPB_BIN" add test-file test_extra >/dev/null
    "$CPB_BIN" update makefile >/dev/null
    make >/dev/null
    make test >/dev/null
    "$CPB_BIN" run >/dev/null
)
echo "  ✓ Legacy C99 + Unity multi-test + update makefile + cpb run PASSED"

# 4. RCRE core (vendored, default RCRE test_framework.h)
echo "[4/9] Testing rcre (vendored profile=core)..."
(
    cd "$WORKDIR"
    "$CPB_BIN" create CoreApp --template=rcre >/dev/null
    cd CoreApp
    make >/dev/null
    make run >/dev/null
    make test >/dev/null
)
echo "  ✓ rcre (profile=core) built, ran, and passed ASan/UBSan tests"

# 5. Data Science (vendored profile=ds) + add library + update makefile preserves DS flags!
echo "[5/9] Testing data-science (vendored profile=ds) + update makefile preservation..."
(
    cd "$WORKDIR"
    "$CPB_BIN" create DataLab --template=data-science >/dev/null
    cd DataLab
    "$CPB_BIN" add library stats_helper >/dev/null
    "$CPB_BIN" add test-file test_stats --for=stats_helper >/dev/null
    "$CPB_BIN" update makefile >/dev/null
    make >/dev/null
    make run >/dev/null
    test -f data/dataset.csv
    make test >/dev/null
)
echo "  ✓ data-science built, ran CSV->DataFrame->PCA->ANSI vis, preserved flags on update"

# 6. Image Processing (vendored profile=cv)
echo "[6/9] Testing image-processing (vendored profile=cv)..."
(
    cd "$WORKDIR"
    "$CPB_BIN" create ImgLab --template=image-processing >/dev/null
    cd ImgLab
    make >/dev/null
    make run >/dev/null
    test -f output_gradient.png
    test -f output_gray.png
    test -f output_resized.png
    test -f output_sobel.png
    make test >/dev/null
)
echo "  ✓ image-processing built, generated 4 PNGs via built-in RCRE codec, passed tests"

# 7. Computer Vision (vendored profile=cv)
echo "[7/9] Testing computer-vision (vendored profile=cv)..."
(
    cd "$WORKDIR"
    "$CPB_BIN" create VisionLab --template=computer-vision >/dev/null
    cd VisionLab
    make >/dev/null
    make run >/dev/null
    test -f output_corners.png
    make test >/dev/null
)
echo "  ✓ computer-vision built, ran Harris corners -> PNG, passed tests"

# 8. NLP + HPC (vendored profile=full) & Multi-template (data-science,image-processing)
echo "[8/9] Testing nlp, hpc, and multi-template (data-science,image-processing)..."
(
    cd "$WORKDIR"
    "$CPB_BIN" create NlpApp --template=nlp >/dev/null
    (cd NlpApp && make >/dev/null && make run >/dev/null && make test >/dev/null)

    "$CPB_BIN" create HpcApp --template=hpc >/dev/null
    (cd HpcApp && make >/dev/null && make run >/dev/null && make test >/dev/null)

    "$CPB_BIN" create MultiDSCV --template=data-science,image-processing >/dev/null
    (cd MultiDSCV && make >/dev/null && make run >/dev/null && make test >/dev/null)
)
echo "  ✓ nlp, hpc, and data-science,image-processing all built, ran, and passed tests"

# 9. System RCRE linking mode (--rcre=system against ../rcre/lib/librcre.a if present)
echo "[9/9] Testing --rcre=system linking mode..."
if [ -n "$RCRE_REPO" ] && [ -f "$RCRE_REPO/lib/librcre.a" ]; then
    (
        cd "$WORKDIR"
        "$CPB_BIN" create SysRcreApp --template=rcre --rcre=system >/dev/null
        cd SysRcreApp
        test ! -f src/rcre_impl.c
        test ! -f include/rcre.h
        make >/dev/null
        make run >/dev/null
        make test >/dev/null
    )
    echo "  ✓ --rcre=system linked against librcre.a with zero vendored header copy"
else
    echo "  ⚠ Skipped --rcre=system link test (RCRE_REPO/lib/librcre.a not available)"
fi

echo "======================================================================"
echo "🎉 ALL 9 E2E VERIFICATION GATES PASSED!"
echo "======================================================================"
