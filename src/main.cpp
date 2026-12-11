// VRPTWMD: GRASP + VND
// Uso: vrptwmd <instancia> [opcoes]
//   --algo grasp|greedy|regret|cw  metodo (padrao: grasp)
//   --ls vnd|none            busca local apos o construtivo (padrao: vnd)
//   --time S                 limite de tempo do GRASP em segundos (padrao: 60)
//   --iters N                limite de iteracoes do GRASP (padrao: sem limite)
//   --alpha A                alpha fixo da LRC; negativo = sorteado em [0, 0.3] (padrao: -1)
//   --seed S                 semente (padrao: 1)
//   --L N                    maximo de entregadores por veiculo, ate 3 (padrao: 3)
//   --rs R                   taxa de servico por unidade de demanda (padrao: 2)
//   --out arquivo            grava a melhor solucao
//   --csv                    imprime uma linha CSV com o resultado
//   --construct seq|regret|mixed  construtivo do GRASP (padrao: mixed)
//   --elim-tries N           rotas que a eliminacao tenta esvaziar por chamada (padrao: 2)
//   --eject-budget N         ejecoes por tentativa de eliminacao (padrao: 100)
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <string>

#include "constructive.hpp"
#include "grasp.hpp"
#include "local_search.hpp"
#include "solution.hpp"

static void usage() {
    std::fprintf(stderr,
                 "uso: vrptwmd <instancia> [--algo grasp|greedy|regret|cw] [--ls vnd|none] [--time S]\n"
                 "                         [--iters N] [--alpha A] [--seed S] [--L N] [--rs R]\n"
                 "                         [--out arquivo] [--csv] [--elim-tries N] [--eject-budget N]\n");
}

int main(int argc, char** argv) {
    if (argc < 2) { usage(); return 1; }
    std::string path = argv[1], algo = "grasp", ls = "vnd", out;
    GraspParams gp;
    unsigned seed = 1;
    int L = 3;
    double rs = 2.0;
    bool csv = false;

    for (int i = 2; i < argc; ++i) {
        std::string a = argv[i];
        auto next = [&]() -> std::string {
            if (i + 1 >= argc) { usage(); std::exit(1); }
            return argv[++i];
        };
        if (a == "--algo") algo = next();
        else if (a == "--ls") ls = next();
        else if (a == "--time") gp.timeLimit = std::stod(next());
        else if (a == "--iters") gp.maxIter = std::stol(next());
        else if (a == "--alpha") gp.alpha = std::stod(next());
        else if (a == "--seed") seed = static_cast<unsigned>(std::stoul(next()));
        else if (a == "--L") L = std::stoi(next());
        else if (a == "--rs") rs = std::stod(next());
        else if (a == "--out") out = next();
        else if (a == "--csv") csv = true;
        else if (a == "--construct") { std::string c = next(); gp.construct = (c == "regret") ? 1 : (c == "mixed") ? 2 : 0; }
        else if (a == "--elim-tries") gp.elimTries = std::stoi(next());
        else if (a == "--eject-budget") gp.ejectionBudget = std::stol(next());
        else { usage(); return 1; }
    }
    if (L < 1 || L > 3) { std::fprintf(stderr, "--L deve estar entre 1 e 3\n"); return 1; }

    Instance in;
    in.L = L;
    in.rs = rs;
    std::string err;
    if (!in.load(path, err)) { std::fprintf(stderr, "erro: %s\n", err.c_str()); return 1; }

    Weights w;
    std::mt19937 rng(seed);
    const auto t0 = std::chrono::steady_clock::now();
    Solution best;
    double timeToBest = 0;
    long iters = 1;
    std::array<long, LocalSearch::kNeighborhoods> impr{};

    if (algo == "grasp") {
        gp.localSearch = (ls == "vnd");
        GraspResult r = grasp(in, w, gp, rng);
        best = std::move(r.best);
        timeToBest = r.timeToBest;
        iters = r.iterations;
        impr = r.improvements;
    } else if (algo == "greedy" || algo == "cw" || algo == "regret") {
        if (algo == "greedy") {
            best = greedyRandomizedInsertion(in, 0.0, rng);
        } else if (algo == "regret") {
            int demand = 0;
            for (int i = 1; i <= in.n; ++i) demand += in.q[i];
            best = parallelRegretInsertion(in, (demand + in.Q - 1) / in.Q, 0.0, rng);
        } else {
            best = clarkeWright(in);
        }
        if (ls == "vnd") {
            LocalSearch search(in, w, rng);
            search.elimTries = gp.elimTries;
            search.ejectionBudget = gp.ejectionBudget;
            search.vnd(best, std::chrono::steady_clock::now() + std::chrono::hours(1));
            impr = search.improvements;
        }
    } else {
        usage();
        return 1;
    }
    const double total = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    if (algo != "grasp") timeToBest = total;

    std::string msg;
    const bool ok = checkSolution(in, best, msg);
    const std::string label = algo + (ls == "vnd" ? "+vnd" : "");

    if (csv) {
        std::printf("%s,%s,%u,%.4f,%d,%d,%.2f,%.2f,%.2f,%ld,%s\n", in.name.c_str(), label.c_str(), seed,
                    best.cost(w), best.vehicles(), best.deliverymen(), best.distance(), total, timeToBest,
                    iters, ok ? "viavel" : "INVIAVEL");
    } else {
        std::printf("instancia     %s (n=%d, Q=%d, L=%d)\n", in.name.c_str(), in.n, in.Q, in.L);
        std::printf("metodo        %s, semente %u\n", label.c_str(), seed);
        std::printf("custo         %.4f\n", best.cost(w));
        std::printf("veiculos      %d\n", best.vehicles());
        std::printf("entregadores  %d\n", best.deliverymen());
        std::printf("distancia     %.2f\n", best.distance());
        std::printf("tempo         %.2f s (melhor em %.2f s, %ld iteracoes)\n", total, timeToBest, iters);
        std::printf("verificacao   %s\n", msg.c_str());
        if (ls == "vnd") {
            std::printf("melhorias por vizinhanca:\n");
            for (int k = 0; k < LocalSearch::kNeighborhoods; ++k)
                std::printf("  %-32s %ld\n", LocalSearch::name(k), impr[k]);
        }
    }
    if (!out.empty()) writeSolution(out, in, best, w);
    return ok ? 0 : 2;
}
