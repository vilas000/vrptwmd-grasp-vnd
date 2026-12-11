// Representacao da solucao: lista de rotas + equipe de cada rota.
// A equipe de cada rota e "calculada": sempre a menor equipe que deixa a rota viavel.
// Como o custo cresce com a equipe e a viabilidade so melhora com mais entregadores
// (tempos de servico menores), essa e a melhor equipe possivel para rotas fixas.
#pragma once
#include <limits>
#include <string>
#include <vector>

#include "instance.hpp"
#include "segment.hpp"

constexpr double EPS = 1e-7;
constexpr double INF = std::numeric_limits<double>::infinity();

// Funcao objetivo de Alvarez & Munari (2016): p1*V + p2*E + p3*D.
struct Weights {
    double p1 = 1.0;     // por veiculo
    double p2 = 0.1;     // por entregador
    double p3 = 0.0001;  // por unidade de distancia
};

struct Route {
    std::vector<int> c;  // pontos de parada visitados, sem o deposito
    int crew = 0;        // menor equipe viavel (0 se vazia; L+1 se inviavel)
    double dist = 0;
    int load = 0;
    // pre[l][k] = segmento P[0..k] e suf[l][k] = segmento P[k..m+1] com equipe l,
    // onde P = (0, c_1, ..., c_m, 0) e a rota completa com o deposito nas pontas.
    std::vector<std::vector<Seg>> pre, suf;

    int size() const { return static_cast<int>(c.size()); }
    int node(int k) const { return (k == 0 || k == size() + 1) ? 0 : c[k - 1]; }
};

// Recalcula prefixos, sufixos, distancia, carga e a menor equipe viavel.
void updateRoute(const Instance& in, Route& r);

inline double routeCost(const Weights& w, const Route& r) {
    if (r.c.empty()) return 0.0;
    return w.p1 + w.p2 * r.crew + w.p3 * r.dist;
}

// Avalia uma rota candidata (nao vazia) montada por pedacos. build(l) devolve o
// segmento completo deposito...deposito com equipe l. Procura a menor equipe viavel
// a partir de lo. Devolve o custo da rota ou INF se nenhuma equipe a torna viavel.
template <class F>
inline double evalCandidate(const Instance& in, const Weights& w, int lo, F&& build,
                            int* crewOut = nullptr) {
    const Seg sL = build(in.L);
    if (sL.load > in.Q || sL.TW > EPS) return INF;
    for (int l = std::max(1, lo); l < in.L; ++l) {
        const Seg s = build(l);
        if (s.TW <= EPS) {
            if (crewOut) *crewOut = l;
            return w.p1 + w.p2 * l + w.p3 * s.dist;
        }
    }
    if (crewOut) *crewOut = in.L;
    return w.p1 + w.p2 * in.L + w.p3 * sL.dist;
}

struct Solution {
    std::vector<Route> routes;

    double cost(const Weights& w) const;
    int vehicles() const;
    int deliverymen() const;
    double distance() const;
    void removeEmpty();
};

// Verificacao independente da busca: simula cada rota no relogio, sem usar segmentos.
// Confere janelas, retorno ao deposito, capacidade, equipe e visita unica.
bool checkSolution(const Instance& in, const Solution& s, std::string& msg);

void writeSolution(const std::string& path, const Instance& in, const Solution& s,
                   const Weights& w);
bool readSolution(const std::string& path, const Instance& in, Solution& s, std::string& err);
