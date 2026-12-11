#!/usr/bin/env python3
"""Gera as figuras do relatorio (PDF vetorial) a partir dos resultados.

Uso: python3 scripts/report_figures.py
Le results/ e data/literature/ e grava relatorio/figuras/*.pdf.
"""
import csv
import math
import os
import re
import statistics as st
from collections import defaultdict

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FIG = os.path.join(RAIZ, "relatorio", "figuras")
os.makedirs(FIG, exist_ok=True)

# Paleta categorica de referencia (ordem fixa) e tintas de texto.
AZUL, LARANJA, AQUA = "#257de0", "#f47230", "#00b894"
TXT, TXT2, GRADE = "#191919", "#666666", "#e6e6e6"
ORDEM = ["R1", "RC1", "C1", "R2", "RC2", "C2"]

plt.rcParams.update({
    "font.family": "serif",
    "font.size": 9,
    "axes.edgecolor": TXT2,
    "axes.labelcolor": TXT,
    "xtick.color": TXT2,
    "ytick.color": TXT2,
    "axes.spines.top": False,
    "axes.spines.right": False,
    "pdf.fonttype": 42,
})


def ler(caminho):
    with open(os.path.join(RAIZ, caminho), newline="") as f:
        return list(csv.DictReader(f))


def classe(nome):
    m = re.match(r"([A-Za-z]+)(\d)", nome)
    return (m.group(1) + m.group(2)).upper()


def num(x):
    return f"{x:+.1f}".replace(".", ",")


# ------------------------------------------------------------------ dados
lit = defaultdict(dict)
for r in ler("data/literature/alvarez_munari_2016_classes.csv"):
    lit[(r["metodo"], r["estatistica"])][r["classe"]] = {k: float(r[k]) for k in ("custo", "veiculos")}

por_inst = ler("results/resumo_t60_por_instancia.csv")
grasp = {}
for c in ORDEM:
    rs = [r for r in por_inst if r["classe"] == c]
    grasp[c] = {"custo": st.mean(float(r["melhor_custo"]) for r in rs),
                "veiculos": st.mean(float(r["melhor_V"]) for r in rs)}


# ------------------------------------------------------------------ Figura 1
def figura_classes():
    """Diferenca para o ILS, por classe: custo (%) e veiculos (absoluto). Melhor de 5."""
    series = [("GRASP+VND", AZUL, lambda c, k: grasp[c][k]),
              ("LNS", LARANJA, lambda c, k: lit[("LNS", "melhor5")][c][k]),
              ("TS-PMR", AQUA, lambda c, k: lit[("TS-PMR", "melhor5")][c][k])]
    base = lit[("ILS", "melhor5")]
    fig, axes = plt.subplots(1, 2, figsize=(7.2, 2.9))
    largura = 0.26
    for ax, chave, titulo, fmt_rot in (
            (axes[0], "custo", "(a) Custo: diferença para o ILS (%)", lambda v: num(v)),
            (axes[1], "veiculos", "(b) Veículos: diferença para o ILS", lambda v: f"{v:+.2f}".replace(".", ","))):
        for k, (nome, cor, f) in enumerate(series):
            vals = []
            for c in ORDEM:
                b = base[c][chave]
                v = f(c, chave)
                vals.append(100 * (v - b) / b if chave == "custo" else v - b)
            xs = [i + (k - 1) * (largura + 0.02) for i in range(len(ORDEM))]
            ax.bar(xs, vals, largura, color=cor, label=nome, zorder=2, edgecolor="white", linewidth=0.8)
            if nome == "GRASP+VND":
                for x, v in zip(xs, vals):
                    rot = fmt_rot(v)
                    if rot.lstrip("+-") not in ("0,0", "0,00"):
                        ax.annotate(rot, (x, v), xytext=(0, -9 if v < 0 else 3), textcoords="offset points",
                                    ha="center", fontsize=7, color=TXT)
        ax.axhline(0, color=TXT2, linewidth=0.8, zorder=3)
        ax.set_xticks(range(len(ORDEM)))
        ax.set_xticklabels(ORDEM)
        ax.set_title(titulo, fontsize=9, color=TXT, loc="left")
        ax.yaxis.grid(True, color=GRADE, linewidth=0.6, zorder=0)
        ax.set_axisbelow(True)
        ax.tick_params(length=0)
    axes[0].set_ylim(-5.5, 4.5)
    axes[1].set_ylim(-0.32, 0.24)
    axes[1].yaxis.set_major_formatter(matplotlib.ticker.FuncFormatter(lambda v, _: f"{v:.1f}".replace(".", ",")))
    axes[0].yaxis.set_major_formatter(matplotlib.ticker.FuncFormatter(lambda v, _: f"{v:.0f}"))
    h, l = axes[0].get_legend_handles_labels()
    fig.legend(h, l, loc="upper center", ncol=3, frameon=False, bbox_to_anchor=(0.5, 1.02))
    fig.text(0.5, -0.02, "Valores negativos: melhor que o ILS. Melhor de 5 execuções, média por classe.",
             ha="center", fontsize=7.5, color=TXT2)
    fig.tight_layout(rect=(0, 0.02, 1, 0.92))
    fig.savefig(os.path.join(FIG, "comparacao_classes.pdf"), bbox_inches="tight")
    plt.close(fig)


