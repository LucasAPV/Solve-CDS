/*
 * Testes da heuristica de Guha e Khuller (somente para desenvolvimento).
 * NAO faz parte da entrega: remover antes de montar o solve-cds.c final.
 *
 * Cada caso tem o CDS esperado calculado a mao, seguindo o Algoritmo 1
 * do enunciado (semente = maior grau/menor indice; candidatos so na
 * fronteira; ganho = vizinhos descobertos; desempate pelo menor indice).
 */
#include <stdio.h>
#include <stdlib.h>
#include "test.h"

typedef struct {
    const char *nome;
    int n;
    const int (*arestas)[2];
    int qtd_arestas;
    const int *esperado;   /* indices esperados no CDS, em ordem crescente */
    int qtd_esperado;
} CasoTeste;

static int **monta_grafo(int n, const int (*arestas)[2], int m) {
    int **mtx = malloc(sizeof(int *) * (size_t)n);
    if (!mtx) return NULL;
    for (int i = 0; i < n; ++i) {
        mtx[i] = calloc((size_t)n, sizeof(int));
        if (!mtx[i]) {
            for (int k = 0; k < i; ++k) free(mtx[k]);
            free(mtx);
            return NULL;
        }
    }
    for (int e = 0; e < m; ++e) {
        mtx[arestas[e][0]][arestas[e][1]] = 1;
        mtx[arestas[e][1]][arestas[e][0]] = 1;
    }
    return mtx;
}

static void libera_grafo(int **mtx, int n) {
    for (int i = 0; i < n; ++i) free(mtx[i]);
    free(mtx);
}

static void imprime_conjunto(const char *rotulo, const int *marcas, int n) {
    printf("    %s {", rotulo);
    int primeiro = 1;
    for (int i = 0; i < n; ++i) {
        if (marcas[i] == 2) {
            printf(primeiro ? "%d" : ", %d", i);
            primeiro = 0;
        }
    }
    printf("}\n");
}

/* Executa um caso; devolve 0 se passou, 1 se falhou. */
static int roda_caso(const CasoTeste *c) {
    int **adj = monta_grafo(c->n, c->arestas, c->qtd_arestas);
    if (!adj) {
        printf("[ERRO] %s: falha ao alocar o grafo\n", c->nome);
        return 1;
    }

    int *obtido = guha_keller_heuristic_cds_solve(adj, c->n, c->n);
    int falhou = 0;

    int esperado[64] = {0};
    for (int k = 0; k < c->qtd_esperado; ++k) esperado[c->esperado[k]] = 2;

    if (!obtido) {
        falhou = 1;
    } else {
        for (int i = 0; i < c->n; ++i) {
            if (obtido[i] != esperado[i]) falhou = 1;
        }
    }

    if (!falhou) {
        printf("[OK]     %s\n", c->nome);
    } else {
        printf("[FALHOU] %s\n", c->nome);
        imprime_conjunto("esperado:", esperado, c->n);
        if (obtido) imprime_conjunto("obtido:  ", obtido, c->n);
        else printf("    obtido:   NULL\n");
    }

    free(obtido);
    libera_grafo(adj, c->n);
    return falhou;
}

/* Devolve a quantidade de casos que falharam. */
int run_heuristic_tests(void) {
    static const int a_um[1][2] = {{0, 0}};  /* nao usado (m = 0) */
    static const int a_dois[][2]  = {{0,1}};
    static const int a_p3[][2]    = {{0,1},{1,2}};
    static const int a_estrela[][2] = {{0,1},{0,2},{0,3}};
    static const int a_p6[][2]    = {{0,1},{1,2},{2,3},{3,4},{4,5}};
    static const int a_c6[][2]    = {{0,1},{1,2},{2,3},{3,4},{4,5},{5,0}};
    static const int a_arvore[][2] = {{0,1},{0,2},{1,3},{1,4},{2,5}};

    static const int e_0[]       = {0};
    static const int e_1[]       = {1};
    static const int e_p6[]      = {1,2,3,4};
    static const int e_c6[]      = {0,1,2,3};
    static const int e_arvore[]  = {0,1,2};

    const CasoTeste casos[] = {
        {"um unico no",                       1, a_um,      0, e_0,      1},
        {"dois nos ligados (desempate)",      2, a_dois,    1, e_0,      1},
        {"caminho P3 (semente no meio)",      3, a_p3,      2, e_1,      1},
        {"estrela de 4 nos",                  4, a_estrela, 3, e_0,      1},
        {"caminho P6 (so fronteira conta)",   6, a_p6,      5, e_p6,     4},
        {"ciclo C6 (desempates em cadeia)",   6, a_c6,      6, e_c6,     4},
        {"arvore de 6 nos (ganho 2 vs 1)",    6, a_arvore,  5, e_arvore, 3},
    };
    const int total = (int)(sizeof(casos) / sizeof(casos[0]));

    printf("=== TESTES DA HEURISTICA ===\n");
    int falhas = 0;
    for (int i = 0; i < total; ++i) falhas += roda_caso(&casos[i]);
    printf("=== %d/%d casos passaram ===\n", total - falhas, total);
    return falhas;
}
