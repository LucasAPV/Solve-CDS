/*
 * Testes da heuristica de Guha e Khuller (somente para desenvolvimento).
 * NAO faz parte da entrega: remover antes de montar o solve-cds.c final.
 *
 * Compilar (igual ao anterior):
 *     gcc solve-cds.c test.c test_heuristica.c -o teste
 * Executar (o main atual exige 3 argumentos quaisquer):
 *     ./teste x 1 y
 *
 * Grupos de testes:
 *   1. Exemplos 1 e 2 do enunciado (Secao 4, execucao passo a passo).
 *   2. Exemplos de CDS do enunciado (Secao 2.3: P6, C6, Haltere, Estrela).
 *   3. Casos do test_heuristica.c anterior (P6 e C6 ficam no grupo 2).
 *   4. Casos extras (K5, estrela com centro fora do indice 0, P10, grade 4x4).
 *   5. Funcoes auxiliares declaradas em test.h.
 *
 * Os CDS esperados seguem o Algoritmo 1 do enunciado (semente = maior
 * grau/menor indice; candidatos so na fronteira; ganho = vizinhos
 * descobertos; desempate pelo menor indice, comparacao estrita).
 *
 * Cada caso roda em um processo filho (fork) com limite de tempo, entao
 * segfault, assert ou laco infinito de um caso aparece como FALHOU e nao
 * derruba os demais. Alem de comparar com o CDS esperado, todo caso de grafo
 * confere se o resultado e dominante, se G[Dc] e conexo e se a matriz de
 * adjacencia de entrada permaneceu intacta.
 */
#define _POSIX_C_SOURCE 200809L

#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "test.h"

#define MAX_N          64
#define MAX_TESTES     64
#define TAM_DETALHE    512
#define TEMPO_LIMITE_S 5

/* Todo teste recebe um contexto e escreve o motivo da falha em det. */
typedef int (*FnTeste)(const void *ctx, char *det, size_t cap);

typedef struct {
    const char *grupo;
    const char *nome;
    FnTeste fn;
    const void *ctx;
} Teste;

/* Caso de grafo: arestas -> CDS esperado (indices em ordem crescente). */
typedef struct {
    int n;
    const int (*arestas)[2];
    int m;
    const int *esperado;
    int qtd_esperado;
} CasoCds;

/* Caso de semente: no que find_biggest_conn deve devolver. */
typedef struct {
    int n;
    const int (*arestas)[2];
    int m;
    int semente;
} CasoSemente;

/* ------------------------------------------------------------------ */
/* Utilitarios                                                          */
/* ------------------------------------------------------------------ */

static void anexa(char *det, size_t cap, const char *fmt, ...) {
    size_t len = strlen(det);
    if (len >= cap - 1) return;
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(det + len, cap - len, fmt, ap);
    va_end(ap);
}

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
    if (!mtx) return;
    for (int i = 0; i < n; ++i) free(mtx[i]);
    free(mtx);
}

/* Escreve "{a, b, c}" com os nos marcados com 2; sinaliza valores estranhos. */
static void fmt_conjunto(char *dst, size_t cap, const int *marcas, int n) {
    size_t pos = 0;
    int primeiro = 1, estranho = 0;
    dst[0] = '\0';
    pos += (size_t)snprintf(dst + pos, cap - pos, "{");
    for (int i = 0; i < n && pos < cap; ++i) {
        if (marcas[i] == 2) {
            pos += (size_t)snprintf(dst + pos, cap - pos, primeiro ? "%d" : ", %d", i);
            primeiro = 0;
        } else if (marcas[i] != 0) {
            estranho = 1;
        }
    }
    if (pos < cap) snprintf(dst + pos, cap - pos, "}%s", estranho ? " (ha valores diferentes de 0 e 2)" : "");
}

