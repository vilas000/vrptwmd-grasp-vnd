#!/usr/bin/env bash
# Compara os construtivos (sem e com VND) em todas as instancias. Execucao unica, deterministica.
# Uso: scripts/run_constructives.sh
set -euo pipefail
cd "$(dirname "$0")/.."
make -s
OUT=results/constructives.csv
echo "instancia,metodo,semente,custo,veiculos,entregadores,distancia,tempo_total,tempo_melhor,iteracoes,verificacao" > "$OUT"
for f in instances/*.txt; do
  for algo in greedy regret cw; do
    for ls in none vnd; do
      ./vrptwmd "$f" --algo "$algo" --ls "$ls" --seed 1 --csv >> "$OUT"
    done
  done
done
echo "resultados em $OUT"
