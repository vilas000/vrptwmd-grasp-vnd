#include "constructive.hpp"

#include <algorithm>
#include <tuple>

Solution greedyRandomizedInsertion(const Instance& in, double alpha, std::mt19937& rng) {
    Solution sol;
    std::vector<char> free(in.n + 1, 1);
    free[0] = 0;
    int remaining = in.n;
    const int L = in.L;

    struct Cand { int u, pos; double cost; };
    std::vector<Cand> cands;
    std::vector<int> pool;

    while (remaining > 0) {
        // Semente: LRC sobre a distancia ao deposito (prefere as mais distantes).
        double dmax = -INF, dmin = INF;
        for (int u = 1; u <= in.n; ++u)
            if (free[u]) { dmax = std::max(dmax, in.d[0][u]); dmin = std::min(dmin, in.d[0][u]); }
        const double thr = dmax - alpha * (dmax - dmin);
        pool.clear();
        for (int u = 1; u <= in.n; ++u)
            if (free[u] && in.d[0][u] >= thr - EPS) pool.push_back(u);
        const int seed = pool[std::uniform_int_distribution<int>(0, (int)pool.size() - 1)(rng)];

        Route r;
        r.c.push_back(seed);
        updateRoute(in, r);
        free[seed] = 0;
        --remaining;

        while (remaining > 0) {
            cands.clear();
            const int m = r.size();
            for (int u = 1; u <= in.n; ++u) {
                if (!free[u] || r.load + in.q[u] > in.Q) continue;
                double best = INF;
                int bestPos = -1;
                const Seg su = single(in, u, L);
                for (int j = 0; j <= m; ++j) {
                    const int pj = r.node(j), pn = r.node(j + 1);
                    const double inc = in.d[pj][u] + in.d[u][pn] - in.d[pj][pn];
                    if (inc >= best) continue;
                    const Seg s = concat(in, r.pre[L][j], su, r.suf[L][j + 1]);
                    if (s.TW > EPS) continue;
                    best = inc;
                    bestPos = j;
                }
                if (bestPos >= 0) cands.push_back({u, bestPos, best});
            }
            if (cands.empty()) break;  // nenhuma parada cabe: fecha a rota

            double cmin = INF, cmax = -INF;
            for (const auto& c : cands) { cmin = std::min(cmin, c.cost); cmax = std::max(cmax, c.cost); }
            const double cthr = cmin + alpha * (cmax - cmin);
            pool.clear();
            for (int k = 0; k < (int)cands.size(); ++k)
                if (cands[k].cost <= cthr + EPS) pool.push_back(k);
            const Cand& pick = cands[pool[std::uniform_int_distribution<int>(0, (int)pool.size() - 1)(rng)]];

            r.c.insert(r.c.begin() + pick.pos, pick.u);
            updateRoute(in, r);
            free[pick.u] = 0;
            --remaining;
        }
        sol.routes.push_back(std::move(r));
    }
    return sol;
}