/* Confere dominancia e conectividade de G[Dc]. Devolve 1 se valido. */
static int valida_cds(int **adj, int n, const int *marcas, char *det, size_t cap) {
    int total = 0, primeiro = -1;
    for (int i = 0; i < n; ++i) {
        if (marcas[i] == 2) {
            total++;
            if (primeiro < 0) primeiro = i;
        }
    }
    if (total == 0) {
        anexa(det, cap, " | resultado vazio (nao e dominante)");
        return 0;
    }
    for (int v = 0; v < n; ++v) {
        if (marcas[v] == 2) continue;
        int dominado = 0;
        for (int u = 0; u < n && !dominado; ++u)
            if (marcas[u] == 2 && adj[v][u] == 1) dominado = 1;
        if (!dominado) {
            anexa(det, cap, " | nao e dominante: no %d fica sem vizinho no CDS", v);
            return 0;
        }
    }
    int visto[MAX_N] = {0}, fila[MAX_N], ini = 0, fim = 0, alcancados = 1;
    visto[primeiro] = 1;
    fila[fim++] = primeiro;
    while (ini < fim) {
        int x = fila[ini++];
        for (int y = 0; y < n; ++y) {
            if (marcas[y] == 2 && !visto[y] && adj[x][y] == 1) {
                visto[y] = 1;
                fila[fim++] = y;
                alcancados++;
            }
        }
    }
    if (alcancados != total) {
        anexa(det, cap, " | G[Dc] nao e conexo (%d de %d nos do CDS alcancaveis)", alcancados, total);
        return 0;
    }
    return 1;
}

/* ------------------------------------------------------------------ */
/* Teste generico de grafo                                              */
/* ------------------------------------------------------------------ */

static int testa_cds(const void *ctx, char *det, size_t cap) {
    const CasoCds *c = ctx;
    int ok = 1;
    int **adj = monta_grafo(c->n, c->arestas, c->m);
    if (!adj) {
        anexa(det, cap, "falha ao alocar o grafo de teste");
        return 0;
    }

    int snap[MAX_N * MAX_N];
    for (int i = 0; i < c->n; ++i)
        for (int j = 0; j < c->n; ++j) snap[i * c->n + j] = adj[i][j];

    int *obtido = guha_keller_heuristic_cds_solve(adj, c->n, c->n);
    if (!obtido) {
        anexa(det, cap, "a heuristica devolveu NULL");
        ok = 0;
    } else {
        int esperado[MAX_N] = {0};
        for (int k = 0; k < c->qtd_esperado; ++k) esperado[c->esperado[k]] = 2;

        int difere = 0;
        for (int i = 0; i < c->n; ++i)
            if (obtido[i] != esperado[i]) difere = 1;
        if (difere) {
            char a[256], b[256];
            fmt_conjunto(a, sizeof a, esperado, c->n);
            fmt_conjunto(b, sizeof b, obtido, c->n);
            anexa(det, cap, "esperado %s, obtido %s", a, b);
            ok = 0;
        }
        if (!valida_cds(adj, c->n, obtido, det, cap)) ok = 0;
        free(obtido);
    }

    for (int i = 0; i < c->n; ++i) {
        for (int j = 0; j < c->n; ++j) {
            if (adj[i][j] != snap[i * c->n + j]) {
                anexa(det, cap, " | a matriz de adjacencia foi alterada (A[%d][%d])", i, j);
                ok = 0;
                i = c->n;
                break;
            }
        }
    }
    libera_grafo(adj, c->n);
    return ok;
}

/* ------------------------------------------------------------------ */
/* Testes das funcoes auxiliares                                        */
/* ------------------------------------------------------------------ */

static int testa_semente(const void *ctx, char *det, size_t cap) {
    const CasoSemente *c = ctx;
    int **adj = monta_grafo(c->n, c->arestas, c->m);
    if (!adj) {
        anexa(det, cap, "falha ao alocar o grafo de teste");
        return 0;
    }
    int got = find_biggest_conn(adj, c->n);
    libera_grafo(adj, c->n);
    if (got != c->semente) {
        anexa(det, cap, "esperado v0 = %d, obtido %d", c->semente, got);
        return 0;
    }
    return 1;
}

