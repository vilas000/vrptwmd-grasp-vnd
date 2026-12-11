// Verificador de solucoes do VRPTWMD, independente da busca.
// Uso: checker <instancia> <solucao> [--L N] [--rs R]
// Simula cada rota no relogio com a equipe declarada e confere janelas, retorno ao
// deposito, capacidade e visita unica; depois recalcula o custo.
#include <cstdio>
#include <string>

#include "../src/solution.hpp"

int main(int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "uso: checker <instancia> <solucao> [--L N] [--rs R]\n");
        return 1;
    }
    Instance in;
    for (int i = 3; i + 1 < argc; i += 2) {
        std::string a = argv[i];
        if (a == "--L") in.L = std::stoi(argv[i + 1]);
        else if (a == "--rs") in.rs = std::stod(argv[i + 1]);
    }
    std::string err;
    if (!in.load(argv[1], err)) { std::fprintf(stderr, "erro: %s\n", err.c_str()); return 1; }
    Solution s;
    if (!readSolution(argv[2], in, s, err)) { std::fprintf(stderr, "erro: %s\n", err.c_str()); return 1; }

    Weights w;
    std::string msg;
    const bool ok = checkSolution(in, s, msg);
    std::printf("%s: %s | custo %.4f | veiculos %d | entregadores %d | distancia %.2f\n",
                in.name.c_str(), ok ? "VIAVEL" : ("INVIAVEL (" + msg + ")").c_str(), s.cost(w),
                s.vehicles(), s.deliverymen(), s.distance());
    return ok ? 0 : 2;
}
