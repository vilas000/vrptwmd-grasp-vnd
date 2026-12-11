// Metodos construtivos para o VRPTWMD.
#pragma once
#include <random>

#include "solution.hpp"

// Insercao mais barata sequencial com lista restrita de candidatos (LRC).
//  - cada rota e aberta com a equipe maxima L, o que deixa mais paradas caberem;
//  - a semente da rota e sorteada entre as paradas mais distantes do deposito;
//  - a cada passo, cada parada livre recebe sua melhor posicao viavel (menor aumento
//    de distancia) e a LRC guarda as de custo <= c_min + alpha*(c_max - c_min);
//  - ao final, cada rota fica com a menor equipe viavel (updateRoute).
// alpha = 0 da o construtivo guloso puro; alpha > 0 da o guloso-aleatorio do GRASP.
Solution greedyRandomizedInsertion(const Instance& in, double alpha, std::mt19937& rng);

// Insercao paralela com arrependimento (regret-2), mirando um numero de rotas.
//  - abre `routes` rotas de uma vez, com sementes sorteadas entre as paradas mais
//    distantes do deposito (e distantes entre si);
//  - a cada passo, para cada parada livre, calcula a melhor insercao viavel (com equipe
//    maxima) em cada rota; o arrependimento e a diferenca entre a segunda melhor e a melhor
//    rota (paradas que so cabem numa rota tem arrependimento enorme);
//  - insere a parada de maior arrependimento (LRC com alpha sobre o arrependimento);
//  - se alguma parada nao cabe em rota nenhuma, abre uma nova rota com ela.
Solution parallelRegretInsertion(const Instance& in, int routes, double alpha, std::mt19937& rng);

// Economias de Clarke & Wright (versao paralela): comeca com uma rota por parada e une
// a rota que termina em i com a que comeca em j, em ordem decrescente de economia
// s_ij = d_i0 + d_0j - d_ij, sempre que a uniao for viavel com a equipe maxima.
Solution clarkeWright(const Instance& in);