static const int a_ex1[][2] = {
    {0,1},{0,2},{1,2},{2,3},{2,4},{3,5},{4,6},{5,7},{5,8},{7,8},{6,9},{8,9}
};

static int testa_adjacencia(const void *ctx, char *det, size_t cap) {
    (void)ctx;
    int **adj = monta_grafo(10, a_ex1, 12);
    if (!adj) {
        anexa(det, cap, "falha ao alocar o grafo de teste");
        return 0;
    }
    /* {i, j, esperado} sobre o grafo do Exemplo 1 */
    static const int pares[][3] = {
        {0,1,1},{1,0,1},{0,2,1},{2,0,1},{5,8,1},{8,5,1},{6,9,1},
        {0,3,0},{3,4,0},{1,9,0},{2,2,0},{7,9,0}
    };
    int ok = 1;
    for (size_t k = 0; k < sizeof(pares) / sizeof(pares[0]) && ok; ++k) {
        int got = does_make_connection(adj, pares[k][0], pares[k][1]);
        if (got != pares[k][2]) {
            anexa(det, cap, "does_make_connection(%d,%d) esperado %d, obtido %d",
                  pares[k][0], pares[k][1], pares[k][2], got);
            ok = 0;
        }
    }
    libera_grafo(adj, 10);
    return ok;
}

static int testa_argc(const void *ctx, char *det, size_t cap) {
    (void)ctx;
    if (is_argc_correct(4) != 1) {
        anexa(det, cap, "argc = 4 deveria ser aceito (1)");
        return 0;
    }
    static const int invalidos[] = {0, 1, 2, 3, 5, 10};
    for (size_t k = 0; k < sizeof(invalidos) / sizeof(invalidos[0]); ++k) {
        if (is_argc_correct(invalidos[k]) != 0) {
            anexa(det, cap, "argc = %d deveria ser rejeitado (0)", invalidos[k]);
            return 0;
        }
    }
    return 1;
}

static int testa_zeros(const void *ctx, char *det, size_t cap) {
    (void)ctx;
    int v[6] = {5, 6, 7, 8, 9, 9};
    init_arr_with_zeros(v, 4);
    for (int i = 0; i < 4; ++i) {
        if (v[i] != 0) {
            anexa(det, cap, "posicao %d nao foi zerada (valor %d)", i, v[i]);
            return 0;
        }
    }
    if (v[4] != 9 || v[5] != 9) {
        anexa(det, cap, "escreveu alem de 'size' (v[4]=%d, v[5]=%d)", v[4], v[5]);
        return 0;
    }
    return 1;
}

static int testa_entrada_vazia(const void *ctx, char *det, size_t cap) {
    (void)ctx;
    if (find_biggest_conn(NULL, 0) != -1) {
        anexa(det, cap, "find_biggest_conn com n = 0 deveria devolver -1");
        return 0;
    }
    int *r = guha_keller_heuristic_cds_solve(NULL, 0, 0);
    if (r != NULL) {
        free(r);
        anexa(det, cap, "heuristica com n = 0 deveria devolver NULL");
        return 0;
    }
    return 1;
}

/* ------------------------------------------------------------------ */
/* Dados dos grafos                                                     */
/* ------------------------------------------------------------------ */

/* Grupo 1: Exemplos 1 e 2 do enunciado (arestas lidas das figuras) */
static const int a_ex2[][2] = {
    {0,1},{0,3},{0,4},{1,2},{1,4},{2,5},{3,4},{3,6},{4,5},{4,7},{6,7},
    {6,9},{7,8},{8,11},{9,10},{9,12},{10,11},{10,13},{10,14},{11,14},
    {12,13},{13,14}
};
static const int e_ex1[] = {2,3,4,5,6};
static const int e_ex2[] = {1,4,6,7,9,10};

