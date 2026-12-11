#!/usr/bin/env bash
# Roda o GRASP + VND em todas as instancias, com varias sementes, em paralelo.
# Uso: scripts/run_grasp.sh [tempo_por_execucao_s] [sementes] [processos_em_paralelo]
# Exemplo (protocolo do relatorio): scripts/run_grasp.sh 60 5 2
# Para repetir o protocolo do artigo de comparacao: scripts/run_grasp.sh 600 5 <nucleos>
set -euo pipefail
cd "$(dirname "$0")/.."

TIME=${1:-60}
SEEDS=${2:-5}
JOBS=${3:-2}
OUT=results/grasp_t${TIME}.csv
SOLDIR=results/solutions_t${TIME}

make -s
mkdir -p "$SOLDIR"
echo "instancia,metodo,semente,custo,veiculos,entregadores,distancia,tempo_total,tempo_melhor,iteracoes,verificacao" > "$OUT"

for f in instances/*.txt; do
  name=$(basename "$f" .txt)
  for s in $(seq 1 "$SEEDS"); do
    echo "$f $name $s"
  done
done | xargs -P "$JOBS" -L 1 bash -c \
  './vrptwmd "$0" --time '"$TIME"' --seed "$2" --csv --out '"$SOLDIR"'/"$1"_s"$2".sol' >> "$OUT"

echo "resultados em $OUT; solucoes em $SOLDIR/"
