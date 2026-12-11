// Confere se os tempos de servico S_1..S_3 de cada arquivo seguem a regra de Pureza et al.:
// s_il = min{ 2*q_i , T - max{a_i, d_0i} - d_i0 } / l  (diferenca maxima esperada: arredondamento de 2 casas).
#include <cmath>
#include <cstdio>
#include <string>
#include "../src/instance.hpp"
int main(int argc, char** argv) {
    int bad = 0;
    for (int k = 1; k < argc; ++k) {
        Instance in;
        std::string err;
        if (!in.load(argv[k], err)) { std::printf("%s: erro %s\n", argv[k], err.c_str()); ++bad; continue; }
        double worst = 0;
        for (int i = 1; i <= in.n; ++i)
            for (int l = 1; l <= in.crewColumns; ++l)
                worst = std::max(worst, std::fabs(in.sCrewFile[l][i] - in.formulaServiceTime(i, l)));
        std::printf("%-6s n=%d Q=%d L=%d T=%.0f  maior diferenca S_l x formula = %.4f\n", in.name.c_str(), in.n,
                    in.Q, in.L, in.T, worst);
        if (worst > 0.006) ++bad;
    }
    std::printf("instancias fora da regra: %d\n", bad);
    return bad ? 2 : 0;
}
