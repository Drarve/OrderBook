#!/usr/bin/env bash

MINGW="/c/Users/evrard.mathieu/AppData/Local/Programs/CLion 2026.1/bin/mingw/bin"
export PATH="$MINGW:$PATH"

PROJECT="$(cd "$(dirname "$0")" && pwd)"
BUILD="$PROJECT/cmake-build-debug"
GCOV_TMP="$BUILD/gcov_output.txt"

cd "$BUILD"
rm -f ./*.gcda ./*.gcno ./*.gcov "$GCOV_TMP"

# ── Compile ───────────────────────────────────────────────────────────────────
g++ -std=c++20 -I"$PROJECT/include" --coverage \
    "$PROJECT/src/test.cpp" \
    "$PROJECT/src/OrderBook.cpp" \
    "$PROJECT/src/OrderBookMap.cpp" \
    -o test_runner_cov.exe

# ── Run tests ─────────────────────────────────────────────────────────────────
echo ""
./test_runner_cov.exe | tee /tmp/test_output.txt
TEST_EXIT=${PIPESTATUS[0]}

# ── Pass rate ─────────────────────────────────────────────────────────────────
RESULT_LINE=$(grep -oP '\d+/\d+(?= tests passés)' /tmp/test_output.txt)
if [[ -n "$RESULT_LINE" ]]; then
    PASSED=$(echo "$RESULT_LINE" | cut -d/ -f1)
    TOTAL=$(echo  "$RESULT_LINE" | cut -d/ -f2)
    PCT=$(awk "BEGIN { printf \"%.1f\", ($PASSED/$TOTAL)*100 }")
    echo ""
    echo "Pass rate : $PASSED/$TOTAL ($PCT%)"
fi

# ── Coverage ──────────────────────────────────────────────────────────────────
echo ""
echo "---- Code coverage ----"
gcov ./*.gcno > "$GCOV_TMP" 2>/dev/null

# Project sources only (exclude system headers); compute project-only total
awk '
    /^File ..*CLionProjects\/OrderBook\/(src|include)\// {
        gsub(/File ..*CLionProjects\/OrderBook\//, ""); gsub(/.$/,""); fname=$0; found=1
    }
    /^Lines executed/ && found {
        printf "  %-35s %s\n", fname, $0
        match($0, /([0-9.]+)% of ([0-9]+)/, m)
        total += m[2]; covered += int(m[2] * m[1] / 100 + 0.5)
        found=0
    }
    END {
        pct = (total > 0) ? covered/total*100 : 0
        printf "\nProject total : %.2f%% of %d lines\n", pct, total
    }
' "$GCOV_TMP"

exit $TEST_EXIT
