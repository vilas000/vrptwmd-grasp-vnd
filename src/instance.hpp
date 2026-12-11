// VRPTWMD - Problema de Roteamento de Veiculos com Janelas de Tempo e Multiplos Entregadores
// Leitura da instancia e calculo dos tempos de servico por tamanho de equipe.
#pragma once
#include <string>
#include <vector>

struct Instance {
    std::string name;
    int n = 0;          // numero de pontos de parada (clientes); o deposito e o no 0
    int fleet = 0;      // numero de veiculos informado no arquivo (apenas informativo)
    int Q = 0;          // capacidade do veiculo
    int L = 3;          // numero maximo de entregadores por veiculo
    double rs = 2.0;    // taxa de servico (tempo por unidade de demanda), Pureza et al. (2012)

    std::vector<double> x, y;   // coordenadas
    std::vector<int> q;         // demanda
    std::vector<double> a, b;   // janela de tempo [a_i, b_i] (inicio do servico)
    std::vector<double> sFile;  // tempo de servico original do arquivo (nao usado no VRPTWMD)
    double T = 0;               // horario limite de retorno ao deposito (b_0)

    std::vector<std::vector<double>> d;  // distancia = tempo de viagem
    std::vector<std::vector<double>> s;  // s[l][i]: tempo de servico em i com l entregadores

    int crewColumns = 0;                          // colunas S_1..S_k lidas do arquivo (0 = formato Solomon)
    std::vector<std::vector<double>> sCrewFile;   // sCrewFile[l][i], quando o arquivo traz S_l

    // Le dois formatos:
    //  - VRPTWMD (colunas S_1 S_2 S_3): usa os tempos de servico por equipe do arquivo;
    //  - Solomon (coluna SERVICE TIME): ignora esse tempo e aplica a regra de Pureza et al.
    bool load(const std::string& path, std::string& err);

    // s_il = min{ rs*q_i , T - max{a_i, d_0i} - d_i0 } / l   (Alvarez & Munari, 2016, Eq. 6)
    double formulaServiceTime(int i, int l) const;
    void computeServiceTimes();
};
