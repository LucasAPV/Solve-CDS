#include "test.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

/*
    * @LucasAPV
    * Funcao para alocar a matriz adjacente
*/


static int** alloc_adj_matrix(int n, const int flat[]) {
    int **mtx = malloc(sizeof(int*) * (size_t)n);
    if (!mtx) return NULL;

    for (int i = 0; i < n; ++i) {
        mtx[i] = malloc(sizeof(int) * (size_t)n);
        if (!mtx[i]) {
            for (int k = 0; k < i; ++k) {
                free(mtx[k]);
            }
            free(mtx);
            return NULL;
        }
        for (int j = 0; j < n; ++j) {
            mtx[i][j] = flat[i * n + j];
        }
    }
    return mtx;
}

static void free_adj_matrix(int **mtx, int n) {
    if (!mtx) return;
    for (int i = 0; i < n; ++i) {
        free(mtx[i]);
    }
    free(mtx);
}

/*
    * @LucasAPV
    * Bateria de testes de todas as funcoes cridas.
    * Se tudo funcionar como esperado, essa funcao deve executar sem problemas algum
*/


void run_test(int *adj_mtx[], int qty_cols, int qty_nodes, int want_argc) {
    printf("=== INICIANDO TESTES ===\n\n");

    /* Teste 1: is_argc_correct */
    if(want_argc){
        assert(is_argc_correct(4) == 1);
        assert(is_argc_correct(2) == 0);
    }

    /* Teste 2: init_arr_with_zeros */
    int check_arr[4] = {5, 6, 7, 8};
    init_arr_with_zeros(check_arr, 4);
    for (int i = 0; i < 4; ++i) {
        assert(check_arr[i] == 0);
    }

    /* Se matriz e nos forem passados pela main, testa diretamente neles */
    if (adj_mtx != NULL && qty_cols > 0 && qty_nodes > 0) {

        int top_node = find_biggest_conn(adj_mtx, qty_cols);
        assert(top_node >= 0 && top_node < qty_cols);

        int *dom = guha_keller_heuristic_cds_solve(adj_mtx, qty_cols, qty_nodes);
        assert(dom != NULL);
        for (int i = 0; i < qty_nodes; ++i) {
            printf("No %d -> estado: %d\n", i, dom[i]);
        }
        free(dom);
    } else {
        /* Fallback com grafo estrela padrao de 4 nos (no 0 conectado a 1, 2, 3) */
        const int n = 4;
        const int flat_graph[16] = {
            0, 1, 1, 1,
            1, 0, 0, 0,
            1, 0, 0, 0,
            1, 0, 0, 0
        };
        int **sample_adj = alloc_adj_matrix(n, flat_graph);
        int sample_nodes[4] = {0, 1, 2, 3};

        assert(sample_adj != NULL);
        assert(does_make_connection(sample_adj, 0, 1) == 1);
        assert(does_make_connection(sample_adj, 1, 2) == 0);
        assert(find_biggest_conn(sample_adj, n) == 0);

        int *dom = guha_keller_heuristic_cds_solve(sample_adj, n, n);
        assert(dom != NULL);
        assert(dom[0] == 2);

        yellow(stdout);
        printf("CDS DO ESTRELA: \n");
        reset(stdout);
        for(int i = 0; i < 4; ++i){
            printf("%d ", dom[i]);
        }
        printf("\n\n");

        free(dom);
        free_adj_matrix(sample_adj, n);

        // Fallback para Grafo Ciclico / Linha

        int tam_cic = 6;
        int *ciclico[tam_cic];

        for (int i = 0; i < tam_cic; ++i) {
            ciclico[i] = (int*) malloc((tam_cic)*sizeof(int));
        }

        for(int i = 0; i < tam_cic; ++i){
            for (int j = 0; j < tam_cic; ++j) {
                if(j == i + 1){
                    ciclico[i][j] = 1;
                    ciclico[j][i] = 1;
                } else if (ciclico[i][j] != 1){
                    ciclico[i][j] = 0;
                }
            }
        }

        int *dom_cic = guha_keller_heuristic_cds_solve(ciclico, tam_cic, tam_cic);

        yellow(stdout);
        printf("CDS DO CICLICO: \n");
        reset(stdout);
        for(int i = 0; i < tam_cic; ++i){
            printf("%d ", dom_cic[i]);
        }

        printf("\n\n");

        assert(dom_cic != NULL);

        assert(dom_cic[1] == 2);
        assert(dom_cic[2] == 2);
        assert(dom_cic[3] == 2);
        assert(dom_cic[4] == 2);


        //free(dom_cic);
        //free_adj_matrix(ciclico, tam_cic);

        // Fallback Haltere

        int tam_halt = 8;
        int *haltere[tam_halt];

        for (int i = 0; i < tam_halt; ++i) {
            haltere[i] = (int*) malloc((tam_halt)*sizeof(int));
        }

        for(int i = 0; i < tam_halt; ++i){
            for (int j = 0; j < tam_halt; ++j) {
                if(j == i + 1){
                    haltere[i][j] = 1;
                    haltere[j][i] = 1;
                } else if (haltere[i][j] != 1){
                    haltere[i][j] = 0;
                }
            }
        }

        haltere[0][2] = 1;
        haltere[2][0] = 1;
        haltere[5][7] = 1;
        haltere[7][5] = 1;

        int *dom_halt = guha_keller_heuristic_cds_solve(haltere, tam_halt, tam_halt);

        yellow(stdout);
        printf("CDS DO HALTERE: \n");
        reset(stdout);
        for(int i = 0; i < tam_halt; ++i){
            printf("%d ", dom_halt[i]);
        }

        printf("\n\n");
        assert(dom_halt != NULL);
        assert(dom_halt[2] == 2);
        assert(dom_halt[3] == 2);
        assert(dom_halt[4] == 2);
        assert(dom_halt[5] == 2);

        //free(dom_halt);
        //free_adj_matrix(haltere, tam_halt);
    }

    printf("=== TESTES CONCLUIDOS ===\n");
}