/* Grupo 2: topologias da Secao 2.3 */
static const int a_p6[][2]     = {{0,1},{1,2},{2,3},{3,4},{4,5}};
static const int a_c6[][2]     = {{0,1},{1,2},{2,3},{3,4},{4,5},{5,0}};
static const int a_haltere[][2] = {{0,1},{0,2},{1,2},{2,3},{3,4},{4,5},{5,6},{5,7},{6,7}};
static const int a_s6[][2]     = {{0,1},{0,2},{0,3},{0,4},{0,5}};
static const int e_p6[]        = {1,2,3,4};
static const int e_c6[]        = {0,1,2,3};
static const int e_haltere[]   = {2,3,4,5};
static const int e_s6[]        = {0};

/* Grupo 3: casos do teste anterior */
static const int a_vazio[1][2] = {{0, 0}};  /* nao usado (m = 0) */
static const int a_dois[][2]   = {{0,1}};
static const int a_p3[][2]     = {{0,1},{1,2}};
static const int a_estrela4[][2] = {{0,1},{0,2},{0,3}};
static const int a_arvore[][2] = {{0,1},{0,2},{1,3},{1,4},{2,5}};
static const int e_0[]         = {0};
static const int e_1[]         = {1};
static const int e_arvore[]    = {0,1,2};

/* Grupo 4: extras */
static const int a_k5[][2] = {
    {0,1},{0,2},{0,3},{0,4},{1,2},{1,3},{1,4},{2,3},{2,4},{3,4}
};
static const int a_estrela_c3[][2] = {{3,0},{3,1},{3,2},{3,4}};
static const int a_p10[][2] = {
    {0,1},{1,2},{2,3},{3,4},{4,5},{5,6},{6,7},{7,8},{8,9}
};
static const int a_grade[][2] = {   /* grade 4x4, no = linha*4 + coluna */
    {0,1},{1,2},{2,3},{4,5},{5,6},{6,7},{8,9},{9,10},{10,11},{12,13},{13,14},{14,15},
    {0,4},{4,8},{8,12},{1,5},{5,9},{9,13},{2,6},{6,10},{10,14},{3,7},{7,11},{11,15}
};
static const int e_estrela_c3[] = {3};
static const int e_p10[]   = {1,2,3,4,5,6,7,8};
static const int e_grade[] = {4,5,6,7,8,9,10,11};

#define N_ARR(a) ((int)(sizeof(a) / sizeof((a)[0])))

static const CasoCds c_ex1 = {10, a_ex1, N_ARR(a_ex1), e_ex1, N_ARR(e_ex1)};
static const CasoCds c_ex2 = {15, a_ex2, N_ARR(a_ex2), e_ex2, N_ARR(e_ex2)};

static const CasoCds c_p6      = {6, a_p6,      N_ARR(a_p6),      e_p6,      N_ARR(e_p6)};
static const CasoCds c_c6      = {6, a_c6,      N_ARR(a_c6),      e_c6,      N_ARR(e_c6)};
static const CasoCds c_haltere = {8, a_haltere, N_ARR(a_haltere), e_haltere, N_ARR(e_haltere)};
static const CasoCds c_s6      = {6, a_s6,      N_ARR(a_s6),      e_s6,      N_ARR(e_s6)};

static const CasoCds c_um      = {1, a_vazio,   0,                e_0,       1};
static const CasoCds c_dois    = {2, a_dois,    N_ARR(a_dois),    e_0,       1};
static const CasoCds c_p3      = {3, a_p3,      N_ARR(a_p3),      e_1,       1};
static const CasoCds c_est4    = {4, a_estrela4, N_ARR(a_estrela4), e_0,     1};
static const CasoCds c_arvore  = {6, a_arvore,  N_ARR(a_arvore),  e_arvore,  N_ARR(e_arvore)};

static const CasoCds c_k5      = {5, a_k5,      N_ARR(a_k5),      e_0,       1};
static const CasoCds c_est_c3  = {5, a_estrela_c3, N_ARR(a_estrela_c3), e_estrela_c3, 1};
static const CasoCds c_p10     = {10, a_p10,    N_ARR(a_p10),     e_p10,     N_ARR(e_p10)};
static const CasoCds c_grade   = {16, a_grade,  N_ARR(a_grade),   e_grade,   N_ARR(e_grade)};

