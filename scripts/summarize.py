#!/usr/bin/env python3
"""Resume os experimentos e compara com a literatura (Alvarez & Munari, 2016).

Uso:
  python3 scripts/summarize.py --runs results/grasp_t60.csv \
      --constructives results/constructives.csv --out results/resumo_t60.md

Gera um relatorio em Markdown com:
  1. Comparacao por classe com o melhor de 5 execucoes da literatura (Tabela 3 do artigo);
  2. Comparacao por classe com a media de 5 execucoes (Tabela 4);
  3. Comparacao por instancia na classe R1 (Tabela 5);
  4. Resultados do GRASP + VND por instancia (todas as 56);
  5. Comparacao dos construtivos, com e sem VND.
Tambem grava um CSV por instancia ao lado do relatorio.
"""
import argparse
import csv
import os
import re
import statistics as st
from collections import defaultdict

ORDEM = ["R1", "RC1", "C1", "R2", "RC2", "C2"]
P1, P2, P3 = 1.0, 0.1, 0.0001


def classe(nome):
    m = re.match(r"([A-Za-z]+)(\d)", nome)
    return (m.group(1) + m.group(2)).upper()


def custo(v, e, d):
    return P1 * v + P2 * e + P3 * d


def ler_csv(caminho):
    with open(caminho, newline="") as f:
        return list(csv.DictReader(f))


