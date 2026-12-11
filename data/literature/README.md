# Resultados da literatura usados na comparação

Fonte: Álvarez, A.; Munari, P. (2016). *Metaheuristic approaches for the vehicle routing problem
with time windows and multiple deliverymen*. Gestão & Produção, 23(2), 279–293.
Acesso aberto: https://scielo.br/j/gp/a/sjC8zSXt3PBPxmZB966rPwb/?lang=en

- `alvarez_munari_2016_classes.csv`: Tabela 3 (`melhor5`, melhor de 5 execuções) e Tabela 4
  (`media5`, média de 5 execuções), agregadas por classe, para TS-PMR (busca tabu de Pureza,
  Morabito & Reimann, 2012), ILS e LNS (Álvarez & Munari, 2016).
- `alvarez_munari_2016_R1.csv`: Tabela 5, melhor de 5 execuções por instância da classe R1, para
  TS-PMR, ACO-SR (colônia de formigas de Senarclens de Grancy & Reimann), ILS e LNS. É a única
  classe com resultados por instância no artigo.

Protocolo do artigo: 5 execuções de 600 s por instância, Intel Core i7 de 3,40 GHz, um núcleo.
Função objetivo: custo = 1·veículos + 0,1·entregadores + 0,0001·distância.

Os valores foram conferidos pela própria função objetivo (por exemplo, R101/ILS:
19 + 0,1·45 + 0,0001·1757,40 = 23,68) e pela soma das linhas da Tabela 5, que reproduz as médias
da classe R1 na Tabela 3.
