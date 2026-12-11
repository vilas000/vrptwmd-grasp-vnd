// Teste de consistencia: compara a avaliacao por segmentos (usada na busca) com a
// simulacao direta no relogio (usada no verificador), em rotas aleatorias.
// Uso: test_segments <instancia> [n_testes]
#include <algorithm>
#include <cstdio>
#include <numeric>
#include <random>
#include <string>

#include "../src/solution.hpp"

// Menor equipe viavel por simulacao direta (0 = nenhuma).
static int simulateMinCrew(const Instance& in, const std::vector<int>& c, double& dist) {
    dist = 0;
    int prev = 0;
    for (int u : c) { dist += in.d[prev][u]; prev = u; }
    dist += in.d[prev][0];
    int load = 0;
    for (int u : c) load += in.q[u];
    if (load > in.Q) return 0;
    for (int l = 1; l <= in.L; ++l) {
        double t = in.a[0];
        prev = 0;
        bool ok = true;
        for (int u : c) {
            t = std::max(in.a[u], t + in.s[l][prev] + in.d[prev][u]);
            if (t > in.b[u] + 1e-6) { ok = false; break; }
            prev = u;
        }
        if (ok && t + in.s[l][prev] + in.d[prev][0] <= in.b[0] + 1e-6) return l;
    }
    return 0;
}

int main(int argc, char** argv) {
    if (argc < 2) { std::fprintf(stderr, "uso: test_segments <instancia> [n]\n"); return 1; }
    Instance in;
    std::string err;
    if (!in.load(argv[1], err)) { std::fprintf(stderr, "erro: %s\n", err.c_str()); return 1; }
    const int tests = argc > 2 ? std::stoi(argv[2]) : 20000;
    std::mt19937 rng(7);
    std::vector<int> all(in.n);
    std::iota(all.begin(), all.end(), 1);

    int mismatches = 0, feasible = 0;
    for (int t = 0; t < tests; ++t) {
        std::shuffle(all.begin(), all.end(), rng);
        // rotas curtas ordenadas pela janela tendem a ser viaveis; misturamos os dois casos
        const int m = 1 + static_cast<int>(rng() % 12);
        std::vector<int> c(all.begin(), all.begin() + m);
        if (rng() % 2) std::sort(c.begin(), c.end(), [&](int x, int y) { return in.a[x] < in.a[y]; });

        Route r;
        r.c = c;
        updateRoute(in, r);
        const int segCrew = (r.crew <= in.L) ? r.crew : 0;
        double dist;
        const int simCrew = simulateMinCrew(in, c, dist);
        if (segCrew != simCrew || std::abs(dist - r.dist) > 1e-6) {
            if (++mismatches <= 5)
                std::printf("divergencia: m=%d seg=%d sim=%d dist %.4f vs %.4f\n", m, segCrew, simCrew, r.dist, dist);
        }
        if (simCrew) ++feasible;

        // Tambem confere uma concatenacao arbitraria prefixo + sufixo (como no 2-opt*).
        if (m >= 2) {
            const int cut = 1 + static_cast<int>(rng() % (m - 1));
            for (int l = 1; l <= in.L; ++l) {
                const Seg a = concat(in, r.pre[l][cut], r.suf[l][cut + 1]);
                const Seg& b = r.pre[l][m + 1];
                if (std::abs(a.TW - b.TW) > 1e-6 || std::abs(a.dist - b.dist) > 1e-6) {
                    if (++mismatches <= 5) std::printf("concat divergente (l=%d)\n", l);
                }
            }
        }
    }
    std::printf("%s: %d testes, %d rotas viaveis, %d divergencias\n", in.name.c_str(), tests, feasible, mismatches);
    return mismatches == 0 ? 0 : 2;
}
