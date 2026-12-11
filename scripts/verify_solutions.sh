#!/usr/bin/env bash
# Confere todas as solucoes gravadas com o verificador independente (tools/checker.cpp).
# Uso: scripts/verify_solutions.sh results/solutions_t60
set -euo pipefail
cd "$(dirname "$0")/.."
DIR=${1:-results/solutions_t60}
make -s checker
ok=0; bad=0
for sol in "$DIR"/*.sol; do
  name=$(basename "$sol" .sol)
  inst="instances/${name%_s*}.txt"
  if ./checker "$inst" "$sol" > /dev/null; then ok=$((ok+1)); else bad=$((bad+1)); ./checker "$inst" "$sol"; fi
done
echo "solucoes viaveis: $ok; inviaveis: $bad"
