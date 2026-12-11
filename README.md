# VRPTWMD: GRASP + VND

Implementação em C++ de um **GRASP com VND** para o **Problema de Roteamento de Veículos com Janelas
de Tempo e Múltiplos Entregadores** (VRPTWMD), com comparação contra a literatura.

Trabalho Prático da disciplina BCC466 – Técnicas Metaheurísticas para Otimização Combinatória (UFOP).

## O problema

Uma frota de caminhões idênticos (capacidade `Q`) sai de um depósito e atende `n = 100` pontos de
parada. Cada ponto tem demanda `q_i` e uma janela de tempo `[a_i, b_i]` para o início do serviço. Cada
caminhão leva de 1 a `L = 3` entregadores, a mesma equipe do início ao fim da rota. O tempo de serviço
depende da equipe:

```
s_il = min{ 2·q_i , T − max{a_i, d_0i} − d_i0 } / l,   l = 1, 2, 3
```

Chegar antes da janela implica esperar; chegar depois a torna inviável (janela rígida). Toda rota volta
ao depósito até `T = b_0`. Distância e tempo de viagem são euclidianos, sem arredondamento.

Objetivo (Álvarez & Munari, 2016):

```
custo = 1·V + 0,1·E + 0,0001·D
```

com V = veículos, E = entregadores e D = distância total.

## Instâncias

`instances/` traz as 56 instâncias de Pureza, Morabito & Reimann (2012), derivadas das instâncias de
Solomon (1987): classes R1, R2, C1, C2, RC1 e RC2, com 100 pontos de parada. As colunas `S_1`, `S_2` e
`S_3` trazem o tempo de serviço para 1, 2 e 3 entregadores. Elas foram obtidas do material
suplementar disponibilizado pelo grupo do Prof. Pedro Munari (UFSCar).
`tools/check_instances.cpp` confere que todas seguem a fórmula acima (diferença máxima de 0,005, que é
o arredondamento para duas casas). O programa também lê o formato original de Solomon e, nesse caso,
calcula os tempos de serviço pela fórmula.

## Como compilar e rodar

```bash
make                                   # gera ./vrptwmd e ./checker
./vrptwmd instances/r101.txt --time 60 --seed 1 --out r101.sol
./checker instances/r101.txt r101.sol  # verificação independente da solução
```

Principais opções do `vrptwmd`:

| Opção | Padrão | Significado |
|---|---|---|
| `--algo grasp\|greedy\|regret\|cw` | `grasp` | GRASP + VND, ou só um construtivo |
| `--ls vnd\|none` | `vnd` | aplica ou não a busca local |
| `--time S` | 60 | limite de tempo do GRASP (s) |
| `--iters N` | sem limite | limite de iterações do GRASP |
| `--alpha A` | -1 | alpha da LRC; negativo = sorteado em [0; 0,3] a cada iteração |
| `--construct seq\|regret\|mixed` | `mixed` | construtivo usado pelo GRASP |
| `--elim-tries N` / `--eject-budget N` | 2 / 100 | parâmetros da eliminação de rota |
| `--seed S` | 1 | semente |
| `--out arquivo` | — | grava a melhor solução |
| `--csv` | — | imprime uma linha CSV com o resultado |

## Estrutura do código

| Arquivo | Conteúdo |
|---|---|
| `src/instance.*` | leitura das instâncias, distâncias e tempos de serviço por equipe |
| `src/segment.hpp` | concatenação de segmentos com janelas de tempo (Vidal et al., 2013) |
| `src/solution.*` | rota, solução, equipe calculada, custo, verificação e leitura/gravação |
| `src/constructive.*` | construtivos: inserção mais barata, inserção paralela com arrependimento, Clarke & Wright |
| `src/local_search.*` | vizinhanças e VND |
| `src/grasp.*` | laço do GRASP |
| `src/main.cpp` | linha de comando |
| `tools/checker.cpp` | verificador independente (simula as rotas no relógio) |
| `tools/test_segments.cpp` | teste: avaliação por segmentos × simulação direta em rotas aleatórias |
| `tools/check_instances.cpp` | confere os tempos de serviço das instâncias |
| `scripts/` | experimentos, verificação em lote e resumo comparativo |

## Representação e avaliação

