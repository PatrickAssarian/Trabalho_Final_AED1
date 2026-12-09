#include <stdio.h>
#include <stdlib.h>
#include <time.h>

/*
 * Gerador de Dados Fictícios — Operação Temporal (AED I)
 *
 * Uso:
 *   ./gerador [qtd_instalacoes] [qtd_equipes] [qtd_chamados] [arquivo_saida]
 *
 * Exemplo padrão (sem argumentos):
 *   ./gerador
 *   -> gera 10000 instalações, 12 equipes e 60 chamados/operações em "dados_ficticios.txt"
 *
 * Todos os nomes e unidades consumidoras são 100% fictícios e sintéticos.
 */

static const char *NOMES_RESIDENCIAIS[] = {
    "Residencia Familia Horizonte",
    "Condominio Vento Sul",
    "Morada das Araucarias",
    "Edificio Solar do Pampa",
    "Casa Verde Ficticia",
    "Vila Nova Esperanca",
    "Residencial Lagoa Azul",
    "Chacara Sao Pedro Ficticio"
};

static const char *NOMES_COMERCIAIS[] = {
    "Padaria Pao Quente Ficticia",
    "Supermercado Bom Preco Sul",
    "Farmacia Central Ficticia",
    "Loja Eletro Pampa",
    "Restaurante Sabor Gaucho",
    "Oficina Mecanica Rota Sul"
};

static const char *NOMES_INDUSTRIAIS[] = {
    "Metalurgica Pampa Sul S.A.",
    "Beneficiadora de Graos Pelotas Ficticia",
    "Fabrica Textil Rio Grande Ficticia",
    "Industria Ceramica Alvorada"
};

static const char *NOMES_ESSENCIAIS[] = {
    "Hospital Regional Ficticio Sul",
    "Estacao Bombeamento Agua ETA-Sul",
    "Pronto Socorro Municipal Ficticio",
    "Cruzamento Semaforico Av. Central",
    "Unidade Saude 24h Ficticia"
};

// Gerador pseudoaleatório simples de 32 bits (xorshift) para funcionar igual em Windows e Linux
static unsigned int estado_rng = 20261209u;

static unsigned int proximo_rand(void) {
    unsigned int x = estado_rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    estado_rng = x;
    return x;
}

