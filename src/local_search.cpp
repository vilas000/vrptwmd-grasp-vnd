#include "local_search.hpp"

#include <algorithm>
#include <numeric>

namespace {
constexpr int MAXL = 3;  // tamanho dos vetores por equipe (main garante L <= 3)
}

const char* LocalSearch::name(int k) {
    static const char* names[kNeighborhoods] = {
        "2-opt (intra)", "or-opt (intra)", "swap (intra)", "relocate/shift (entre rotas)",
        "exchange (entre rotas)", "2-opt* (entre rotas)", "eliminacao de rota (equipe)"};
    return names[k];
}

std::vector<int> LocalSearch::shuffledRoutes(const Solution& s) {
    std::vector<int> idx(s.routes.size());
    std::iota(idx.begin(), idx.end(), 0);
    std::shuffle(idx.begin(), idx.end(), rng_);
    return idx;
}

void LocalSearch::segmentOf(const Route& r, int i, int k, Seg* out) const {
    for (int l = 1; l <= in_.L; ++l) {
        Seg s;
        for (int p = i; p < i + k; ++p) s = concat(in_, s, single(in_, r.node(p), l));
        out[l] = s;
    }
}

void LocalSearch::vnd(Solution& s, Clock::time_point deadline) {
    int k = 0;
    while (k < kNeighborhoods) {
        if (Clock::now() >= deadline) return;
        bool imp = false;
        switch (k) {
            case 0: imp = twoOptIntra(s); break;
            case 1: imp = orOptIntra(s); break;
            case 2: imp = swapIntra(s); break;
            case 3: imp = shiftInter(s); break;
            case 4: imp = swapInter(s); break;
            case 5: imp = twoOptStar(s); break;
            case 6: imp = routeElimination(s); break;
        }
        if (imp) {
            s.removeEmpty();
            improvements[k]++;
            k = 0;
        } else {
            ++k;
        }
    }
}

// ---------------------------------------------------------------- dentro da rota

// Limite inferior da variacao de custo de um movimento numa rota que continua nao vazia:
// a equipe pode cair no maximo ate 1, e a distancia muda exatamente dDist.
static inline bool cannotImprove(const Weights& w, double dDist, int crew) {
    return w.p3 * dDist - w.p2 * (crew - 1) >= -EPS;
}

bool LocalSearch::twoOptIntra(Solution& s) {
    const int L = in_.L;
    for (int ri : shuffledRoutes(s)) {
        Route& R = s.routes[ri];
        const int m = R.size();
        if (m < 2) continue;
        const double oldC = routeCost(w_, R);
        for (int i = 1; i < m; ++i) {
            Seg rev[MAXL + 1];
            for (int l = 1; l <= L; ++l) rev[l] = single(in_, R.node(i), l);
            for (int j = i + 1; j <= m; ++j) {
                for (int l = 1; l <= L; ++l) rev[l] = concat(in_, single(in_, R.node(j), l), rev[l]);
                const int a = R.node(i - 1), b = R.node(i), c = R.node(j), d = R.node(j + 1);
                const double dDist = in_.d[a][c] + in_.d[b][d] - in_.d[a][b] - in_.d[c][d];
                if (cannotImprove(w_, dDist, R.crew)) continue;
                const double nc = evalCandidate(in_, w_, 1, [&](int l) {
                    return concat(in_, R.pre[l][i - 1], rev[l], R.suf[l][j + 1]);
                });
                if (nc < oldC - EPS) {
                    std::reverse(R.c.begin() + i - 1, R.c.begin() + j);
                    updateRoute(in_, R);
                    return true;
                }
            }
        }
    }
    return false;
}