static const CasoSemente s_ex1  = {10, a_ex1,     N_ARR(a_ex1),     2};
static const CasoSemente s_ex2  = {15, a_ex2,     N_ARR(a_ex2),     4};
static const CasoSemente s_halt = {8,  a_haltere, N_ARR(a_haltere), 2};
static const CasoSemente s_c6   = {6,  a_c6,      N_ARR(a_c6),      0};
static const CasoSemente s_est3 = {5,  a_estrela_c3, N_ARR(a_estrela_c3), 3};
static const CasoSemente s_k5   = {5,  a_k5,      N_ARR(a_k5),      0};

#define G1 "1. Exemplos do enunciado (Secao 4, execucao passo a passo)"
#define G2 "2. Exemplos de CDS do enunciado (Secao 2.3, solucoes otimas)"
#define G3 "3. Casos do teste anterior"
#define G4 "4. Casos extras"
#define G5 "5. Funcoes auxiliares"

static const Teste testes[] = {
    {G1, "Exemplo 1 (|V|=10) -> Dc = {2,3,4,5,6}",           testa_cds, &c_ex1},
    {G1, "Exemplo 2 (|V|=15) -> Dc = {1,4,6,7,9,10}",        testa_cds, &c_ex2},

    {G2, "Caminho P6 -> {1,2,3,4}",                          testa_cds, &c_p6},
    {G2, "Ciclo C6 -> {0,1,2,3}",                            testa_cds, &c_c6},
    {G2, "Haltere (8 nos) -> {2,3,4,5}",                     testa_cds, &c_haltere},
    {G2, "Estrela S6 -> {0}",                                testa_cds, &c_s6},

    {G3, "um unico no",                                      testa_cds, &c_um},
    {G3, "dois nos ligados (desempate)",                     testa_cds, &c_dois},
    {G3, "caminho P3 (semente no meio)",                     testa_cds, &c_p3},
    {G3, "estrela de 4 nos",                                 testa_cds, &c_est4},
    {G3, "arvore de 6 nos (ganho 2 vs 1)",                   testa_cds, &c_arvore},

    {G4, "grafo completo K5 (empate total -> menor indice)", testa_cds, &c_k5},
    {G4, "estrela com centro no no 3",                       testa_cds, &c_est_c3},
    {G4, "caminho P10",                                      testa_cds, &c_p10},
    {G4, "grade 4x4 (varios empates de ganho)",              testa_cds, &c_grade},

    {G5, "is_argc_correct (4 aceito; 0,1,2,3,5,10 rejeitados)", testa_argc, NULL},
    {G5, "init_arr_with_zeros (zera so 'size' posicoes)",    testa_zeros, NULL},
    {G5, "find_biggest_conn: Exemplo 1 -> v0 = 2",           testa_semente, &s_ex1},
    {G5, "find_biggest_conn: Exemplo 2 -> v0 = 4",           testa_semente, &s_ex2},
    {G5, "find_biggest_conn: Haltere, empate 2 e 5 -> v0 = 2", testa_semente, &s_halt},
    {G5, "find_biggest_conn: C6, todos grau 2 -> v0 = 0",    testa_semente, &s_c6},
    {G5, "find_biggest_conn: estrela com centro 3 -> v0 = 3", testa_semente, &s_est3},
    {G5, "find_biggest_conn: K5, todos grau 4 -> v0 = 0",    testa_semente, &s_k5},
    {G5, "does_make_connection no grafo do Exemplo 1",       testa_adjacencia, NULL},
    {G5, "entrada vazia (n = 0): -1 e NULL",                 testa_entrada_vazia, NULL},
};

/* ------------------------------------------------------------------ */
/* Execucao isolada                                                     */
/* ------------------------------------------------------------------ */