Solution parallelRegretInsertion(const Instance& in, int routes, double alpha, std::mt19937& rng) {
    const int L = in.L;
    Solution sol;
    std::vector<char> free(in.n + 1, 1);
    free[0] = 0;
    int remaining = in.n;

    // Sementes: a primeira entre as mais distantes do deposito; as seguintes maximizam a
    // menor distancia as sementes ja escolhidas (com LRC alpha).
    auto openRoute = [&](int u) {
        Route r;
        r.c.push_back(u);
        updateRoute(in, r);
        sol.routes.push_back(std::move(r));
        free[u] = 0;
        --remaining;
    };
    std::vector<int> pool;
    std::vector<double> score(in.n + 1);
    routes = std::max(1, std::min(routes, in.n));
    for (int k = 0; k < routes; ++k) {
        double smax = -INF, smin = INF;
        for (int u = 1; u <= in.n; ++u) {
            if (!free[u]) continue;
            double sc = in.d[0][u];
            for (const auto& r : sol.routes) sc = std::min(sc, in.d[r.c[0]][u]);
            score[u] = sc;
            smax = std::max(smax, sc);
            smin = std::min(smin, sc);
        }
        const double thr = smax - alpha * (smax - smin);
        pool.clear();
        for (int u = 1; u <= in.n; ++u)
            if (free[u] && score[u] >= thr - EPS) pool.push_back(u);
        openRoute(pool[std::uniform_int_distribution<int>(0, (int)pool.size() - 1)(rng)]);
    }

    struct Cand { int u, route, pos; double regret, cost; };
    std::vector<Cand> cands;
    while (remaining > 0) {
        cands.clear();
        int stuck = -1;  // parada sem insercao viavel em nenhuma rota
        for (int u = 1; u <= in.n && stuck < 0; ++u) {
            if (!free[u]) continue;
            const Seg su = single(in, u, L);
            double best1 = INF, best2 = INF;
            int br = -1, bp = -1;
            for (int k = 0; k < (int)sol.routes.size(); ++k) {
                const Route& r = sol.routes[k];
                if (r.load + in.q[u] > in.Q) continue;
                double bestHere = INF;
                int posHere = -1;
                for (int j = 0; j <= r.size(); ++j) {
                    const int pj = r.node(j), pn = r.node(j + 1);
                    const double inc = in.d[pj][u] + in.d[u][pn] - in.d[pj][pn];
                    if (inc >= bestHere) continue;
                    if (concat(in, r.pre[L][j], su, r.suf[L][j + 1]).TW > EPS) continue;
                    bestHere = inc;
                    posHere = j;
                }
                if (posHere < 0) continue;
                if (bestHere < best1) { best2 = best1; best1 = bestHere; br = k; bp = posHere; }
                else if (bestHere < best2) best2 = bestHere;
            }
            if (br < 0) { stuck = u; break; }
            const double regret = (best2 == INF) ? 1e9 : best2 - best1;  // so uma rota serve: urgente
            cands.push_back({u, br, bp, regret, best1});
        }
        if (stuck >= 0) { openRoute(stuck); continue; }

        double rmin = INF, rmax = -INF;
        for (const auto& c : cands) { rmin = std::min(rmin, c.regret); rmax = std::max(rmax, c.regret); }
        const double thr = rmax - alpha * (rmax - rmin);
        pool.clear();
        for (int k = 0; k < (int)cands.size(); ++k)
            if (cands[k].regret >= thr - EPS) pool.push_back(k);
        const Cand& pick = cands[pool[std::uniform_int_distribution<int>(0, (int)pool.size() - 1)(rng)]];
        Route& r = sol.routes[pick.route];
        r.c.insert(r.c.begin() + pick.pos, pick.u);
        updateRoute(in, r);
        free[pick.u] = 0;
        --remaining;
    }
    return sol;
}

Solution clarkeWright(const Instance& in) {
    const int L = in.L;
    std::vector<Route> routes(in.n + 1);
    std::vector<int> owner(in.n + 1, 0);
    for (int u = 1; u <= in.n; ++u) {
        routes[u].c = {u};
        updateRoute(in, routes[u]);
        owner[u] = u;
    }

    std::vector<std::tuple<double, int, int>> sav;
    sav.reserve((size_t)in.n * in.n);
    for (int i = 1; i <= in.n; ++i)
        for (int j = 1; j <= in.n; ++j)
            if (i != j) {
                const double s = in.d[i][0] + in.d[0][j] - in.d[i][j];
                if (s > 0) sav.emplace_back(s, i, j);
            }
    std::sort(sav.begin(), sav.end(), [](const auto& A, const auto& B) { return std::get<0>(A) > std::get<0>(B); });

    for (const auto& [s, i, j] : sav) {
        const int ri = owner[i], rj = owner[j];
        if (ri == rj) continue;
        Route& A = routes[ri];
        Route& B = routes[rj];
        if (A.c.back() != i || B.c.front() != j) continue;
        if (A.load + B.load > in.Q) continue;
        // rota unida = (0, A..., i) + (j, B..., 0), avaliada com a equipe maxima
        const Seg full = concat(in, A.pre[L][A.size()], B.suf[L][1]);
        if (full.TW > EPS) continue;
        A.c.insert(A.c.end(), B.c.begin(), B.c.end());
        for (int u : B.c) owner[u] = ri;
        B.c.clear();
        updateRoute(in, A);
        updateRoute(in, B);
    }

    Solution sol;
    for (auto& r : routes)
        if (!r.c.empty()) sol.routes.push_back(std::move(r));
    return sol;
}