# ------------------------------------------------------------------ Figura 2
def figura_construtivos():
    """Haltere: custo medio nas 56 instancias de cada construtivo, sem e com VND."""
    cons = ler("results/constructives.csv")
    media = defaultdict(list)
    for r in cons:
        media[r["metodo"]].append(float(r["custo"]))
    media = {k: st.mean(v) for k, v in media.items()}
    g_melhor = st.mean(float(r["melhor_custo"]) for r in por_inst)
    g_media = st.mean(float(r["media_custo"]) for r in por_inst)
    nomes = [("cw", "Clarke & Wright"), ("greedy", "Inserção mais barata"), ("regret", "Inserção com arrependimento")]
    fig, ax = plt.subplots(figsize=(6.4, 2.3))
    for y, (k, nome) in enumerate(nomes):
        a, b = media[k], media[k + "+vnd"]
        ax.plot([b, a], [y, y], color=GRADE, linewidth=3, zorder=1, solid_capstyle="round")
        ax.scatter([a], [y], s=46, color=LARANJA, zorder=3, edgecolor="white", linewidth=1.2,
                   label="Construtivo sozinho" if y == 0 else None)
        ax.scatter([b], [y], s=46, color=AZUL, zorder=3, edgecolor="white", linewidth=1.2,
                   label="Construtivo + VND (uma vez)" if y == 0 else None)
        ax.annotate(f"{a:.2f}".replace(".", ","), (a, y), xytext=(7, -3), textcoords="offset points", fontsize=7.5, color=TXT)
        ax.annotate(f"{b:.2f}".replace(".", ","), (b, y), xytext=(0, -12), textcoords="offset points", fontsize=7.5,
                    color=TXT, ha="center")
    ax.axvline(g_media, color=TXT, linewidth=0.9, linestyle=(0, (3, 2)), zorder=2)
    ax.annotate(f"GRASP + VND (média de 5 execuções): {g_media:.2f}".replace(".", ","), (g_media, 2.55),
                xytext=(5, 0), textcoords="offset points", fontsize=7.5, color=TXT, va="center")
    ax.set_yticks(range(len(nomes)))
    ax.set_yticklabels([n for _, n in nomes])
    ax.set_ylim(-0.6, 2.8)
    ax.set_xlim(8.8, 16.4)
    ax.set_xlabel("Custo médio nas 56 instâncias (menor é melhor)")
    ax.xaxis.grid(True, color=GRADE, linewidth=0.6, zorder=0)
    ax.set_axisbelow(True)
    ax.tick_params(length=0)
    ax.spines["left"].set_visible(False)
    ax.legend(loc="upper right", frameon=False, fontsize=7.5, bbox_to_anchor=(1.0, 0.93))
    ax.xaxis.set_major_formatter(matplotlib.ticker.FuncFormatter(lambda v, _: f"{v:.0f}"))
    fig.tight_layout()
    fig.savefig(os.path.join(FIG, "construtivos.pdf"), bbox_inches="tight")
    plt.close(fig)
    return g_melhor, g_media


# ------------------------------------------------------------------ Figura 3
def ler_instancia(caminho):
    pts = {}
    with open(caminho) as f:
        for ln in f:
            p = ln.split()
            if len(p) >= 7 and all(re.fullmatch(r"-?\d+(\.\d+)?", t) for t in p):
                pts[int(p[0])] = (float(p[1]), float(p[2]))
    return pts


def ler_solucao(caminho):
    rotas = []
    with open(caminho) as f:
        for ln in f:
            if ln.startswith("rota"):
                cab, nos = ln.split(":")
                rotas.append((int(cab.split()[3]), [int(t) for t in nos.split()]))
    return rotas


def melhor_solucao(inst):
    rs = [r for r in ler("results/grasp_t60.csv") if r["instancia"] == inst.upper()]
    r = min(rs, key=lambda x: float(x["custo"]))
    return os.path.join(RAIZ, "results", "solutions_t60", f"{inst}_s{r['semente']}.sol"), r