int main(int argc, char *argv[]) {
    int qtd_inst = 10000;
    if (argc > 1) {
        qtd_inst = atoi(argv[1]);
    }

    int qtd_equipes = 12;
    if (argc > 2) {
        qtd_equipes = atoi(argv[2]);
    }

    int qtd_chamados = 60;
    if (argc > 3) {
        qtd_chamados = atoi(argv[3]);
    }

    const char *caminho_saida = "dados_ficticios.txt";
    if (argc > 4) {
        caminho_saida = argv[4];
    }

    if (qtd_inst <= 0 || qtd_equipes <= 0 || qtd_chamados < 0) {
        fprintf(stderr, "Uso: %s [qtd_instalacoes > 0] [qtd_equipes > 0] [qtd_chamados >= 0] [arquivo]\n", argv[0]);
        return 1;
    }

    int *ucs = malloc((size_t)qtd_inst * sizeof(int));
    if (ucs == NULL) {
        fprintf(stderr, "Erro ao alocar vetor temporario de UCs.\n");
        return 1;
    }

    // Cria UCs únicas (a partir de 100000) e embaralha com Fisher-Yates
    // para testar inserções variadas e rotações simples/duplas na Árvore AVL
    for (int i = 0; i < qtd_inst; i++) {
        ucs[i] = 100000 + i;
    }
    for (int i = qtd_inst - 1; i > 0; i--) {
        int j = (int)(proximo_rand() % (unsigned int)(i + 1));
        int tmp = ucs[i];
        ucs[i] = ucs[j];
        ucs[j] = tmp;
    }

    FILE *arq = fopen(caminho_saida, "w");
    if (arq == NULL) {
        fprintf(stderr, "Erro ao abrir arquivo '%s' para escrita.\n", caminho_saida);
        free(ucs);
        return 1;
    }

    fprintf(arq, "# Arquivo de dados ficticios gerado automaticamente para testes de AED I\n");
    fprintf(arq, "# Formato: INST;UC;TIPO;TITULAR | EQUIPE;TIPO;NOME | CHAMADO;UC;TIPO | DESPACHAR | ENCERRAR;EQUIPE | CANCELAR;UC\n\n");

    // 1. Gera instalações fictícias
    for (int i = 0; i < qtd_inst; i++) {
        unsigned int sorteio = proximo_rand() % 100;
        int tipo;
        const char *base_nome;

        if (sorteio < 60) {
            tipo = 0; // Residencial (60%)
            base_nome = NOMES_RESIDENCIAIS[proximo_rand() % 8];
        } else if (sorteio < 82) {
            tipo = 1; // Comercial (22%)
            base_nome = NOMES_COMERCIAIS[proximo_rand() % 6];
        } else if (sorteio < 92) {
            tipo = 2; // Industrial (10%)
            base_nome = NOMES_INDUSTRIAIS[proximo_rand() % 4];
        } else {
            tipo = 3; // Serviço essencial (8%)
            base_nome = NOMES_ESSENCIAIS[proximo_rand() % 5];
        }

        fprintf(arq, "INST;%d;%d;%s %d\n", ucs[i], tipo, base_nome, i + 1);
    }

    fprintf(arq, "\n# Equipes de campo ficticias\n");
    for (int e = 1; e <= qtd_equipes; e++) {
        // Aproximadamente 1/3 Linha Viva (0) e 2/3 Rede (1)
        int tipo_eq;
        if (e % 3 == 1) {
            tipo_eq = 0;
        } else {
            tipo_eq = 1;
        }
        fprintf(arq, "EQUIPE;%d;Equipe %02d\n", tipo_eq, e);
    }

    fprintf(arq, "\n# Simulacao de chamados e operacoes durante o temporal\n");
    int limite_amostra;
    if (qtd_chamados < qtd_inst) {
        limite_amostra = qtd_chamados;
    } else {
        limite_amostra = qtd_inst;
    }
    for (int c = 0; c < limite_amostra; c++) {
        int uc_escolhida = ucs[c];
        int tipo_ch = (int)(proximo_rand() % 4);
        fprintf(arq, "CHAMADO;%d;%d\n", uc_escolhida, tipo_ch);

        // A cada 10 chamados, simula uma tentativa de ligação duplicada do mesmo cliente
        if (c % 10 == 3) {
            fprintf(arq, "CHAMADO;%d;%d\n", uc_escolhida, tipo_ch);
        }

        // Cancela alguns chamados antes do despacho para povoar o histórico com cancelados
        if (c % 12 == 5) {
            fprintf(arq, "CANCELAR;%d\n", uc_escolhida);
        }
    }

    // Despacha uma rodada inicial de equipes, encerra algumas e despacha novamente
    int rodadas_despacho;
    if (qtd_equipes < limite_amostra) {
        rodadas_despacho = qtd_equipes;
    } else {
        rodadas_despacho = limite_amostra;
    }
    for (int d = 0; d < rodadas_despacho; d++) {
        fprintf(arq, "DESPACHAR\n");
    }

    for (int e = 1; e <= qtd_equipes; e += 2) {
        fprintf(arq, "ENCERRAR;Equipe %02d\n", e);
    }

    for (int d = 0; d < rodadas_despacho / 2; d++) {
        fprintf(arq, "DESPACHAR\n");
    }

    for (int e = 2; e <= qtd_equipes; e += 2) {
        fprintf(arq, "ENCERRAR;Equipe %02d\n", e);
    }

    fclose(arq);
    free(ucs);

    printf("Arquivo '%s' gerado com sucesso!\n", caminho_saida);
    printf("  - Instalacoes ficticias: %d\n", qtd_inst);
    printf("  - Equipes ficticias:     %d\n", qtd_equipes);
    printf("  - Chamados simulados:    %d\n", limite_amostra);
    return 0;
}
