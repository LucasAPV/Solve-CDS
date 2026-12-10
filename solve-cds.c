/*
    Trabalho Prático — Matemática Discreta
    Aplicação: solve-cds

    Integrantes:
    - Lucas Vilela     [@lucasAPV]          — 0125000
    - Rafaela Faria    [@rafalfaria]        — 0123491
    - Ana Clara        [@anaifinfo]         — 0123620
    - Pedro Lucas      [@pl-silveira]       — 0125343
    - Christiano Silva [@christianoeds]     — 0127565 

    Objetivo:
    Encontrar uma solução válida para o problema de alocação de nós
    de uma rede mesh em uma mina subterrânea, utilizando o Problema
    do Conjunto Dominante Conexo (CDS) e a heurística de Guha e Khuller.
    A solução gerada não garante a otimalidade, buscando apenas uma
    configuração válida. A implementação possui caráter genérico,
    podendo ser aplicada a outros problemas modeláveis por CDS.

    Compilação:
    gcc solve-cds.c -o solve-cds.bin -lm

    Execução:
    ./solve-cds.bin <arq-dist.dat> <limite-alcance> <arq-saida.dot>

    Ambiente de desenvolvimento:
    Linux (Ubuntu, Mint e Arch Linux [ultimo via WSL]), utilizando GCC.

    Data: 10/12/2026
 */

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>

#define MAX 500
#define TAM_NOME 64

/*
    * @LucasAPV

    * Para podermos dar mensagem de erro e relatorios de forma mais bem apresentada, criei funcoes para mudar a cor do texto apresentado

    * O modo de uso e simples, basta chamar a cor desejada antes do print que deseja fazer, e apos isso, de o reset das cores

    * Exemplo:
        * yellow(stdout);
        * printf("ESSE TEXTO SERA EM AMARELO!\n");
        * reset(stdout); // Volta as cores normais do terminal
    * O stream nada mais e onde o texto sera colocado:
        * stdout => Saida padrao
        * stderr => Saida de erro
        * FILE   => Um arquivo desejado
*/

void red(FILE *stream)
{
    fprintf(stream, "\033[1;31m");
}

void green(FILE *stream)
{
    fprintf(stream, "\033[1;32m");
}

void yellow(FILE *stream)
{
    fprintf(stream, "\033[1;33m");
}

void reset(FILE *stream)
{
    fprintf(stream, "\033[0m");
}

/*
    * @LucasAPV
    * Um macro que criei para poder ajudar no DEBUG do sistema.

    * Para usar, basta chamar o macro passando somente a variavel que quer, assim o output sera:
        * [DEBUG] nome_da_variavel = valor_da_variavel

    * Exemplo:
        * int idade = 10;
        * DBG(idade); // out: [DEBUG] idade = 10
*/

