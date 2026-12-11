// Busca local por descida em vizinhanca variavel (VND) para o VRPTWMD.
// Todas as vizinhancas usam primeira melhora e so aceitam solucoes viaveis.
// A equipe de cada rota afetada por um movimento e recalculada (menor equipe viavel),
// entao todo movimento ja ajusta a equipe: e assim que entram "adicionar entregador"
// e "remover entregador" da vizinhanca de equipe.
#pragma once
#include <array>
#include <chrono>
#include <random>
#include <string>

#include "solution.hpp"

class LocalSearch {
public:
    using Clock = std::chrono::steady_clock;

    LocalSearch(const Instance& in, const Weights& w, std::mt19937& rng) : in_(in), w_(w), rng_(rng) {}

    // VND: N1..N7 em ordem; volta a N1 sempre que uma vizinhanca melhora.
    void vnd(Solution& s, Clock::time_point deadline);

    // Vizinhancas dentro da rota
    bool twoOptIntra(Solution& s);    // N1: inverte um trecho
    bool orOptIntra(Solution& s);     // N2: move bloco de 1 a 3 paradas na mesma rota
    bool swapIntra(Solution& s);      // N3: troca duas paradas da mesma rota
    // Vizinhancas entre rotas
    bool shiftInter(Solution& s);     // N4: relocate de bloco de 1 a 3 paradas (Shift(k,0))
    bool swapInter(Solution& s);      // N5: exchange (1,1), (2,1), (1,2), (2,2)
    bool twoOptStar(Solution& s);     // N6: troca os finais de duas rotas
    // Vizinhanca de equipe/veiculo
    bool routeElimination(Solution& s);  // N7: esvazia uma rota, reinserindo suas paradas

    static constexpr int kNeighborhoods = 7;
    static const char* name(int k);
    std::array<long, kNeighborhoods> improvements{};  // melhorias aplicadas por vizinhanca

    int elimTries = 2;          // quantas das menores rotas tentar esvaziar por chamada
    long ejectionBudget = 100;  // ejecoes permitidas por tentativa de eliminacao

private:
    const Instance& in_;
    const Weights& w_;
    std::mt19937& rng_;

    std::vector<int> shuffledRoutes(const Solution& s);
    void segmentOf(const Route& r, int i, int k, Seg* out) const;  // out[l], l = 1..L
    bool bestInsertion(Solution& t, int u);
    int insertWithEjection(Solution& t, int u, const std::vector<int>& penalty);
};