- **Solução**: lista de rotas (cada uma é a sequência de pontos visitados) e a equipe de cada rota.
- **Equipe calculada**: a equipe de cada rota é sempre a **menor equipe que a deixa viável**. Mais
  entregadores só encurtam os serviços, então a viabilidade é monótona na equipe e o custo cresce com
  ela. Por isso essa é a equipe ótima para rotas fixas. Toda vizinhança recalcula a equipe das rotas
  que altera, e é assim que os movimentos "adicionar" e "remover entregador" entram na busca.
- **Avaliação em O(1)**: cada rota guarda, para cada tamanho de equipe, os segmentos de prefixo e
  sufixo (duração, atraso, início mais cedo e mais tarde, distância, carga). Um movimento é avaliado
  concatenando pedaços de rotas, sem simular a rota inteira. `tools/test_segments.cpp` confirma que
  essa avaliação coincide com a simulação direta.

## Construtivos

1. **Inserção mais barata sequencial** (`greedy`, e base do GRASP): abre uma rota com equipe máxima,
   com semente entre as paradas mais distantes do depósito, e insere repetidamente a parada de menor
   aumento de distância que mantém a rota viável. A versão do GRASP sorteia na **LRC**: candidatos com
   custo ≤ c_min + α·(c_max − c_min).
2. **Inserção paralela com arrependimento** (`regret`): abre k rotas de uma vez e insere primeiro a
   parada com maior diferença entre a segunda melhor e a melhor rota. No GRASP, k = (veículos da
   melhor solução − 1), para forçar soluções com menos veículos.
3. **Economias de Clarke & Wright** (`cw`): começa com uma rota por parada e une rotas por ordem
   decrescente de economia, se a união for viável.

Ao final de qualquer construtivo, cada rota fica com a menor equipe viável.

## Busca local: VND

Todas as vizinhanças usam primeira melhora e só aceitam soluções viáveis. A ordem do VND é:

| # | Vizinhança | Movimento |
|---|---|---|
| N1 | 2-opt | inverte um trecho de uma rota |
| N2 | Or-opt | move um bloco de 1 a 3 paradas dentro da rota |
| N3 | Swap | troca duas paradas da mesma rota |
| N4 | Relocate / Shift(k,0) | move um bloco de 1 a 3 paradas para outra rota |
| N5 | Exchange | troca blocos (1,1), (2,1), (1,2) ou (2,2) entre duas rotas |
| N6 | 2-opt* | troca os finais de duas rotas |
| N7 | Eliminação de rota | esvazia uma das menores rotas e reinsere suas paradas nas demais, com ejeção |

A **eliminação de rota (N7)** é a vizinhança que reduz veículos. Ela tira as paradas de uma das menores
rotas e as reinsere nas outras, aceitando aumento de equipe. Quando uma parada não cabe em lugar
nenhum, ela entra numa rota retirando outra parada, que volta para a fila de reinserção. A escolha
usa contadores de ejeção para evitar ciclos, inspirada no pool de ejeção de Nagata & Bräysy (2009).
Há um orçamento de ejeções; se ele acaba, nada muda.

Quando uma vizinhança melhora a solução, o VND volta à N1. Ele termina quando nenhuma melhora.

## GRASP

A cada iteração, até o limite de tempo:

1. sorteia α em [0; 0,3];
2. constrói uma solução, alternando a inserção sequencial e a inserção com arrependimento;
3. aplica o VND;
4. guarda a solução se for a melhor.

## Reprodução dos experimentos

```bash
scripts/run_constructives.sh            # construtivos com e sem VND (segundos)
scripts/run_grasp.sh 60 5 2             # 56 instâncias × 5 sementes × 60 s, 2 em paralelo
scripts/verify_solutions.sh results/solutions_t60
python3 scripts/summarize.py --runs results/grasp_t60.csv \
    --constructives results/constructives.csv --out results/resumo_t60.md
```

Para usar o mesmo tempo do artigo de comparação (600 s por execução):
`scripts/run_grasp.sh 600 5 <núcleos>`.

## Resultados

Protocolo: 56 instâncias × 5 sementes × 60 s por execução, num Intel Xeon de 2,1 GHz, um núcleo por
execução. As 280 soluções foram conferidas pelo verificador independente e todas são viáveis. O artigo
de comparação (Álvarez & Munari, 2016) usou 600 s por execução num Intel Core i7 de 3,4 GHz, ou seja,
cerca de 10 vezes mais tempo, numa máquina mais rápida.