#define DBG(x)                                            \
    do                                                    \
    {                                                     \
        yellow(stdout);                                   \
        fprintf(stdout, "[DEBUG] %s = ", #x);             \
        reset(stdout);                                    \
        green(stdout);                                    \
        _Generic((x),                                     \
            int: fprintf(stdout, "%d", x),                \
            float: fprintf(stdout, "%f", x),              \
            double: fprintf(stdout, "%lf", x),            \
            char *: fprintf(stdout, "\"%s\"", x),         \
            char: fprintf(stdout, "'%c'", x),             \
            default: fprintf(stdout, "%p", (void *)(x))); \
        reset(stdout);                                    \
        fprintf(stdout, "\n");                            \
    } while (0)

void usage()
{
    yellow(stderr);
    fprintf(stderr, "[USAGE]");
    reset(stderr);
    fprintf(stderr, " ./solve-cds.bin");
    green(stderr);
    fprintf(stderr, " <arq-dist>");
    fprintf(stderr, " <limite>");
    fprintf(stderr, " <arq-saida.dot>\n");
    reset(stderr);
}

void error(FILE *stream)
{
    red(stream);
    fprintf(stream, "\n[ERROR]");
    reset(stream);
}

/*
    * @LucasAPV

    * Funcao auxiliar para conferir se o numero de argumentos passados foi a quantidade correta.
*/

int is_argc_correct(int argc)
{
    if (argc != 4)
    {
        error(stderr);
        fprintf(stderr, " QUANTIDADE DE PARAMENTROS INCORRETO!\n");
        usage();
        printf("\n");
        return 0;
    }

    return 1;
}

/*
 * @LucasAPV
 * Retorno qual no tem a maior quntidade de conexoes. Esse no e representado pela linha matriz
 */

int find_biggest_conn(int *adj_mtx[], int qty_cols)
{
    if (qty_cols <= 0)
        return -1;

    int best_node = 0;
    int max_conn = -1;

    for (int i = 0; i < qty_cols; ++i)
    {
        int sum = 0;
        int j = 0;
        for (j = 0; j < qty_cols; ++j)
        {
            if (i != j && adj_mtx[i][j] == 1)
                sum += adj_mtx[i][j];
        }

        if (sum > max_conn)
        {
            best_node = i;
            max_conn = sum;
        }
    }

    return best_node;
}

int does_make_connection(int *adj_mtx[], int line, int col)
{
    return adj_mtx[line][col];
}

int greed_most_gain(int *adj_mtx[], int *node_state, int qty_nodes){
    int best_node = -1;
    int max_gain = 0;
    for (int i = 0; i < qty_nodes; ++i) {
        if(node_state[i] != 1){
            continue;
        }

        int gain = 0;

        for (int j = 0; j < qty_nodes; ++j) {
            if(i != j && adj_mtx[i][j] == 1 && node_state[j] == 0){
                gain += 1;
            }
        }

        if (gain > max_gain)
        {
            max_gain = gain;
            best_node = i;
        }
    }

    return best_node;
}

void find_neighbors(int *adj_mtx[], int mtx_size, int *node_state, int node, int *not_covered_qty)
{
    /*
     * Se na matrix ha a conexao no no que o nosso node toca, entao marcaremos como covered (1)
     */

    if (node < 0 || node >= mtx_size)
        return;

    if (node_state[node] != 2)
    {
        if (node_state[node] == 0 && *not_covered_qty > 0)
        {
            *not_covered_qty -= 1;
        }

        node_state[node] = 2;
    }

    for (int i = 0; i < mtx_size; ++i)
    {
        if (node != i && adj_mtx[node][i] == 1 && node_state[i] == 0)
        {
            node_state[i] = 1;
            if (*not_covered_qty > 0)
            {
                *not_covered_qty -= 1;
            }
        }
    }
}

/*
 * @LucasAPV
 * Como forma de garantir que o array nao tera posicoes nulas, colocarei todas as suas posicoes como zero
 */

void init_arr_with_zeros(int *arr, int size)
{
    for (int i = 0; i < size; ++i)
    {
        arr[i] = 0;
    }
}

/*
    *@LucasAPV

    * int qty_nodes ~> quantiade max de nos, representado no texto por MAX.
*/

int *guha_keller_heuristic_cds_solve(int *adj_mtx[], int qty_cols, int qty_nodes)
{

    if (qty_nodes <= 0 || qty_cols <= 0)
    {
        return NULL;
    }

    int *dom_conx = malloc(sizeof(int) * qty_nodes);
    int *node_state = malloc(sizeof(int) * qty_nodes);

    if (!node_state || !dom_conx)
    {
        free(node_state);
        free(dom_conx);
        return NULL;
    }

    init_arr_with_zeros(dom_conx, qty_nodes);
    init_arr_with_zeros(node_state, qty_nodes);

    /*
     * No atual com a maior quantiade de conexoes
     */
    int current_node = find_biggest_conn(adj_mtx, qty_cols);
    dom_conx[current_node] = 2;
    int not_covered_qty = qty_nodes;

    while (not_covered_qty > 0 && current_node != -1)
    {
        /*
         * @LucasAPV
         * Vou selecinar todos que o atual toca, e ja atualizar a quantidade de nao cobertos
         */

        find_neighbors(adj_mtx, qty_cols, node_state, current_node, &not_covered_qty);
        dom_conx[current_node] = 2;

        if (not_covered_qty <= 0)
        {
            break;
        }

        current_node = greed_most_gain(adj_mtx, node_state, qty_nodes);

        /*
         * @LucasAPV
         * O loop continuara ate que acabe a quantiade de nos nao tocados seja zero.
         * E assim, garantimos que pegaremos os nos com maior qtd de vizinhos, a metodologia gulosa
         */
    }

    free(node_state);
    return dom_conx;
}

// @rafalfaria
// funcao para validar o limite de alcance passado na linha de comando

int validar_limite(const char *texto_limite, double *saida_limite)
{
    if (texto_limite == NULL || texto_limite[0] == '\0')
    {
        return 0; // FALSO
    }

    char *resto;
    double valor = strtod(texto_limite, &resto);

    if (resto == texto_limite)
    {
        return 0; // FALSO
    }

    if (*resto != '\0')
    {
        return 0; // FALSO
    }

    if (!isfinite(valor) || valor <= 0.0)
    {
        return 0; // FALSO
    }

    *saida_limite = (double)valor;
    return 1; // VERDADEIRO
}

//@rafalfaria
// funcao para validar os argumentos passados na linha de comando

int validar_argumentos(int argc, char *argv[], char **saida_arq_entrada, double *saida_limite, char **saida_arq_saida)
{
    if (!is_argc_correct(argc))
    {
        return 0; // FALSO
    }

    if (argv[1] == NULL || argv[1][0] == '\0')
    {
        error(stderr);
        fprintf(stderr, " Nome do arquivo de distancias vazio!\n");
        usage();
        return 0; // FALSO
    }

    if (!validar_limite(argv[2], saida_limite))
    {
        error(stderr);
        fprintf(stderr, " Limite de alcance invalido! Informe um numero real positivo.\n");
        usage();
        return 0; // FALSO
    }

    if (argv[3] == NULL || argv[3][0] == '\0')
    {
        error(stderr);
        fprintf(stderr, " Nome do arquivo de saida (.dot) vazio!\n");
        usage();
        return 0; // FALSO
    }

    *saida_arq_entrada = argv[1];
    *saida_arq_saida = argv[3];
    return 1; // VERDADEIRO
}

/*
 * Le o arquivo de distancias no formato:
 *   linha 1: n
 *   proximas n linhas: <indice> <rotulo>
 *   proximas n linhas: matriz de distancias n x n
 * Retorna 1 em caso de sucesso e 0 em caso de erro.
 */

void liberar_nomes(char **nomes, int n)
{
    if (nomes == NULL)
        return;

    for (int i = 0; i < n; ++i)
    {
        free(nomes[i]);
    }
    free(nomes);
}

void liberar_matriz_int(int **matriz, int n)
{
    if (matriz == NULL)
        return;

    for (int i = 0; i < n; ++i)
    {
        free(matriz[i]);
    }
    free(matriz);
}

int ler_arquivo_distancias(const char *caminho, int *saida_n, char ***saida_nomes, double **saida_D)
{

    FILE *arq = fopen(caminho, "r");

    if (!arq)
    {
        error(stderr);
        fprintf(stderr, " Nao foi possivel abrir o arquivo de distancias: %s\n", caminho);
        return 0; // FALSO
    }

    // quantidade de nos
    int n = 0;
    if (fscanf(arq, "%d", &n) != 1 || n <= 0)
    {
        error(stderr);
        fprintf(stderr, " Formato invalido: quantidade de nos deve ser positiva\n");
        fclose(arq);
        return 0; // FALSO
    }

    // limite de nos previsto no enunciado
    if (n > MAX)
    {
        error(stderr);
        fprintf(stderr, " Quantidade de nos (%d) maior que o maximo permitido (%d)\n", n, MAX);
        fclose(arq);
        return 0; // FALSO
    }

    char **nomes = malloc((size_t)n * sizeof(*nomes));
    double *D = malloc((size_t)n * (size_t)n * sizeof(*D));

    if (nomes == NULL || D == NULL)
    {
        error(stderr);
        fprintf(stderr, " Falha ao alocar memoria para o arquivo de distancias\n");
        free(nomes); // nenhum nome foi alocado ainda: libera so o vetor de ponteiros
        free(D);
        fclose(arq);
        return 0;
    }

    // ler e guardar os nomes dos nos
    for (int i = 0; i < n; ++i)
    {
        int indice = -1;
        nomes[i] = malloc(TAM_NOME);

        if (nomes[i] == NULL)
        {
            error(stderr);
            fprintf(stderr, " Falha ao alocar memoria para o nome do no %d\n", i);
            liberar_nomes(nomes, i + 1);
            free(D);
            fclose(arq);
            return 0;
        }

        if (fscanf(arq, "%d %63s", &indice, nomes[i]) != 2)
        {
            error(stderr);
            fprintf(stderr, " falha ao ler o nome do no %d\n", i);
            liberar_nomes(nomes, i + 1);
            free(D);
            fclose(arq);
            return 0; // FALSO
        }

        if (indice != i)
        {
            error(stderr);
            fprintf(stderr, " Indice do no nao corresponde a linha: %d, %d\n", i, indice);
            liberar_nomes(nomes, i + 1);
            free(D);
            fclose(arq);
            return 0; // FALSO
        }
    }

    // matriz de distancias n x n
    for (int i = 0; i < n; ++i)
    {
        for (int j = 0; j < n; ++j)
        {
            if (fscanf(arq, "%lf", &D[i * n + j]) != 1)
            {
                error(stderr);
                fprintf(stderr, " falha ao ler a distancia entre os nos %d e %d\n", i, j);
                liberar_nomes(nomes, n);
                free(D);
                fclose(arq);
                return 0; // FALSO
            }
        }
    }

    fclose(arq);
    *saida_n = n;
    *saida_nomes = nomes;
    *saida_D = D;
    return 1; // VERDADEIRO
}

void mtxcpy(int** destination, int** source, int mtx_size) {
  for (int i = 0; i < mtx_size; ++i)
    for (int j = 0; j < mtx_size; ++j)
      destination[i][j] = source[i][j];
}


int is_conexo_transitive(int n, int **mtx_adj) {
    if (n == 1)
    {
        return 1;
    }

    int **clone = malloc(sizeof(int *) * n);

    if (clone == NULL)
    {
        return -1; /* falha de alocacao */
    }

    for (int i = 0; i < n; ++i) {
      clone[i] = malloc(sizeof(int) * n);

      if (clone[i] == NULL)
      {
          liberar_matriz_int(clone, i); /* libera as linhas ja alocadas */
          return -1; /* falha de alocacao */
      }
    }

    mtxcpy(clone, mtx_adj, n);

    int has_changed = 1;

    while (has_changed != 0) {
      has_changed = 0;
      
      for (int line = 0; line < n; ++line) {
        for (int col = 0; col < n; ++col) {
          if (clone[line][col] == 1) {
            for (int k = 0; k < n; ++k) {
              if (clone[col][k] == 1 &&
                  clone[line][k] == 0) {
		clone[line][k] = 1;
		has_changed = 1;
              }
              
            }
          }
        }
      }
    }

    int conexo = 1;

    for (int line = 0; line < n && conexo; ++line) {
      for (int col = 0; col < n; ++col) {
        if (line != col && clone[line][col] == 0) {
	  conexo = 0;
	  break;
        }
      }
    }

    /* a copia so servia para o calculo do fecho: libera antes de sair */
    liberar_matriz_int(clone, n);

    return conexo;
}



int is_conexo_bfs(int n, int **mtx_adj){
    if (n == 1)
    {
        return 1;
    }

    /*
     * A ideia aqui é ver quais nos ja visitei, e coloca-los numa fila
     * Se a fila for totalmente nos do CDS, entao e conexo
     */
    int *visited = (int* ) calloc((size_t)n, sizeof(int));
    int *queue = (int* ) malloc((size_t)n * sizeof(int));

    if (!visited || !queue)
        {
            free(visited);
            free(queue);
            return -1; /* falha de alocacao */
        }

    int start = 0;
    int end = 0;
    int reached = 1;

    visited[0] = 1;
    queue[end++] = 0;

    /*
     * Estou conferindo se consigo alcancar todos os nos.
     */
    while(start < end)
    {
        int seen_node = queue[start++];

        for(int next = 0; next < n; ++next){
            if(!visited[next] && (mtx_adj[seen_node][next] ||mtx_adj[next][seen_node]))
            {
                visited[next] = 1;
                queue[end++] = next;
                reached++;
            }
        }
    }

    free(visited);
    free(queue);

    /*
     * Por isso, tenho que conferir com a quantidade de nos.
     * Logo, o grafo e conexo
     */
    return (reached == n) ? 1 : 0;
}

int construir_matriz_adjacencia(int n, const double *D, double limite_alcance, int **A)
{
    if(n <= 0) {
        red(stderr);
        fprintf(stderr, "\n[ERROR] ");
        reset(stderr);
        fprintf(stderr, "Matriz de tamanho zero.\n");
    }

    int total_arcos = 0;

    for (int i = 0; i < n; ++i)
    {
        for (int j = 0; j < n; ++j)
        {
            if (i != j && D[i * n + j] < limite_alcance)
            {
                A[i][j] = 1;
                total_arcos++;
            }
            else
            {
                A[i][j] = 0;
            }
        }
    }

    if (total_arcos < 2 * (n - 1))
    {
        error(stderr);
        fprintf(stderr, " O grafo nao e conexo, impossivel encontrar um conjunto dominante!\n");
        return -1;
    }

    int is_conex = is_conexo_transitive(n, A);

    if (is_conex < 0)
        {
            error(stderr);
            fprintf(stderr, " Falha de memoria ao verificar conectividade do grafo!\n");
            return -2;  //by @pl-silveira, alterei o valor de saída de -1 para -2 visando distinguir os casos de grafo não conexo do erro de memória. As logicas referentes a 'construir_matriz_adjacencia < 0' continuam válidas.
        }
    if (is_conex == 0)
    {
        error(stderr);
        fprintf(stderr, " O grafo nao e conexo, impossivel encontrar um conjunto dominante!\n");
        return -1;
    }

    return total_arcos;
}

/*
 * @christianoeds
 * Gera o arquivo de saida na linguagem DOT (Req. 06), descrevendo o grafo de alcance G_L
 * como um grafo nao direcionado (graph cds), que pode ser renderizado pelo GraphViz:
 *   dot -Tpdf saida.dot -o saida.pdf
 *
 * Parametros:
 *   caminho -> nome do arquivo .dot que sera criado (sobrescrito se ja existir)
 *   n       -> quantidade de nos do grafo
 *   nomes   -> rotulos dos nos, lidos do arquivo de distancias
 *   A       -> matriz de adjacencia n x n do grafo de alcance
 *   estado  -> vetor devolvido pela heuristica (2 = no pertence ao CDS)
 *
 * Retorno: 1 (VERDADEIRO) se o arquivo foi gravado com sucesso, 0 (FALSO) caso contrario.
 *
 * Logica:
 *   1. Todos os nos de V sao escritos com seu rotulo. Os nos do CDS (estado == 2), que
 *      receberao equipamento mesh, sao destacados em vermelho; os demais ficam brancos.
 *   2. Cada aresta e escrita uma unica vez, percorrendo apenas a metade superior da
 *      matriz (0 <= i < j < n), ja que A e simetrica.
 *   3. Arestas com as duas pontas no CDS tambem sao destacadas em vermelho, deixando
 *      visivel o caminho conexo formado pelos dispositivos mesh.
 */

int gerar_arquivo_dot(const char *caminho, int n, char **nomes, int **A, const int *estado)
{
    FILE *arq = fopen(caminho, "w");

    if (!arq)
    {
        error(stderr);
        fprintf(stderr, " Nao foi possivel criar o arquivo de saida: %s\n", caminho);
        return 0; // FALSO
    }

    fprintf(arq, "graph cds\n{\n");
    fprintf(arq, "    node [shape=box, style=filled];\n\n");

    // nos: vermelho se pertence ao CDS, branco caso contrario
    for (int i = 0; i < n; ++i)
    {
        if (estado[i] == 2)
        {
            fprintf(arq, "    %d [label=\"%s\", fillcolor=red, fontcolor=white];\n", i, nomes[i]);
        }
        else
        {
            fprintf(arq, "    %d [label=\"%s\", fillcolor=white];\n", i, nomes[i]);
        }
    }

    fprintf(arq, "\n");

    // arestas: j comeca em i + 1 para que cada aresta seja escrita uma unica vez
    for (int i = 0; i < n; ++i)
    {
        for (int j = i + 1; j < n; ++j)
        {
            if (A[i][j] != 1)
            {
                continue;
            }

            if (estado[i] == 2 && estado[j] == 2)
            {
                fprintf(arq, "    %d -- %d [color=red, penwidth=2];\n", i, j);
            }
            else
            {
                fprintf(arq, "    %d -- %d;\n", i, j);
            }
        }
    }

    fprintf(arq, "}\n");

    // o fclose descarrega o buffer no disco; se falhar, o arquivo pode ter ficado incompleto
    if (fclose(arq) != 0)
    {
        error(stderr);
        fprintf(stderr, " Falha ao gravar o arquivo de saida: %s\n", caminho);
        return 0; // FALSO
    }

    return 1; // VERDADEIRO
}

int get_mesh_total(int *state, int mtx_size){
    int total = 0;
    for (int i = 0; i < mtx_size; ++i) {
        if(state[i] == 2) {
          total++;
        }
    }

    return total;
}

/* @pl-silveira
output_terminal imprime o relatorio da solucao no formato exigido pelo enunciado (6.5 - Req. 05).
Parametros:
  names        => rotulos dos nos, lidos do arquivo de distancias
  reach        => limite de alcance L (em metros)
  mtx_adj      => matriz de adjacencia n x n do grafo de alcance G_L
  mtx_size     => quantidade de nos n
  arcs_total   => verifica se houve algum erro a partir da def construir_matriz_adjacencia para validar se a função deve ser chamada ou não. >= 0 é a contagem de arcos, == -1 é grafo desconexo e == -2 é erro de memória
  state        => vetor devolvido pela heuristica (2 = no do CDS). Pode ser
                  NULL quando o grafo e desconexo, pois nesse caso a
                  heuristica nao e executada
  is_connected => resultado da verificacao de conexidade (1 = conexo)
Logica:
  1. Conta cada arco de G_L uma unica vez (somente pares i < j com A[i][j] == 1)
  2. Imprime cabecalho, n, L, total de arcos e se o grafo e conexo.
  3. Se for desconexo, informa a inviabilidade e encerra sem tocar em 'state'.
  4. Se for conexo, imprime |Dc| e os nomes dos nos com estado == 2.
 */
void output_terminal(
    char **names,
    double reach,
    int **mtx_adj,
    int mtx_size,
    int arcs_total,
    int *state,
    int is_connected
    )
{
    if(arcs_total == -2) return; //Caso de erro de memória dado pela def construir_matriz_adjacencia, caso não dê erro, arcs_total será >= 0. Se der 'erro' por ser desconexo, retornará -1.

    /* cada arco e contado uma unica vez (i < j) */
    int total_arcs = 0;
    for (int i = 0; i < mtx_size; ++i)
    {
        for (int j = i + 1; j < mtx_size; ++j)
        {
            if (mtx_adj[i][j] == 1)
            {
                total_arcs++;
            }
        }
    }

    yellow(stdout);
    printf("Solucao CDS:\n");
    printf("===========\n");
    reset(stdout);
    printf("Total de nos (n): %d\n", mtx_size);
    printf("Limite de alcance (L): %.2f m\n", reach);
    printf("Total de arcos de G_L: %d\n", total_arcs);
    printf("Grafo de alcance conexo: %s\n", is_connected ? "SIM" : "NAO");

    /* grafo desconexo: apenas informa e encerra, sem usar 'state' */
    if (!is_connected)
    {
        printf("Execucao encerrada: nao ha cobertura conexa para o limite informado.\n");
        return;
    }

    /* protecao contra ponteiros invalidos no caso conexo */
    if (state == NULL || names == NULL)
    {
        fprintf(stderr, "[ERROR] Solucao do CDS indisponivel para impressao\n");
        return;
    }

    int mesh_total = get_mesh_total(state, mtx_size);

    printf("Total de nos mesh encontrados (|Dc|): %d\n", mesh_total);
    printf("Locais da mina que devem receber dispositivo mesh:\n");

    for (int i = 0; i < mtx_size; ++i)
    {
        if (state[i] == 2)
        {
            printf("%s\n", names[i]);
        }
    }
}

/*Primeiro de tudo, temos que tentar carregar o arquivo aqui dentro*/
int main(int argc, char *argv[])
{
    char *distances_file = NULL;
    char *output_file = NULL;

    // @rafalfaria
    // A partir daqui, usar sempre 'limite_alcance' na montagem do grafo

    double limite_alcance;

    int n = 0;
    char **nomes = NULL;
    double *D = NULL;
    int **A = NULL;

    // atualiza o valor de limite_alcance com a validacao do argumento passado na linha de comando

    if (!validar_argumentos(argc, argv, &distances_file, &limite_alcance, &output_file))
    {
        return 1;
    }

    if (!ler_arquivo_distancias(distances_file, &n, &nomes, &D))
    {
        return 1;
    }

    A = malloc((size_t)n * sizeof(*A));

    if (A == NULL)
    {
        error(stderr);
        fprintf(stderr, " Falha ao alocar a matriz de adjacencia\n");
        liberar_nomes(nomes, n);
        free(D);
        return 1;
    }

    for (int i = 0; i < n; ++i)
    {
        A[i] = malloc((size_t)n * sizeof(*A[i]));
        if (A[i] == NULL)
        {
            error(stderr);
            fprintf(stderr, " Falha ao alocar a matriz de adjacencia\n");
            liberar_matriz_int(A, i);
            liberar_nomes(nomes, n);
            free(D);
            return 1;
        }
    }

    int total_arcos = construir_matriz_adjacencia(n, D, limite_alcance, A);
    if (total_arcos < 0)
    {
        output_terminal(nomes, limite_alcance, A, n, total_arcos, NULL, 0); // by @pl-silveira, uso para chamar o relatorio para os casos desconexos
        liberar_matriz_int(A, n);
        liberar_nomes(nomes, n);
        free(D);
        return 1;
    }

    // @christianoeds
    // executa a heuristica do CDS: estado[i] == 2 indica que o no i recebera dispositivo mesh
    int *estado = guha_keller_heuristic_cds_solve(A, n, n);
    if (estado == NULL)
    {
        error(stderr);
        fprintf(stderr, " Falha ao executar a heuristica do CDS\n");
        liberar_matriz_int(A, n);
        liberar_nomes(nomes, n);
        free(D);
        return 1;
    }

    output_terminal(nomes, limite_alcance, A, n, total_arcos, estado, 1); //by @pl-silveira, uso para chamar o relatório dos casos conexos

    // grava o grafo de alcance no arquivo .dot, destacando os nos e arestas do CDS
    if (!gerar_arquivo_dot(output_file, n, nomes, A, estado))
    {
        free(estado);
        liberar_matriz_int(A, n);
        liberar_nomes(nomes, n);
        free(D);
        return 1;
    }

    green(stdout);
    printf("[OK]");
    reset(stdout);
    printf(" Arquivo DOT gerado em: %s\n", output_file);




    free(estado);
    liberar_matriz_int(A, n);
    liberar_nomes(nomes, n);
    free(D);
    return 0;
}
