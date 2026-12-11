// Concatenacao de segmentos de rota com janelas de tempo (Vidal et al., 2013).
// Um segmento resume uma sequencia de nos visitada por um veiculo com equipe fixa:
//   D    duracao minima (viagem + servico + espera)
//   TW   "time warp": atraso total forcado; TW = 0 significa que o segmento e viavel
//   E, L inicio mais cedo e mais tarde no primeiro no sem gerar espera/atraso extra
// Com isso, avaliamos qualquer rota formada por pedacos de rotas em O(1) por pedaco.
#pragma once
#include <algorithm>

#include "instance.hpp"

struct Seg {
    double D = 0, TW = 0, E = 0, L = 0;
    double dist = 0;
    int load = 0;
    int first = -1, last = -1;
    bool empty() const { return first < 0; }
};

// Segmento de um unico no i atendido por uma equipe de l entregadores.
inline Seg single(const Instance& in, int i, int l) {
    Seg s;
    s.D = in.s[l][i];
    s.E = in.a[i];
    s.L = in.b[i];
    s.load = in.q[i];
    s.first = s.last = i;
    return s;
}

inline Seg concat(const Instance& in, const Seg& A, const Seg& B) {
    if (A.empty()) return B;
    if (B.empty()) return A;
    const double dd = in.d[A.last][B.first];
    const double delta = A.D - A.TW + dd;
    const double dWT = std::max(B.E - delta - A.L, 0.0);
    const double dTW = std::max(A.E + delta - B.L, 0.0);
    Seg r;
    r.D = A.D + B.D + dd + dWT;
    r.TW = A.TW + B.TW + dTW;
    r.E = std::max(B.E - delta, A.E) - dWT;
    r.L = std::min(B.L - delta, A.L) + dTW;
    r.dist = A.dist + B.dist + dd;
    r.load = A.load + B.load;
    r.first = A.first;
    r.last = B.last;
    return r;
}

inline Seg concat(const Instance& in, const Seg& A, const Seg& B, const Seg& C) {
    return concat(in, concat(in, A, B), C);
}

inline Seg concat(const Instance& in, const Seg& A, const Seg& B, const Seg& C, const Seg& D) {
    return concat(in, concat(in, concat(in, A, B), C), D);
}
