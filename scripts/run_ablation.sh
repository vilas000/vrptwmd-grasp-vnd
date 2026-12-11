#!/usr/bin/env bash
# Estudo de ablacao: desliga um componente do GRASP + VND por vez.
# 12 instancias (3 por classe R1, RC1, R2, RC2; as classes C ja sao resolvidas pelo metodo completo
# em menos de 1 s), 3 sementes, 20 s por execucao.
# Uso: scripts/run_ablation.sh [tempo] [sementes] [processos]
set -euo pipefail
cd "$(dirname "$0")/.."
TIME=${1:-20}
SEEDS=${2:-3}
JOBS=${3:-2}
OUT=results/ablation_t${TIME}.csv
make -s
INST="r102 r106 r110 rc102 rc104 rc107 r202 r206 r210 rc202 rc204 rc207"
# nome da configuracao | opcoes
CONFIGS=(
  "completo|"
  "sem_ejecao|--eject-budget 0"
  "sem_eliminacao|--elim-tries 0"
  "so_sequencial|--construct seq"
  "so_arrependimento|--construct regret"
)
echo "config,instancia,metodo,semente,custo,veiculos,entregadores,distancia,tempo_total,tempo_melhor,iteracoes,verificacao" > "$OUT"
for cfg in "${CONFIGS[@]}"; do
  name=${cfg%%|*}; opts=${cfg#*|}
  for i in $INST; do
    for s in $(seq 1 "$SEEDS"); do echo "$name $i $s${opts:+ $opts}"; done
  done
done | xargs -P "$JOBS" -L 1 bash -c \
  'n=$0; i=$1; s=$2; shift 2; echo "$n,$(./vrptwmd instances/$i.txt --time '"$TIME"' --seed $s --csv "$@")"' >> "$OUT"
echo "resultados em $OUT"