bool LocalSearch::orOptIntra(Solution& s) {
    const int L = in_.L;
    for (int ri : shuffledRoutes(s)) {
        Route& R = s.routes[ri];
        const int m = R.size();
        const double oldC = routeCost(w_, R);
        for (int k = 1; k <= 3 && k < m; ++k) {
            for (int i = 1; i + k - 1 <= m; ++i) {
                Seg S[MAXL + 1];
                segmentOf(R, i, k, S);
                const int sf = R.node(i), sl = R.node(i + k - 1);
                const int before = R.node(i - 1), after = R.node(i + k);
                const double removeGain = in_.d[before][sf] + in_.d[sl][after] - in_.d[before][after];

                // Para tras: o bloco entra entre P[p-1] e P[p], com p = i-1, ..., 1.
                Seg mid[MAXL + 1];
                for (int p = i - 1; p >= 1; --p) {
                    for (int l = 1; l <= L; ++l) mid[l] = concat(in_, single(in_, R.node(p), l), mid[l]);
                    const int x = R.node(p - 1), y = R.node(p);
                    const double dDist = in_.d[x][sf] + in_.d[sl][y] - in_.d[x][y] - removeGain;
                    if (cannotImprove(w_, dDist, R.crew)) continue;
                    const double nc = evalCandidate(in_, w_, 1, [&](int l) {
                        return concat(in_, R.pre[l][p - 1], S[l], mid[l], R.suf[l][i + k]);
                    });
                    if (nc < oldC - EPS) {
                        std::vector<int> seg(R.c.begin() + i - 1, R.c.begin() + i - 1 + k);
                        R.c.erase(R.c.begin() + i - 1, R.c.begin() + i - 1 + k);
                        R.c.insert(R.c.begin() + (p - 1), seg.begin(), seg.end());
                        updateRoute(in_, R);
                        return true;
                    }
                }
                // Para frente: o bloco entra entre P[p] e P[p+1], com p = i+k, ..., m.
                for (int l = 1; l <= L; ++l) mid[l] = Seg();
                for (int p = i + k; p <= m; ++p) {
                    for (int l = 1; l <= L; ++l) mid[l] = concat(in_, mid[l], single(in_, R.node(p), l));
                    const int x = R.node(p), y = R.node(p + 1);
                    const double dDist = in_.d[x][sf] + in_.d[sl][y] - in_.d[x][y] - removeGain;
                    if (cannotImprove(w_, dDist, R.crew)) continue;
                    const double nc = evalCandidate(in_, w_, 1, [&](int l) {
                        return concat(in_, R.pre[l][i - 1], mid[l], S[l], R.suf[l][p + 1]);
                    });
                    if (nc < oldC - EPS) {
                        std::vector<int> seg(R.c.begin() + i - 1, R.c.begin() + i - 1 + k);
                        R.c.erase(R.c.begin() + i - 1, R.c.begin() + i - 1 + k);
                        R.c.insert(R.c.begin() + (p - k), seg.begin(), seg.end());
                        updateRoute(in_, R);
                        return true;
                    }
                }
            }
        }
    }
    return false;
}

bool LocalSearch::swapIntra(Solution& s) {
    const int L = in_.L;
    for (int ri : shuffledRoutes(s)) {
        Route& R = s.routes[ri];
        const int m = R.size();
        if (m < 2) continue;
        const double oldC = routeCost(w_, R);
        for (int i = 1; i < m; ++i) {
            Seg mid[MAXL + 1];
            for (int j = i + 1; j <= m; ++j) {
                if (j > i + 1)
                    for (int l = 1; l <= L; ++l) mid[l] = concat(in_, mid[l], single(in_, R.node(j - 1), l));
                const int a = R.node(i - 1), b = R.node(i), c = R.node(j), d = R.node(j + 1);
                double dDist;
                if (j == i + 1) {
                    dDist = in_.d[a][c] + in_.d[b][d] - in_.d[a][b] - in_.d[c][d];
                } else {
                    const int b2 = R.node(i + 1), c0 = R.node(j - 1);
                    dDist = in_.d[a][c] + in_.d[c][b2] + in_.d[c0][b] + in_.d[b][d] -
                            in_.d[a][b] - in_.d[b][b2] - in_.d[c0][c] - in_.d[c][d];
                }
                if (cannotImprove(w_, dDist, R.crew)) continue;
                const double nc = evalCandidate(in_, w_, 1, [&](int l) {
                    Seg t = concat(in_, R.pre[l][i - 1], single(in_, c, l), mid[l]);
                    return concat(in_, t, single(in_, b, l), R.suf[l][j + 1]);
                });
                if (nc < oldC - EPS) {
                    std::swap(R.c[i - 1], R.c[j - 1]);
                    updateRoute(in_, R);
                    return true;
                }
            }
        }
    }
    return false;
}

