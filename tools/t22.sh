#!/bin/sh
# t22.sh TEST...: build the test image and run w22's test files with short output (agent w22)
cd "$(dirname "$0")/.." && ./tools/build_test.sh 2>&1 | grep -E "error|Error" | head -20
cd tools && for t in "$@"; do PYTHONPATH=../tests python3 -B difftest.py $t > /tmp/t22.out 2>&1; grep -v "^  *mismatch" /tmp/t22.out | cut -c1-300 | tail -25; grep "mismatch" /tmp/t22.out | head -3 | cut -c1-700; done