/* Roda um teste em processo filho. Devolve 1 se passou; motivo em det. */
static int roda_isolado(const Teste *t, char *det, size_t cap) {
    int fd[2];
    det[0] = '\0';
    if (pipe(fd) != 0) {
        anexa(det, cap, "pipe() falhou");
        return 0;
    }
    fflush(NULL);
    pid_t pid = fork();
    if (pid < 0) {
        anexa(det, cap, "fork() falhou");
        close(fd[0]);
        close(fd[1]);
        return 0;
    }
    if (pid == 0) {
        close(fd[0]);
        alarm(TEMPO_LIMITE_S);
        /* silencia as mensagens das funcoes testadas (ex.: is_argc_correct) */
        if (!freopen("/dev/null", "w", stdout)) _exit(2);
        if (!freopen("/dev/null", "w", stderr)) _exit(2);
        char buf[TAM_DETALHE] = {0};
        int ok = t->fn(t->ctx, buf, sizeof buf);
        ssize_t w = write(fd[1], buf, strlen(buf));
        (void)w;
        _exit(ok ? 0 : 1);
    }

    close(fd[1]);
    size_t len = 0;
    ssize_t r;
    while (len < cap - 1 && (r = read(fd[0], det + len, cap - 1 - len)) > 0) len += (size_t)r;
    det[len] = '\0';
    close(fd[0]);

    int status = 0;
    waitpid(pid, &status, 0);
    if (WIFSIGNALED(status)) {
        int sig = WTERMSIG(status);
        const char *motivo = "terminou por sinal";
        if (sig == SIGSEGV) motivo = "falha de segmentacao (segfault)";
        else if (sig == SIGALRM) motivo = "tempo esgotado (laco infinito?)";
        else if (sig == SIGABRT) motivo = "abortou (assert falhou?)";
        anexa(det, cap, "%s%s [sinal %d]", len ? " | " : "", motivo, sig);
        return 0;
    }
    if (WIFEXITED(status) && WEXITSTATUS(status) == 0) return 1;
    if (det[0] == '\0') anexa(det, cap, "falhou (sem detalhes)");
    return 0;
}

/* Devolve a quantidade de casos que falharam. */
int run_heuristic_tests(void) {
    const int total = N_ARR(testes);
    int cor = isatty(STDOUT_FILENO);
    const char *verde = cor ? "\033[1;32m" : "";
    const char *verm  = cor ? "\033[1;31m" : "";
    const char *zero  = cor ? "\033[0m" : "";

    const Teste *aprov[MAX_TESTES], *reprov[MAX_TESTES];
    char motivos[MAX_TESTES][TAM_DETALHE];
    int n_aprov = 0, n_reprov = 0;

    printf("=== TESTES DA HEURISTICA ===\n");
    const char *grupo_atual = NULL;
    for (int i = 0; i < total && i < MAX_TESTES; ++i) {
        const Teste *t = &testes[i];
        if (grupo_atual == NULL || strcmp(t->grupo, grupo_atual) != 0) {
            grupo_atual = t->grupo;
            printf("\n--- %s ---\n", grupo_atual);
        }
        char det[TAM_DETALHE];
        if (roda_isolado(t, det, sizeof det)) {
            printf("%s[OK]%s     %s\n", verde, zero, t->nome);
            aprov[n_aprov++] = t;
        } else {
            printf("%s[FALHOU]%s %s\n", verm, zero, t->nome);
            printf("         -> %s\n", det);
            snprintf(motivos[n_reprov], TAM_DETALHE, "%s", det);
            reprov[n_reprov++] = t;
        }
    }

    printf("\n=== RESUMO ===\n");
    printf("Aprovados (%d):\n", n_aprov);
    for (int i = 0; i < n_aprov; ++i) printf("  %s+%s %s\n", verde, zero, aprov[i]->nome);
    printf("Reprovados (%d):\n", n_reprov);
    if (n_reprov == 0) printf("  (nenhum)\n");
    for (int i = 0; i < n_reprov; ++i) {
        printf("  %sx%s %s\n", verm, zero, reprov[i]->nome);
        printf("      %s\n", motivos[i]);
    }
    printf("=== %d/%d casos passaram ===\n", n_aprov, total);
    return n_reprov;
}