// ---------------------------------------------------------------- entre rotas

bool LocalSearch::shiftInter(Solution& s) {
    const std::vector<int> order = shuffledRoutes(s);
    for (int ai : order) {
        Route& A = s.routes[ai];
        const int mA = A.size();
        const double costA = routeCost(w_, A);
        for (int k = 1; k <= 3 && k <= mA; ++k) {
            for (int i = 1; i + k - 1 <= mA; ++i) {
                Seg S[MAXL + 1];
                segmentOf(A, i, k, S);
                const int sf = A.node(i), sl = A.node(i + k - 1);
                double newA = 0.0;  // se o bloco e a rota inteira, a rota some (custo 0)
                if (k < mA) {
                    newA = evalCandidate(in_, w_, 1, [&](int l) {
                        return concat(in_, A.pre[l][i - 1], A.suf[l][i + k]);
                    });
                    if (newA == INF) continue;
                }
                const double gainA = newA - costA;
                for (int bi : order) {
                    if (bi == ai) continue;
                    Route& B = s.routes[bi];
                    if (B.load + S[1].load > in_.Q) continue;
                    const int mB = B.size();
                    const double costB = routeCost(w_, B);
                    for (int j = 0; j <= mB; ++j) {
                        const int x = B.node(j), y = B.node(j + 1);
                        const double inc = in_.d[x][sf] + S[1].dist + in_.d[sl][y] - in_.d[x][y];
                        // em B a equipe nao diminui e a distancia cresce exatamente inc
                        if (gainA + w_.p3 * inc >= -EPS) continue;
                        const double nb = evalCandidate(in_, w_, B.crew, [&](int l) {
                            return concat(in_, B.pre[l][j], S[l], B.suf[l][j + 1]);
                        });
                        if (nb == INF) continue;
                        if (gainA + nb - costB < -EPS) {
                            std::vector<int> seg(A.c.begin() + i - 1, A.c.begin() + i - 1 + k);
                            A.c.erase(A.c.begin() + i - 1, A.c.begin() + i - 1 + k);
                            B.c.insert(B.c.begin() + j, seg.begin(), seg.end());
                            updateRoute(in_, A);
                            updateRoute(in_, B);
                            return true;
                        }
                    }
                }
            }
        }
    }
    return false;
}