def figura_mapas():
    cores = {1: AQUA, 2: LARANJA, 3: AZUL}
    fig, axes = plt.subplots(1, 2, figsize=(7.2, 3.7))
    presentes = set()
    for ax, inst in zip(axes, ("r110", "r208")):
        pts = ler_instancia(os.path.join(RAIZ, "instances", inst + ".txt"))
        sol, info = melhor_solucao(inst)
        rotas = ler_solucao(sol)
        presentes.update(c for c, _ in rotas)
        for k, (crew, nos) in enumerate(rotas):
            seq = [0] + nos + [0]
            ax.plot([pts[i][0] for i in seq], [pts[i][1] for i in seq], color=cores[crew], linewidth=1.1,
                    zorder=2, alpha=0.95)
            # rotulo da rota no ponto mais distante do deposito
            far = max(nos, key=lambda i: math.dist(pts[i], pts[0]))
            ax.annotate(str(k + 1), pts[far], xytext=(3, 3), textcoords="offset points", fontsize=6.5, color=TXT)
        xs = [pts[i][0] for i in pts if i]
        ys = [pts[i][1] for i in pts if i]
        ax.scatter(xs, ys, s=9, color="white", edgecolor=TXT2, linewidth=0.6, zorder=3)
        ax.scatter([pts[0][0]], [pts[0][1]], s=60, marker="s", color=TXT, zorder=4)
        ax.set_aspect("equal")
        ax.set_xticks([])
        ax.set_yticks([])
        for s in ax.spines.values():
            s.set_visible(False)
        v, e, d = int(info["veiculos"]), int(info["entregadores"]), float(info["distancia"])
        ax.set_title(f"{inst.upper()}: {v} veículos, {e} entregadores, distância {d:.1f}".replace(".", ","),
                     fontsize=8.5, color=TXT)
    eq = sorted(presentes)
    handles = [plt.Line2D([0], [0], color=cores[c], linewidth=2) for c in eq]
    handles.append(plt.Line2D([0], [0], marker="s", color=TXT, linestyle="", markersize=6))
    rot = [f"rota com {c} entregador" + ("es" if c > 1 else "") for c in eq] + ["depósito"]
    fig.legend(handles, rot, loc="lower center", ncol=len(rot), frameon=False, fontsize=7.5)
    fig.tight_layout(rect=(0, 0.06, 1, 1))
    fig.savefig(os.path.join(FIG, "mapas_solucoes.pdf"), bbox_inches="tight")
    plt.close(fig)


# ------------------------------------------------------------------ Figura 4
def figura_ablacao():
    caminho = os.path.join(RAIZ, "results", "ablation_t20.csv")
    if not os.path.exists(caminho):
        return None
    rs = [r for r in ler("results/ablation_t20.csv") if r.get("custo")]
    nomes = [("completo", "Completo"), ("sem_ejecao", "Sem ejeção"), ("sem_eliminacao", "Sem eliminação de rota"),
             ("so_sequencial", "Só inserção sequencial"), ("so_arrependimento", "Só inserção com arrependimento")]
    cls = ["R1", "RC1", "R2", "RC2"]
    media = {}
    for cfg, _ in nomes:
        for c in cls:
            v = [float(r["custo"]) for r in rs if r["config"] == cfg and classe(r["instancia"]) == c]
            media[(cfg, c)] = st.mean(v) if v else float("nan")
    fig, ax = plt.subplots(figsize=(6.4, 2.6))
    largura = 0.2
    variantes = nomes[1:]
    cores = [AZUL, LARANJA, AQUA, "#f2a600"]
    for k, ((cfg, nome), cor) in enumerate(zip(variantes, cores)):
        xs = [i + (k - 1.5) * (largura + 0.015) for i in range(len(cls))]
        vals = [100 * (media[(cfg, c)] - media[("completo", c)]) / media[("completo", c)] for c in cls]
        ax.bar(xs, vals, largura, color=cor, label=nome, zorder=2, edgecolor="white", linewidth=0.8)
        for x, v in zip(xs, vals):
            if num(v).lstrip("+-") == "0,0":
                continue
            ax.annotate(num(v), (x, v), xytext=(0, 3 if v >= 0 else -9), textcoords="offset points", ha="center",
                        fontsize=6.5, color=TXT)
    ax.axhline(0, color=TXT2, linewidth=0.8, zorder=3)
    ax.set_xticks(range(len(cls)))
    ax.set_xticklabels(cls)
    ax.set_ylabel("Custo: diferença para o\nmétodo completo (%)")
    ax.yaxis.grid(True, color=GRADE, linewidth=0.6, zorder=0)
    ax.set_axisbelow(True)
    ax.tick_params(length=0)
    ax.legend(loc="upper center", ncol=2, frameon=False, fontsize=7.5, bbox_to_anchor=(0.5, 1.28))
    ax.yaxis.set_major_formatter(matplotlib.ticker.FuncFormatter(lambda v, _: f"{v:.0f}"))
    fig.tight_layout()
    fig.savefig(os.path.join(FIG, "ablacao.pdf"), bbox_inches="tight")
    plt.close(fig)
    return media


if __name__ == "__main__":
    figura_classes()
    gm = figura_construtivos()
    figura_mapas()
    ab = figura_ablacao()
    print("figuras em", FIG, "| GRASP melhor/medio:", gm, "| ablacao:", "sim" if ab else "ainda nao")
