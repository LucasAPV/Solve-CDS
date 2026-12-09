# Trabalho Prático — Matemática Discreta

## Aplicação: solve-cds

## Data de Entrega: 10/12/2026

## Participantes:

- [Lucas Vilela](https://github.com/lucasapv) — 0125000
- [Rafaela Faria](https://github.com/rafalfaria) — 0123491
- [Ana Clara](https://github.com/anaifinfo) — 0123620
- [Pedro Lucas](https://github.com/pl-silveira) — 0125343
- [Christiano Silva](https://github.com/christianoeds) — 0127565

## Objetivo do Arquivo:

O programa `solve-cds`, desenvolvido em linguagem C, tem como objetivo resolver um problema de alocação de nós de uma rede mesh em uma mina subterrânea, gerando uma solução válida por meio do Conjunto Dominante Conexo (CDS), através da Heurística de Guha e Khuller.

É válido ressaltar que o resultado gerado pelo código não garante a melhor resolução do problema, dado que ele apenas busca uma solução válida para o mesmo.

O código foi desenvolvido visando atender aos requisitos do trabalho, entretanto, o mesmo se aplica para qualquer escopo no qual seja possível resolver através de um CDS ao se passar como entrada um arquivo .dat com as distâncias entre os nós e definir um limite para conexão entre eles. Como exemplos de aplicação, podemos citar a seleção de centros de distribuição em sistemas logísticos. 

## Instruções de Compilação:

A compilação deverá ser feita utilizando o GCC (GNU Compiler Collection) e em um ambiente o mais próximo possível do Ambiente de Desenvolvimento, visando evitar erros e warnings causados por diferenças entre os ambientes.

Para compilar o projeto, basta executar o comando:

`gcc solve-cds.c -o solve-cds.bin -lm`

Após a compilação, basta executar:

`./solve-cds.bin <arq-dist> <limite-alcance> <arq-saida.dot>`

Note que, independentemente do nome dado ao arquivo executável, é imprescindível passar os seguintes argumentos:

- `<arq-dist>` — arquivo de entrada contendo as distâncias em formato .dat.
- `<limite-alcance>` — limite de alcance de comunicação a ser utilizado pelo programa.
- `<arq-saida.dot>` — nome do arquivo de saída no formato DOT.

## Ambiente de Desenvolvimento:

O projeto foi desenvolvido em máquinas Linux, utilizando as distribuições Ubuntu, Mint ou Arch Linux, sendo a última executada via WSL (Windows Subsystem for Linux).

Todas as máquinas utilizaram como compilador padrão o GCC (GNU Compiler Collection).