#!/usr/bin/env python3
"""Gera as tabelas do relatorio (LaTeX) diretamente dos CSVs de resultados.

Uso: python3 scripts/report_tables.py
Grava relatorio/tabelas/*.tex e imprime numeros usados no texto.
"""
import csv
import os
import re
import statistics as st
from collections import defaultdict

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TAB = os.path.join(RAIZ, "relatorio", "tabelas")
os.makedirs(TAB, exist_ok=True)
ORDEM = ["R1", "RC1", "C1", "R2", "RC2", "C2"]


def ler(caminho):
    with open(os.path.join(RAIZ, caminho), newline="") as f:
        return list(csv.DictReader(f))


def classe(nome):
    m = re.match(r"([A-Za-z]+)(\d)", nome)
    return (m.group(1) + m.group(2)).upper()


def f(x, casas=2):
    """Numero com virgula decimal."""
    return f"{x:.{casas}f}".replace(".", ",")


def grava(nome, linhas):
    with open(os.path.join(TAB, nome), "w") as fh:
        fh.write("\n".join(linhas) + "\n")


por_inst = ler("results/resumo_t60_por_instancia.csv")
runs = ler("results/grasp_t60.csv")
lit = defaultdict(dict)
for r in ler("data/literature/alvarez_munari_2016_classes.csv"):
    lit[(r["metodo"], r["estatistica"])][r["classe"]] = {k: float(r[k]) for k in
                                                          ("custo", "veiculos", "distancia", "entregadores")}

# ------------------------------------------------------------------ classes x literatura
g = {}
for c in ORDEM:
    rs = [r for r in por_inst if r["classe"] == c]
    g[("melhor5", c)] = {"custo": st.mean(float(r["melhor_custo"]) for r in rs),
                         "veiculos": st.mean(float(r["melhor_V"]) for r in rs),
                         "entregadores": st.mean(float(r["melhor_E"]) for r in rs),
                         "distancia": st.mean(float(r["melhor_D"]) for r in rs)}
    g[("media5", c)] = {"custo": st.mean(float(r["media_custo"]) for r in rs),
                        "veiculos": st.mean(float(r["media_V"]) for r in rs),
                        "entregadores": st.mean(float(r["media_E"]) for r in rs),
                        "distancia": st.mean(float(r["media_D"]) for r in rs)}
n_cls = {c: sum(1 for r in por_inst if r["classe"] == c) for c in ORDEM}

L = []
for c in ORDEM:
    metodos = [("TS-PMR", None), ("ILS", None), ("LNS", None), ("GRASP+VND", "g")]
    linhas_c = []
    for stat in ("melhor5", "media5"):
        pass
    melhores = {}
    for stat in ("melhor5", "media5"):
        vals = [lit[(m, stat)][c]["custo"] for m, _ in metodos[:3]] + [round(g[(stat, c)]["custo"], 2)]
        melhores[stat] = min(vals)
    for k, (m, tag) in enumerate(metodos):
        cel = []
        for stat in ("melhor5", "media5"):
            v = g[(stat, c)] if tag else lit[(m, stat)][c]
            custo = f(v["custo"])
            if round(v["custo"], 2) <= melhores[stat] + 1e-9:
                custo = r"\textbf{" + custo + "}"
            cel += [custo, f(v["veiculos"]), f(v["entregadores"]), f(v["distancia"], 1)]
        nome = r"\textbf{GRASP+VND}" if tag else m
        prefixo = (r"\multirow{4}{*}{" + c + "}") if k == 0 else ""
        L.append(f"{prefixo} & {nome} & " + " & ".join(cel) + r" \\")
    L.append(r"\midrule" if c != ORDEM[-1] else r"\bottomrule")
# total ponderado
tot = []
for m in ("TS-PMR", "ILS", "LNS", "GRASP+VND"):
    cel = []
    for stat in ("melhor5", "media5"):
        if m == "GRASP+VND":
            v = sum(g[(stat, c)]["custo"] * n_cls[c] for c in ORDEM) / 56
        else:
            v = sum(lit[(m, stat)][c]["custo"] * n_cls[c] for c in ORDEM) / 56
        cel.append(v)
    tot.append((m, cel))
grava("classes_corpo.tex", L)
best_tot = [min(t[1][0] for t in tot), min(t[1][1] for t in tot)]
grava("classes_total.tex", [
    " & ".join([r"\multicolumn{2}{l}{Média nas 56 instâncias}"] + [""] * 0) + r" \\"] +
    [f"& {m} & " + (r"\textbf{" + f(v[0], 3) + "}" if abs(v[0] - best_tot[0]) < 1e-9 else f(v[0], 3)) +
     r" & & & & " + (r"\textbf{" + f(v[1], 3) + "}" if abs(v[1] - best_tot[1]) < 1e-9 else f(v[1], 3)) +
     r" & & & \\" for m, v in tot])

# ------------------------------------------------------------------ R1 por instancia
r1 = defaultdict(dict)
for r in ler("data/literature/alvarez_munari_2016_R1.csv"):
    r1[r["instancia"]][r["metodo"]] = r