bool LocalSearch::swapInter(Solution& s) {
    // (1,1) e (2,2) sao simetricos: basta A antes de B. (2,1) com todos os pares
    // ordenados cobre tambem (1,2).
    static const int K[3][2] = {{1, 1}, {2, 1}, {2, 2}};
    const std::vector<int> order = shuffledRoutes(s);
    const int nr = static_cast<int>(order.size());
    for (int mv = 0; mv < 3; ++mv) {
        const int k1 = K[mv][0], k2 = K[mv][1];
        const bool symmetric = (k1 == k2);
        for (int pa = 0; pa < nr; ++pa) {
            for (int pb = symmetric ? pa + 1 : 0; pb < nr; ++pb) {
                if (pa == pb) continue;
                Route& A = s.routes[order[pa]];
                Route& B = s.routes[order[pb]];
                const int mA = A.size(), mB = B.size();
                if (mA < k1 || mB < k2) continue;
                const double costA = routeCost(w_, A), costB = routeCost(w_, B);
                for (int i = 1; i + k1 - 1 <= mA; ++i) {
                    Seg SA[MAXL + 1];
                    segmentOf(A, i, k1, SA);
                    const int a0 = A.node(i - 1), a1 = A.node(i + k1);
                    const double oldA = in_.d[a0][SA[1].first] + SA[1].dist + in_.d[SA[1].last][a1];
                    for (int j = 1; j + k2 - 1 <= mB; ++j) {
                        const int b0 = B.node(j - 1), b1 = B.node(j + k2);
                        const int sbf = B.node(j), sbl = B.node(j + k2 - 1);
                        int loadSB = 0;
                        for (int p = j; p < j + k2; ++p) loadSB += in_.q[B.node(p)];
                        if (A.load - SA[1].load + loadSB > in_.Q) continue;
                        if (B.load - loadSB + SA[1].load > in_.Q) continue;
                        double distSB = 0;
                        for (int p = j; p < j + k2 - 1; ++p) distSB += in_.d[B.node(p)][B.node(p + 1)];
                        const double oldB = in_.d[b0][sbf] + distSB + in_.d[sbl][b1];
                        const double dA = in_.d[a0][sbf] + distSB + in_.d[sbl][a1] - oldA;
                        const double dB = in_.d[b0][SA[1].first] + SA[1].dist + in_.d[SA[1].last][b1] - oldB;
                        if (w_.p3 * (dA + dB) - w_.p2 * (A.crew - 1) - w_.p2 * (B.crew - 1) >= -EPS) continue;
                        Seg SB[MAXL + 1];
                        segmentOf(B, j, k2, SB);
                        const double nA = evalCandidate(in_, w_, 1, [&](int l) {
                            return concat(in_, A.pre[l][i - 1], SB[l], A.suf[l][i + k1]);
                        });
                        if (nA == INF) continue;
                        const double nB = evalCandidate(in_, w_, 1, [&](int l) {
                            return concat(in_, B.pre[l][j - 1], SA[l], B.suf[l][j + k2]);
                        });
                        if (nB == INF) continue;
                        if (nA + nB < costA + costB - EPS) {
                            std::vector<int> segA(A.c.begin() + i - 1, A.c.begin() + i - 1 + k1);
                            std::vector<int> segB(B.c.begin() + j - 1, B.c.begin() + j - 1 + k2);
                            A.c.erase(A.c.begin() + i - 1, A.c.begin() + i - 1 + k1);
                            A.c.insert(A.c.begin() + i - 1, segB.begin(), segB.end());
                            B.c.erase(B.c.begin() + j - 1, B.c.begin() + j - 1 + k2);
                            B.c.insert(B.c.begin() + j - 1, segA.begin(), segA.end());
                            updateRoute(in_, A);
                            updateRoute(in_, B);
                            return true;
                        }
                    }
                }
            }
        }
    }
    return false;
}