def fmt(x, casas=2):
    return f"{x:.{casas}f}"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--runs", required=True)
    ap.add_argument("--constructives")
    ap.add_argument("--lit", default="data/literature")
    ap.add_argument("--out", required=True)
    a = ap.parse_args()

    runs = [r for r in ler_csv(a.runs) if r.get("instancia")]
    invalidas = [r for r in runs if r["verificacao"] != "viavel"]
    por_inst = defaultdict(list)
    for r in runs:
        por_inst[r["instancia"].upper()].append(r)

    # ---------------------------------------------------------------- por instancia
    linhas = []
    for nome in sorted(por_inst, key=lambda n: (ORDEM.index(classe(n)), n)):
        rs = por_inst[nome]
        cs = [float(r["custo"]) for r in rs]
        best = min(rs, key=lambda r: float(r["custo"]))
        linhas.append({
            "instancia": nome,
            "classe": classe(nome),
            "execucoes": len(rs),
            "melhor_custo": float(best["custo"]),
            "melhor_V": int(best["veiculos"]),
            "melhor_E": int(best["entregadores"]),
            "melhor_D": float(best["distancia"]),
            "media_custo": st.mean(cs),
            "dp_custo": st.pstdev(cs) if len(cs) > 1 else 0.0,
            "media_V": st.mean(int(r["veiculos"]) for r in rs),
            "media_E": st.mean(int(r["entregadores"]) for r in rs),
            "media_D": st.mean(float(r["distancia"]) for r in rs),
            "media_t_melhor": st.mean(float(r["tempo_melhor"]) for r in rs),
            "media_iter": st.mean(int(r["iteracoes"]) for r in rs),
        })

    base = os.path.splitext(a.out)[0]
    with open(base + "_por_instancia.csv", "w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=list(linhas[0].keys()))
        w.writeheader()
        for l in linhas:
            w.writerow({k: (round(v, 4) if isinstance(v, float) else v) for k, v in l.items()})

    # ---------------------------------------------------------------- por classe
    agg = {}
    for c in ORDEM:
        ls = [l for l in linhas if l["classe"] == c]
        if not ls:
            continue
        agg[c] = {
            "melhor5": {
                "custo": st.mean(l["melhor_custo"] for l in ls),
                "veiculos": st.mean(l["melhor_V"] for l in ls),
                "entregadores": st.mean(l["melhor_E"] for l in ls),
                "distancia": st.mean(l["melhor_D"] for l in ls),
            },
            "media5": {
                "custo": st.mean(l["media_custo"] for l in ls),
                "veiculos": st.mean(l["media_V"] for l in ls),
                "entregadores": st.mean(l["media_E"] for l in ls),
                "distancia": st.mean(l["media_D"] for l in ls),
            },
            "n": len(ls),
        }

    lit = defaultdict(dict)
    lit_path = os.path.join(a.lit, "alvarez_munari_2016_classes.csv")
    if os.path.exists(lit_path):
        for r in ler_csv(lit_path):
            lit[(r["metodo"], r["estatistica"])][r["classe"]] = {
                k: float(r[k]) for k in ("custo", "veiculos", "distancia", "entregadores")}

    out = []
    tempo = runs[0]["tempo_total"] if runs else "?"
    nsem = max(len(v) for v in por_inst.values()) if por_inst else 0
    out.append(f"# Resultados do GRASP + VND ({len(por_inst)} instâncias, {nsem} execuções cada)\n")
    out.append(f"Execuções: {len(runs)}; soluções inviáveis: {len(invalidas)}. "
               f"Tempo por execução: cerca de {float(tempo):.0f} s.\n")
    out.append("Custo = 1·veículos + 0,1·entregadores + 0,0001·distância (Álvarez & Munari, 2016). "
               "Valores por classe são médias sobre as instâncias da classe.\n")

    def tabela_classe(stat, titulo):
        out.append(f"\n## {titulo}\n")
        out.append("| Classe | Método | Custo | Veículos | Entregadores | Distância |")
        out.append("|---|---|---:|---:|---:|---:|")
        for c in ORDEM:
            if c not in agg:
                continue
            for metodo in ("TS-PMR", "ILS", "LNS"):
                v = lit.get((metodo, stat), {}).get(c)
                if v:
                    out.append(f"| {c} | {metodo} | {fmt(v['custo'])} | {fmt(v['veiculos'])} | "
                               f"{fmt(v['entregadores'])} | {fmt(v['distancia'])} |")
            g = agg[c][stat]
            out.append(f"| {c} | **GRASP+VND** | **{fmt(g['custo'])}** | **{fmt(g['veiculos'])}** | "
                       f"**{fmt(g['entregadores'])}** | **{fmt(g['distancia'])}** |")
        # total ponderado pelo numero de instancias
        tot = {}
        for metodo in ("TS-PMR", "ILS", "LNS"):
            d = lit.get((metodo, stat), {})
            if all(c in d for c in agg):
                tot[metodo] = sum(d[c]["custo"] * agg[c]["n"] for c in agg) / sum(agg[c]["n"] for c in agg)
        tot["GRASP+VND"] = sum(agg[c][stat]["custo"] * agg[c]["n"] for c in agg) / sum(agg[c]["n"] for c in agg)
        out.append(f"\nCusto médio nas {sum(agg[c]['n'] for c in agg)} instâncias: " + "; ".join(f"{k} {v:.3f}" for k, v in tot.items()) + ".\n")

    tabela_classe("melhor5", "Por classe: melhor de 5 execuções (Tabela 3 do artigo)")
    tabela_classe("media5", "Por classe: média de 5 execuções (Tabela 4 do artigo)")

    # ---------------------------------------------------------------- R1 por instancia
    r1_path = os.path.join(a.lit, "alvarez_munari_2016_R1.csv")
    if os.path.exists(r1_path):
        r1 = defaultdict(dict)
        for r in ler_csv(r1_path):
            r1[r["instancia"]][r["metodo"]] = r
        out.append("\n## Classe R1 por instância: melhor de 5 execuções (Tabela 5 do artigo)\n")
        out.append("V/E/D = veículos/entregadores/distância. Em negrito, o menor custo da linha.\n")
        out.append("| Instância | TS-PMR | ACO-SR | ILS | LNS | GRASP+VND |")
        out.append("|---|---|---|---|---|---|")
        vit = defaultdict(int)
        for nome in sorted(r1):
            l = next((x for x in linhas if x["instancia"] == nome), None)
            if not l:
                continue
            cel = {}
            for m in ("TS-PMR", "ACO-SR", "ILS", "LNS"):
                x = r1[nome][m]
                cel[m] = (float(x["custo"]), f"{x['custo']} ({x['veiculos']}/{x['entregadores']}/{float(x['distancia']):.0f})")
            cel["GRASP+VND"] = (round(l["melhor_custo"], 2),
                                f"{l['melhor_custo']:.2f} ({l['melhor_V']}/{l['melhor_E']}/{l['melhor_D']:.0f})")
            menor = min(v[0] for v in cel.values())
            linha = [nome]
            for m in ("TS-PMR", "ACO-SR", "ILS", "LNS", "GRASP+VND"):
                val, txt = cel[m]
                linha.append(f"**{txt}**" if val <= menor + 1e-9 else txt)
            out.append("| " + " | ".join(linha) + " |")
            g = cel["GRASP+VND"][0]
            for m in ("TS-PMR", "ACO-SR", "ILS", "LNS"):
                if g < cel[m][0] - 1e-9:
                    vit[(m, "melhor")] += 1
                elif g > cel[m][0] + 1e-9:
                    vit[(m, "pior")] += 1
                else:
                    vit[(m, "empate")] += 1
        out.append("\nGRASP+VND contra cada método nas 12 instâncias R1 (custo arredondado em 2 casas):\n")
        for m in ("TS-PMR", "ACO-SR", "ILS", "LNS"):
            out.append(f"- {m}: melhor em {vit[(m, 'melhor')]}, empate em {vit[(m, 'empate')]}, "
                       f"pior em {vit[(m, 'pior')]}")
        out.append("")

    # ---------------------------------------------------------------- todas as instancias
    out.append("\n## GRASP + VND por instância\n")
    out.append("| Instância | Melhor custo | V | E | D | Custo médio (dp) | V méd. | E méd. | Tempo até a melhor (s) | Iterações |")
    out.append("|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|")
    for l in linhas:
        out.append(f"| {l['instancia']} | {l['melhor_custo']:.4f} | {l['melhor_V']} | {l['melhor_E']} | "
                   f"{l['melhor_D']:.2f} | {l['media_custo']:.4f} ({l['dp_custo']:.4f}) | {l['media_V']:.1f} | "
                   f"{l['media_E']:.1f} | {l['media_t_melhor']:.1f} | {l['media_iter']:.0f} |")

    # ---------------------------------------------------------------- construtivos
    if a.constructives and os.path.exists(a.constructives):
        cons = ler_csv(a.constructives)
        out.append("\n## Construtivos, com e sem VND (média por classe; uma execução por instância)\n")
        out.append("| Classe | Método | Custo | Veículos | Entregadores | Distância |")
        out.append("|---|---|---:|---:|---:|---:|")
        metodos = ["greedy", "greedy+vnd", "regret", "regret+vnd", "cw", "cw+vnd"]
        nomes = {"greedy": "Inserção mais barata", "regret": "Inserção paralela com arrependimento",
                 "cw": "Clarke & Wright"}
        for c in ORDEM:
            for m in metodos:
                rs = [r for r in cons if r["metodo"] == m and classe(r["instancia"]) == c]
                if not rs:
                    continue
                base_nome = nomes[m.replace("+vnd", "")] + (" + VND" if m.endswith("+vnd") else "")
                out.append(f"| {c} | {base_nome} | {st.mean(float(r['custo']) for r in rs):.2f} | "
                           f"{st.mean(int(r['veiculos']) for r in rs):.2f} | "
                           f"{st.mean(int(r['entregadores']) for r in rs):.2f} | "
                           f"{st.mean(float(r['distancia']) for r in rs):.2f} |")
        tot = {}
        for m in metodos:
            rs = [r for r in cons if r["metodo"] == m]
            if rs:
                tot[m] = st.mean(float(r["custo"]) for r in rs)
        n_inst = len({r["instancia"] for r in cons})
        out.append(f"\nCusto médio nas {n_inst} instâncias: " + "; ".join(f"{k} {v:.3f}" for k, v in tot.items()) + ".\n")

    with open(a.out, "w") as f:
        f.write("\n".join(out) + "\n")
    print(f"relatorio em {a.out}; por instancia em {base}_por_instancia.csv")
    if invalidas:
        print(f"ATENCAO: {len(invalidas)} execucoes com solucao inviavel")


if __name__ == "__main__":
    main()