Custo médio por classe, melhor de 5 execuções (Tabela 3 do artigo). O menor custo de cada coluna está
em negrito.

| Método | R1 | RC1 | C1 | R2 | RC2 | C2 | Média (56) |
|---|---:|---:|---:|---:|---:|---:|---:|
| TS-PMR (Pureza et al., 2012) | 15.70 | 16.64 | 11.08 | 3.75 | 4.45 | 3.36 | 9.374 |
| ILS (Álvarez & Munari, 2016) | 15.34 | 16.59 | 11.08 | 3.63 | 4.31 | 3.36 | 9.247 |
| LNS (Álvarez & Munari, 2016) | 15.32 | 16.50 | 11.08 | 3.64 | **4.29** | 3.36 | 9.229 |
| **GRASP + VND (este trabalho)** | **15.19** | **16.37** | 11.08 | **3.48** | 4.31 | 3.36 | **9.156** |

Na média de 5 execuções (Tabela 4 do artigo), o padrão se repete: 9.186 do GRASP + VND contra 9.304
do LNS e 9.314 do ILS.

- O ganho vem principalmente de **menos veículos**: R1 11,92 contra 12,08 do LNS; R2 2,73 contra 2,91;
  RC1 12,75 contra 12,88. Na R106, R109 e R110, por exemplo, o GRASP usa um veículo a menos que todos os
  métodos do artigo.
- Nas classes C, os resultados coincidem com os da literatura (C1: 827,64; C2: 587,51 de distância média).
- Na RC2, o resultado empata com o ILS e fica 0,02 acima do LNS no melhor de 5.
- Na classe R1, que é a única com resultados por instância no artigo, o GRASP + VND contra o ILS tem
  5 vitórias, 5 empates e 2 derrotas, e contra o LNS tem 5 vitórias, 6 empates e 1 derrota.
- Os construtivos sozinhos ficam bem atrás: custo médio de 11,52 (inserção mais barata), 10,77
  (arrependimento) e 15,53 (Clarke & Wright). Uma única passada do VND já leva os três para perto
  de 9,72–9,76.

Um estudo de ablação (12 instâncias, 3 sementes, 20 s; `scripts/run_ablation.sh`) mostra que a
eliminação de rota é o componente mais importante. Sem ela, o custo sobe 1,68%; sem a ejeção, sobe
1,39%. Usar só o construtivo com arrependimento foi 0,91% melhor que a alternância padrão.

O relatório completo, em LaTeX e PDF, está em `relatorio/`. As tabelas e figuras são geradas por
`scripts/report_tables.py` e `scripts/report_figures.py`.

Tabelas completas, por instância e por construtivo, estão em `results/resumo_t60.md`. Os dados brutos
estão em `results/grasp_t60.csv` e `results/constructives.csv`, e as soluções em
`results/solutions_t60/`.

## Referências

- Álvarez, A.; Munari, P. (2016). Metaheuristic approaches for the vehicle routing problem with time
  windows and multiple deliverymen. *Gestão & Produção*, 23(2), 279–293.
- Álvarez, A.; Munari, P. (2017). An exact hybrid method for the vehicle routing problem with time
  windows and multiple deliverymen. *Computers & Operations Research*, 83, 1–12.
- Feo, T. A.; Resende, M. G. C. (1995). Greedy randomized adaptive search procedures. *Journal of
  Global Optimization*, 6, 109–133.
- Mladenović, N.; Hansen, P. (1997). Variable neighborhood search. *Computers & Operations Research*,
  24(11), 1097–1100.
- Nagata, Y.; Bräysy, O. (2009). A powerful route minimization heuristic for the vehicle routing
  problem with time windows. *Operations Research Letters*, 37(5), 333–338.
- Pureza, V.; Morabito, R.; Reimann, M. (2012). Vehicle routing with multiple deliverymen: modeling and
  heuristic approaches for the VRPTW. *European Journal of Operational Research*, 218(3), 636–647.
- Solomon, M. M. (1987). Algorithms for the vehicle routing and scheduling problems with time window
  constraints. *Operations Research*, 35(2), 254–265.
- Vidal, T.; Crainic, T. G.; Gendreau, M.; Prins, C. (2013). A hybrid genetic algorithm with adaptive
  diversity management for a large class of vehicle routing problems with time-windows.
  *Computers & Operations Research*, 40(1), 475–489.
