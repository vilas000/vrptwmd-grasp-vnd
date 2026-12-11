// GRASP (Greedy Randomized Adaptive Search Procedure) com VND como busca local.
#pragma once
#include <array>
#include <random>

#include "local_search.hpp"
#include "solution.hpp"

struct GraspParams {
    double alpha = -1.0;      // < 0: sorteia alpha em [alphaMin, alphaMax] a cada iteracao
    double alphaMin = 0.0;
    double alphaMax = 0.3;
    double timeLimit = 60.0;  // segundos
    long maxIter = -1;        // < 0: sem limite de iteracoes
    bool localSearch = true;  // false: so o construtivo (multi-start sem busca local)
    int elimTries = 2;        // rotas que a eliminacao tenta esvaziar por chamada
    long ejectionBudget = 100;  // ejecoes por tentativa de eliminacao
    // Construtivo do GRASP: 0 = insercao sequencial; 1 = insercao paralela com arrependimento
    // (mirando a melhor quantidade de veiculos ja vista menos um); 2 = alterna os dois.
    int construct = 2;
};

struct GraspResult {
    Solution best;
    double bestCost = INF;
    double timeToBest = 0;    // segundos ate achar a melhor solucao
    long iterations = 0;
    long iterOfBest = 0;
    double firstConstructCost = INF;  // custo da primeira solucao construida (sem busca)
    double firstLocalCost = INF;      // custo dela depois do VND
    std::array<long, LocalSearch::kNeighborhoods> improvements{};
};

GraspResult grasp(const Instance& in, const Weights& w, const GraspParams& p, std::mt19937& rng);
