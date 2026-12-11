#include "grasp.hpp"

#include <chrono>

#include "constructive.hpp"

GraspResult grasp(const Instance& in, const Weights& w, const GraspParams& p, std::mt19937& rng) {
    using Clock = std::chrono::steady_clock;
    const auto start = Clock::now();
    const auto deadline = start + std::chrono::duration_cast<Clock::duration>(
                                      std::chrono::duration<double>(p.timeLimit));
    auto elapsed = [&] { return std::chrono::duration<double>(Clock::now() - start).count(); };

    LocalSearch ls(in, w, rng);
    ls.elimTries = p.elimTries;
    ls.ejectionBudget = p.ejectionBudget;
    std::uniform_real_distribution<double> ualpha(p.alphaMin, p.alphaMax);
    GraspResult res;
    int totalDemand = 0;
    for (int i = 1; i <= in.n; ++i) totalDemand += in.q[i];
    const int lowerBoundVehicles = (totalDemand + in.Q - 1) / in.Q;  // limite pela capacidade
    int bestVehicles = -1;

    while (Clock::now() < deadline && (p.maxIter < 0 || res.iterations < p.maxIter)) {
        const double alpha = p.alpha < 0 ? ualpha(rng) : p.alpha;
        // Fase construtiva
        const bool useRegret = p.construct == 1 || (p.construct == 2 && (res.iterations % 2 == 1));
        Solution s;
        if (useRegret) {
            int target = bestVehicles < 0 ? lowerBoundVehicles : std::max(lowerBoundVehicles, bestVehicles - 1);
            s = parallelRegretInsertion(in, target, alpha, rng);
        } else {
            s = greedyRandomizedInsertion(in, alpha, rng);
        }
        if (res.iterations == 0) res.firstConstructCost = s.cost(w);
        if (p.localSearch) ls.vnd(s, deadline);                  // fase de busca local
        if (res.iterations == 0) res.firstLocalCost = s.cost(w);
        ++res.iterations;

        const double c = s.cost(w);
        if (c < res.bestCost - EPS) {
            res.bestCost = c;
            bestVehicles = s.vehicles();
            res.best = std::move(s);
            res.timeToBest = elapsed();
            res.iterOfBest = res.iterations;
        }
    }
    res.improvements = ls.improvements;
    return res;
}
