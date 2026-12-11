#include "instance.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>

static bool isNumber(const std::string& t) {
    if (t.empty()) return false;
    char* end = nullptr;
    std::strtod(t.c_str(), &end);
    return end != t.c_str() && *end == '\0';
}

bool Instance::load(const std::string& path, std::string& err) {
    std::ifstream in(path);
    if (!in) { err = "nao foi possivel abrir " + path; return false; }

    std::vector<std::string> tok;
    std::string line, t;
    bool first = true;
    while (std::getline(in, line)) {
        std::istringstream ss(line);
        while (ss >> t) {
            if (first) { name = t; first = false; continue; }
            tok.push_back(t);
        }
    }

    // Formato de Solomon: ... CAPACITY <frota> <Q> CUSTOMER ... SERVICE TIME <linhas de 7 numeros>
    size_t i = 0;
    while (i < tok.size() && tok[i] != "CAPACITY") ++i;
    if (i + 2 >= tok.size()) { err = "cabecalho VEHICLE/CAPACITY nao encontrado"; return false; }
    fleet = std::stoi(tok[i + 1]);
    Q = std::stoi(tok[i + 2]);
    i += 3;
    // Cabecalho de clientes. Formato de Solomon: "... SERVICE TIME" (7 colunas).
    // Formato VRPTWMD: "... S_1 S_2 S_3" (6 colunas + um tempo de servico por tamanho de equipe).
    crewColumns = 0;
    while (i < tok.size() && !isNumber(tok[i])) {
        if (tok[i].rfind("S_", 0) == 0) ++crewColumns;
        ++i;
    }
    const size_t cols = crewColumns > 0 ? 6 + crewColumns : 7;

    std::vector<double> nums;
    for (; i < tok.size(); ++i)
        if (isNumber(tok[i])) nums.push_back(std::stod(tok[i]));
    if (nums.size() % cols != 0 || nums.size() < 2 * cols) { err = "linhas de clientes malformadas"; return false; }

    int rows = static_cast<int>(nums.size() / cols);
    n = rows - 1;
    x.assign(rows, 0); y.assign(rows, 0); q.assign(rows, 0);
    a.assign(rows, 0); b.assign(rows, 0); sFile.assign(rows, 0);
    sCrewFile.assign(crewColumns + 1, std::vector<double>(rows, 0.0));
    for (int r = 0; r < rows; ++r) {
        const double* row = &nums[cols * r];
        int id = static_cast<int>(row[0]);
        if (id != r) { err = "numeracao de clientes fora de ordem"; return false; }
        x[r] = row[1];
        y[r] = row[2];
        q[r] = static_cast<int>(row[3]);
        a[r] = row[4];
        b[r] = row[5];
        if (crewColumns > 0)
            for (int l = 1; l <= crewColumns; ++l) sCrewFile[l][r] = row[5 + l];
        else
            sFile[r] = row[6];
    }
    T = b[0];
    if (crewColumns > 0 && L > crewColumns) L = crewColumns;

    d.assign(rows, std::vector<double>(rows, 0.0));
    for (int u = 0; u < rows; ++u)
        for (int v = 0; v < rows; ++v)
            d[u][v] = std::hypot(x[u] - x[v], y[u] - y[v]);

    computeServiceTimes();
    return true;
}

double Instance::formulaServiceTime(int i, int l) const {
    double base = std::min(rs * q[i], T - std::max(a[i], d[0][i]) - d[i][0]);
    return std::max(0.0, base) / l;
}

void Instance::computeServiceTimes() {
    s.assign(L + 1, std::vector<double>(n + 1, 0.0));
    for (int i = 1; i <= n; ++i)
        for (int l = 1; l <= L; ++l)
            s[l][i] = (crewColumns >= l) ? sCrewFile[l][i] : formulaServiceTime(i, l);
}
