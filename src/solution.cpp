#include "solution.hpp"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <sstream>

void updateRoute(const Instance& in, Route& r) {
    const int m = r.size();
    r.pre.assign(in.L + 1, std::vector<Seg>(m + 2));
    r.suf.assign(in.L + 1, std::vector<Seg>(m + 2));
    for (int l = 1; l <= in.L; ++l) {
        r.pre[l][0] = single(in, 0, l);
        for (int k = 1; k <= m + 1; ++k) r.pre[l][k] = concat(in, r.pre[l][k - 1], single(in, r.node(k), l));
        r.suf[l][m + 1] = single(in, 0, l);
        for (int k = m; k >= 0; --k) r.suf[l][k] = concat(in, single(in, r.node(k), l), r.suf[l][k + 1]);
    }
    const Seg& full = r.pre[1][m + 1];
    r.dist = full.dist;
    r.load = full.load;
    if (m == 0) { r.crew = 0; return; }
    r.crew = in.L + 1;  // marcador de inviavel
    if (r.load > in.Q) return;
    for (int l = 1; l <= in.L; ++l)
        if (r.pre[l][m + 1].TW <= EPS) { r.crew = l; break; }
}

double Solution::cost(const Weights& w) const {
    double c = 0;
    for (const auto& r : routes) c += routeCost(w, r);
    return c;
}

int Solution::vehicles() const {
    int v = 0;
    for (const auto& r : routes) v += r.c.empty() ? 0 : 1;
    return v;
}

int Solution::deliverymen() const {
    int e = 0;
    for (const auto& r : routes) e += r.c.empty() ? 0 : r.crew;
    return e;
}

double Solution::distance() const {
    double d = 0;
    for (const auto& r : routes) d += r.dist;
    return d;
}

void Solution::removeEmpty() {
    routes.erase(std::remove_if(routes.begin(), routes.end(),
                                [](const Route& r) { return r.c.empty(); }),
                 routes.end());
}

bool checkSolution(const Instance& in, const Solution& s, std::string& msg) {
    std::vector<int> seen(in.n + 1, 0);
    char buf[256];
    for (size_t k = 0; k < s.routes.size(); ++k) {
        const Route& r = s.routes[k];
        if (r.c.empty()) continue;
        const int l = r.crew;
        if (l < 1 || l > in.L) {
            std::snprintf(buf, sizeof buf, "rota %zu: equipe %d fora de [1,%d]", k + 1, l, in.L);
            msg = buf;
            return false;
        }
        double t = in.a[0];  // sai do deposito no inicio do horizonte
        int prev = 0, load = 0;
        for (int u : r.c) {
            if (u < 1 || u > in.n) { msg = "no invalido na rota"; return false; }
            seen[u]++;
            t = std::max(in.a[u], t + in.s[l][prev] + in.d[prev][u]);
            if (t > in.b[u] + 1e-6) {
                std::snprintf(buf, sizeof buf, "rota %zu: chega a %d em %.2f, depois de b=%.2f",
                              k + 1, u, t, in.b[u]);
                msg = buf;
                return false;
            }
            load += in.q[u];
            prev = u;
        }
        t = t + in.s[l][prev] + in.d[prev][0];
        if (t > in.b[0] + 1e-6) {
            std::snprintf(buf, sizeof buf, "rota %zu: volta ao deposito em %.2f > T=%.2f", k + 1, t, in.b[0]);
            msg = buf;
            return false;
        }
        if (load > in.Q) {
            std::snprintf(buf, sizeof buf, "rota %zu: carga %d > Q=%d", k + 1, load, in.Q);
            msg = buf;
            return false;
        }
    }
    for (int u = 1; u <= in.n; ++u)
        if (seen[u] != 1) {
            std::snprintf(buf, sizeof buf, "ponto %d visitado %d vezes", u, seen[u]);
            msg = buf;
            return false;
        }
    msg = "ok";
    return true;
}

void writeSolution(const std::string& path, const Instance& in, const Solution& s, const Weights& w) {
    std::ofstream out(path);
    out.setf(std::ios::fixed);
    out.precision(4);
    out << "# instancia " << in.name << "\n";
    out << "# custo " << s.cost(w) << " veiculos " << s.vehicles() << " entregadores "
        << s.deliverymen() << " distancia " << s.distance() << "\n";
    int k = 0;
    for (const auto& r : s.routes) {
        if (r.c.empty()) continue;
        out << "rota " << ++k << " equipe " << r.crew << " :";
        for (int u : r.c) out << ' ' << u;
        out << "\n";
    }
}

bool readSolution(const std::string& path, const Instance& in, Solution& s, std::string& err) {
    std::ifstream f(path);
    if (!f) { err = "nao foi possivel abrir " + path; return false; }
    s.routes.clear();
    std::string line;
    while (std::getline(f, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream ss(line);
        std::string w1, w2, colon;
        int id, crew;
        if (!(ss >> w1 >> id >> w2 >> crew >> colon) || w1 != "rota" || w2 != "equipe" || colon != ":") {
            err = "linha malformada: " + line;
            return false;
        }
        Route r;
        int u;
        while (ss >> u) r.c.push_back(u);
        updateRoute(in, r);
        r.crew = crew;  // a equipe declarada no arquivo e a que o verificador confere
        s.routes.push_back(r);
    }
    return true;
}