L = []
placar = defaultdict(lambda: [0, 0, 0])
for nome in sorted(r1):
    l = next(x for x in por_inst if x["instancia"] == nome)
    cel = {}
    for m in ("TS-PMR", "ACO-SR", "ILS", "LNS"):
        x = r1[nome][m]
        cel[m] = (float(x["custo"]), f(float(x["custo"])), f"{x['veiculos']}/{x['entregadores']}")
    gc = round(float(l["melhor_custo"]), 2)
    cel["G"] = (gc, f(gc), f"{l['melhor_V']}/{l['melhor_E']}")
    menor = min(v[0] for v in cel.values())
    partes = [nome]
    for m in ("TS-PMR", "ACO-SR", "ILS", "LNS", "G"):
        val, txt, ve = cel[m]
        txt = r"\textbf{" + txt + "}" if val <= menor + 1e-9 else txt
        partes.append(f"{txt} ({ve})")
    L.append(" & ".join(partes) + r" \\")
    for m in ("TS-PMR", "ACO-SR", "ILS", "LNS"):
        if gc < cel[m][0] - 1e-9:
            placar[m][0] += 1
        elif gc > cel[m][0] + 1e-9:
            placar[m][2] += 1
        else:
            placar[m][1] += 1
grava("r1_corpo.tex", L)
grava("r1_placar.tex", [r"\midrule", r"\multicolumn{6}{l}{GRASP+VND contra cada método (melhor / empate / pior): "
                        + "; ".join(f"{m} {v[0]}/{v[1]}/{v[2]}" for m, v in placar.items()) + r"} \\"])

# ------------------------------------------------------------------ construtivos
cons = ler("results/constructives.csv")
metodos = ["greedy", "greedy+vnd", "regret", "regret+vnd", "cw", "cw+vnd"]
L = []
for c in ORDEM + ["Todas"]:
    linha = [c if c != "Todas" else r"\midrule Todas (56)"]
    for m in metodos:
        rs = [r for r in cons if r["metodo"] == m and (c == "Todas" or classe(r["instancia"]) == c)]
        linha.append(f(st.mean(float(r["custo"]) for r in rs)) + " (" + f(st.mean(int(r["veiculos"]) for r in rs), 1) + ")")
    L.append(" & ".join(linha) + r" \\")
grava("construtivos_corpo.tex", L)

# ------------------------------------------------------------------ todas as instancias
L = []
for l in por_inst:
    L.append(" & ".join([
        l["instancia"], f(float(l["melhor_custo"]), 4), l["melhor_V"], l["melhor_E"], f(float(l["melhor_D"])),
        f(float(l["media_custo"]), 4), f(float(l["dp_custo"]), 4), f(float(l["media_V"]), 1), f(float(l["media_E"]), 1),
        f(float(l["media_t_melhor"]), 1), str(round(float(l["media_iter"])))]) + r" \\")
grava("instancias_corpo.tex", L)

# ------------------------------------------------------------------ ablacao
ab_path = os.path.join(RAIZ, "results", "ablation_t20.csv")
if os.path.exists(ab_path):
    ab = [r for r in ler("results/ablation_t20.csv") if r.get("custo")]
ab_completa = os.path.exists(ab_path) and len(ab) == 180
if ab_completa:
    cfgs = [("completo", "Completo (padrão)"), ("sem_ejecao", "Sem ejeção na eliminação de rota"),
            ("sem_eliminacao", "Sem eliminação de rota (N7)"), ("so_sequencial", "Só inserção sequencial"),
            ("so_arrependimento", "Só inserção com arrependimento")]
    cls = ["R1", "RC1", "R2", "RC2"]
    base = {c: st.mean(float(r["custo"]) for r in ab if r["config"] == "completo" and classe(r["instancia"]) == c)
            for c in cls}
    base_tot = st.mean(float(r["custo"]) for r in ab if r["config"] == "completo")
    L = []
    for cfg, nome in cfgs:
        rs = [r for r in ab if r["config"] == cfg]
        if not rs:
            continue
        cel = [nome]
        for c in cls:
            v = st.mean(float(r["custo"]) for r in rs if classe(r["instancia"]) == c)
            cel.append(f(v, 3))
        v_tot = st.mean(float(r["custo"]) for r in rs)
        cel.append(f(v_tot, 3))
        cel.append(f(st.mean(int(r["veiculos"]) for r in rs), 2))
        cel.append("---" if cfg == "completo" else f"{100 * (v_tot - base_tot) / base_tot:+.2f}".replace(".", ",") + r"\%")
        cel.append(str(len(rs)))
        L.append(" & ".join(cel) + r" \\")
    grava("ablacao_corpo.tex", L)
    print("ablacao: execucoes", len(ab), "invalidas", sum(1 for r in ab if r["verificacao"] != "viavel"))

# ------------------------------------------------------------------ numeros para o texto
print("total melhor5/media5:", [(m, round(v[0], 3), round(v[1], 3)) for m, v in tot])
print("placar R1:", dict(placar))
print("dp medio:", round(st.mean(float(l["dp_custo"]) for l in por_inst), 4),
      "t_melhor medio:", round(st.mean(float(l["media_t_melhor"]) for l in por_inst), 1),
      "iter medio:", round(st.mean(float(l["media_iter"]) for l in por_inst)))
nv = sum(1 for l in por_inst if float(l["media_V"]) == float(l["melhor_V"]))
print("instancias com mesmo V em todas as sementes:", nv, "de", len(por_inst))