bool LocalSearch::twoOptStar(Solution& s) {
    const std::vector<int> order = shuffledRoutes(s);
    const int nr = static_cast<int>(order.size());
    for (int pa = 0; pa < nr; ++pa) {
        for (int pb = pa + 1; pb < nr; ++pb) {
            Route& A = s.routes[order[pa]];
            Route& B = s.routes[order[pb]];
            const int mA = A.size(), mB = B.size();
            const double oldC = routeCost(w_, A) + routeCost(w_, B);
            for (int i = 0; i <= mA; ++i) {
                for (int j = 0; j <= mB; ++j) {
                    if ((i == mA && j == mB) || (i == 0 && j == 0)) continue;  // nada muda
                    const int cntA = i + (mB - j), cntB = j + (mA - i);
                    if (A.pre[1][i].load + B.suf[1][j + 1].load > in_.Q) continue;
                    if (B.pre[1][j].load + A.suf[1][i + 1].load > in_.Q) continue;
                    const int ai = A.node(i), ai1 = A.node(i + 1), bj = B.node(j), bj1 = B.node(j + 1);
                    const double dDist = in_.d[ai][bj1] + in_.d[bj][ai1] - in_.d[ai][ai1] - in_.d[bj][bj1];
                    if (cntA > 0 && cntB > 0 &&
                        w_.p3 * dDist - w_.p2 * (A.crew - 1) - w_.p2 * (B.crew - 1) >= -EPS)
                        continue;
                    double nA = 0.0, nB = 0.0;
                    if (cntA > 0) {
                        nA = evalCandidate(in_, w_, 1, [&](int l) { return concat(in_, A.pre[l][i], B.suf[l][j + 1]); });
                        if (nA == INF) continue;
                    }
                    if (cntB > 0) {
                        nB = evalCandidate(in_, w_, 1, [&](int l) { return concat(in_, B.pre[l][j], A.suf[l][i + 1]); });
                        if (nB == INF) continue;
                    }
                    if (nA + nB < oldC - EPS) {
                        std::vector<int> newA(A.c.begin(), A.c.begin() + i);
                        newA.insert(newA.end(), B.c.begin() + j, B.c.end());
                        std::vector<int> newB(B.c.begin(), B.c.begin() + j);
                        newB.insert(newB.end(), A.c.begin() + i, A.c.end());
                        A.c = std::move(newA);
                        B.c = std::move(newB);
                        updateRoute(in_, A);
                        updateRoute(in_, B);
                        return true;
                    }
                }
            }
        }
    }
    return false;
}

// ---------------------------------------------------------------- equipe / veiculo

// Melhor insercao viavel de u em alguma rota de t (menor aumento de custo, equipe ajustada).
bool LocalSearch::bestInsertion(Solution& t, int u) {
    double bestDelta = INF;
    int br = -1, bj = -1;
    for (int k = 0; k < (int)t.routes.size(); ++k) {
        Route& T = t.routes[k];
        if (T.load + in_.q[u] > in_.Q) continue;
        const double cT = routeCost(w_, T);
        for (int j = 0; j <= T.size(); ++j) {
            const int x = T.node(j), y = T.node(j + 1);
            const double inc = in_.d[x][u] + in_.d[u][y] - in_.d[x][y];
            if (w_.p3 * inc >= bestDelta) continue;
            const double nc = evalCandidate(in_, w_, T.crew, [&](int l) {
                return concat(in_, T.pre[l][j], single(in_, u, l), T.suf[l][j + 1]);
            });
            if (nc == INF) continue;
            if (nc - cT < bestDelta) { bestDelta = nc - cT; br = k; bj = j; }
        }
    }
    if (br < 0) return false;
    t.routes[br].c.insert(t.routes[br].c.begin() + bj, u);
    updateRoute(in_, t.routes[br]);
    return true;
}

// Insercao com ejecao: coloca u numa rota retirando uma parada v dela, escolhendo o par
// (rota, v, posicao) viavel com a equipe maxima que tenha o menor contador de ejecao de v
// (desempate pelo menor aumento de distancia). Devolve v (ou -1 se nada for viavel).
int LocalSearch::insertWithEjection(Solution& t, int u, const std::vector<int>& penalty) {
    const int L = in_.L;
    const Seg su = single(in_, u, L);
    long bestPen = std::numeric_limits<long>::max();
    double bestInc = INF;
    int br = -1, bv = -1, bj = -1;  // bj = indice em c (0-based) onde u entra depois de remover v
    for (int k = 0; k < (int)t.routes.size(); ++k) {
        const Route& T = t.routes[k];
        const int m = T.size();
        for (int pv = 1; pv <= m; ++pv) {
            const int v = T.node(pv);
            if (T.load - in_.q[v] + in_.q[u] > in_.Q) continue;
            if (penalty[v] > bestPen) continue;
            const double removeGain = in_.d[T.node(pv - 1)][v] + in_.d[v][T.node(pv + 1)] -
                                      in_.d[T.node(pv - 1)][T.node(pv + 1)];
            // u antes do buraco de v: entre P[j] e P[j+1], j = pv-1 ... 0
            Seg mid;
            for (int j = pv - 1; j >= 0; --j) {
                if (j < pv - 1) mid = concat(in_, single(in_, T.node(j + 1), L), mid);
                const int x = T.node(j), y = (j == pv - 1) ? T.node(pv + 1) : T.node(j + 1);
                const double inc = in_.d[x][u] + in_.d[u][y] - in_.d[x][y] - removeGain;
                if (penalty[v] == bestPen && inc >= bestInc) continue;
                const Seg full = concat(in_, T.pre[L][j], su, mid, T.suf[L][pv + 1]);
                if (full.TW > EPS) continue;
                bestPen = penalty[v]; bestInc = inc; br = k; bv = pv; bj = j;  // u vai para c[j]
            }
            // u depois do buraco de v: entre P[j] e P[j+1], j = pv+1 ... m
            Seg mid2;
            for (int j = pv + 1; j <= m; ++j) {
                mid2 = concat(in_, mid2, single(in_, T.node(j), L));
                const int x = T.node(j), y = T.node(j + 1);
                const double inc = in_.d[x][u] + in_.d[u][y] - in_.d[x][y] - removeGain;
                if (penalty[v] == bestPen && inc >= bestInc) continue;
                const Seg full = concat(in_, T.pre[L][pv - 1], mid2, su, T.suf[L][j + 1]);
                if (full.TW > EPS) continue;
                bestPen = penalty[v]; bestInc = inc; br = k; bv = pv; bj = j - 1;  // apos remover v
            }
        }
    }
    if (br < 0) return -1;
    Route& T = t.routes[br];
    const int v = T.node(bv);
    T.c.erase(T.c.begin() + (bv - 1));
    T.c.insert(T.c.begin() + bj, u);
    updateRoute(in_, T);
    return v;
}

bool LocalSearch::routeElimination(Solution& s) {
    if (s.routes.size() < 2) return false;
    const double oldTotal = s.cost(w_);

    // Tenta esvaziar as rotas com menos paradas (as elimTries menores).
    std::vector<int> order = shuffledRoutes(s);
    std::stable_sort(order.begin(), order.end(),
                     [&](int x, int y) { return s.routes[x].size() < s.routes[y].size(); });
    if ((int)order.size() > elimTries) order.resize(elimTries);

    std::vector<int> penalty(in_.n + 1, 0);
    for (int ri : order) {
        Solution t;
        t.routes.reserve(s.routes.size() - 1);
        for (int k = 0; k < (int)s.routes.size(); ++k)
            if (k != ri) t.routes.push_back(s.routes[k]);

        // Fila de paradas a reinserir: as de janela mais apertada saem primeiro.
        std::vector<int> pool = s.routes[ri].c;
        std::sort(pool.begin(), pool.end(), [&](int x, int y) { return in_.b[x] > in_.b[y]; });
        std::fill(penalty.begin(), penalty.end(), 0);
        long budget = ejectionBudget;
        bool ok = true;
        while (!pool.empty()) {
            const int u = pool.back();
            pool.pop_back();
            if (bestInsertion(t, u)) continue;
            if (budget-- <= 0) { ok = false; break; }
            ++penalty[u];
            const int v = insertWithEjection(t, u, penalty);
            if (v < 0) { ok = false; break; }
            pool.push_back(v);
        }
        if (ok) {
            t.removeEmpty();
            if (t.cost(w_) < oldTotal - EPS) {
                s = std::move(t);
                return true;
            }
        }
    }
    return false;
}
