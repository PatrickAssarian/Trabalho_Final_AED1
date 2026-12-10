#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "historico.h"

// Inicializa o histórico vazio
void historico_iniciar(Historico *hist) {
    hist->inicio = NULL;
    hist->fim = NULL;
    hist->quantidade = 0;
}

// Aloca uma única vez o Chamado e seu NodoChamado na abertura
NodoChamado *criar_nodo_chamado(int uc, TipoChamado tipo, int urgencia, long ordem_chegada) {
    Chamado *ch = malloc(sizeof(Chamado));
    if (ch == NULL) {
        return NULL;
    }

    ch->uc = uc;
    ch->tipo = tipo;
    ch->urgencia = urgencia;
    ch->ordem_chegada = ordem_chegada;
    ch->nome_equipe[0] = '\0';
    ch->status = CHAMADO_ABERTO;

    NodoChamado *nodo = malloc(sizeof(NodoChamado));
    if (nodo == NULL) {
        free(ch);
        return NULL;
    }

    nodo->chamado = ch;
    nodo->ant = NULL;
    nodo->prox = NULL;
    return nodo;
}

// Insere um nó já alocado no fim da Lista Duplamente Encadeada em O(1)
void historico_inserir_nodo(Historico *hist, NodoChamado *nodo) {
    if (hist == NULL || nodo == NULL) {
        return;
    }

    nodo->prox = NULL;

    if (hist->inicio == NULL) {
        nodo->ant = NULL;
        hist->inicio = nodo;
    } else {
        hist->fim->prox = nodo;
        nodo->ant = hist->fim;
    }

    hist->fim = nodo;
    hist->quantidade++;
}

// Libera todos os nós e chamados armazenados no histórico
void historico_liberar(Historico *hist) {
    if (hist == NULL) {
        return;
    }

    NodoChamado *atual = hist->inicio;
    while (atual != NULL) {
        NodoChamado *proximo = atual->prox;
        free(atual->chamado);
        free(atual);
        atual = proximo;
    }

    hist->inicio = NULL;
    hist->fim = NULL;
    hist->quantidade = 0;
}

// Exibe uma linha de resumo de um chamado
void exibir_chamado_resumo(const Chamado *ch) {
    if (ch == NULL) {
        return;
    }
    const char *equipe;
    if (ch->nome_equipe[0] != '\0') {
        equipe = ch->nome_equipe;
    } else {
        equipe = "(nenhuma)";
    }
    printf("  [#%ld] UC: %-8d | Tipo: %-25s | Urgencia: %-21s | Status: %-14s | Equipe: %s\n",
           ch->ordem_chegada,
           ch->uc,
           tipo_chamado_str(ch->tipo),
           urgencia_chamado_str(ch->urgencia),
           status_chamado_str(ch->status),
           equipe);
}

// Navega pelo histórico em páginas de 5 chamados avançando (prox) e voltando (ant)
void historico_navegar(const Historico *hist) {
    if (hist == NULL || hist->inicio == NULL) {
        printf("\n[Historico] Nenhum chamado encerrado ou cancelado no historico ainda.\n");
        return;
    }

    int total_paginas = (hist->quantidade + TAMANHO_PAGINA_HISTORICO - 1) / TAMANHO_PAGINA_HISTORICO;
    int pagina_atual = 1;
    NodoChamado *inicio_pagina = hist->inicio;
    char buffer[32];

    while (1) {
        printf("\n==================== HISTORICO DE CHAMADOS (Pagina %d de %d | Total: %d) ====================\n",
               pagina_atual, total_paginas, hist->quantidade);

        NodoChamado *cursor = inicio_pagina;
        int exibidos = 0;
        while (cursor != NULL && exibidos < TAMANHO_PAGINA_HISTORICO) {
            exibir_chamado_resumo(cursor->chamado);
            cursor = cursor->prox;
            exibidos++;
        }

        printf("-------------------------------------------------------------------------------------------\n");
        printf("Comandos: [P] Proxima pagina | [A] Pagina anterior | [S] Sair da navegacao: ");

        if (fgets(buffer, sizeof(buffer), stdin) == NULL) {
            break;
        }

        char opcao = (char)toupper((unsigned char)buffer[0]);
        if (opcao == 'S' || opcao == '0') {
            break;
        } else if (opcao == 'P') {
            if (cursor != NULL) {
                inicio_pagina = cursor;
                pagina_atual++;
            } else {
                printf("  -> Voce ja esta na ultima pagina.\n");
            }
        } else if (opcao == 'A') {
            if (inicio_pagina->ant != NULL) {
                int passos = 0;
                while (inicio_pagina->ant != NULL && passos < TAMANHO_PAGINA_HISTORICO) {
                    inicio_pagina = inicio_pagina->ant;
                    passos++;
                }
                pagina_atual--;
            } else {
                printf("  -> Voce ja esta na primeira pagina.\n");
            }
        } else {
            printf("  -> Opcao invalida. Use P, A ou S.\n");
        }
    }
}

// Consulta estratégica 1: chamados concluídos por uma equipe
int historico_consultar_por_equipe(const Historico *hist, const char *nome_equipe) {
    if (hist == NULL || nome_equipe == NULL) {
        return 0;
    }

    int encontrados = 0;
    printf("\n--- Historico: Chamados atendidos pela equipe '%s' ---\n", nome_equipe);
    for (NodoChamado *atual = hist->inicio; atual != NULL; atual = atual->prox) {
        if (atual->chamado->status == CHAMADO_CONCLUIDO &&
            strcmp(atual->chamado->nome_equipe, nome_equipe) == 0) {
            exibir_chamado_resumo(atual->chamado);
            encontrados++;
        }
    }
    if (encontrados == 0) {
        printf("  Nenhum chamado concluido encontrado para esta equipe.\n");
    } else {
        printf("  Total encontrado: %d chamado(s).\n", encontrados);
    }
    return encontrados;
}

// Consulta estratégica 2: chamados de uma instalação (UC)
int historico_consultar_por_uc(const Historico *hist, int uc) {
    if (hist == NULL) {
        return 0;
    }

    int encontrados = 0;
    printf("\n--- Historico: Chamados da instalacao UC %d ---\n", uc);
    for (NodoChamado *atual = hist->inicio; atual != NULL; atual = atual->prox) {
        if (atual->chamado->uc == uc) {
            exibir_chamado_resumo(atual->chamado);
            encontrados++;
        }
    }
    if (encontrados == 0) {
        printf("  Nenhum chamado registrado no historico para a UC %d.\n", uc);
    } else {
        printf("  Total encontrado: %d chamado(s).\n", encontrados);
    }
    return encontrados;
}

// Consulta estratégica 3: chamados cancelados
int historico_consultar_cancelados(const Historico *hist) {
    if (hist == NULL) {
        return 0;
    }

    int encontrados = 0;
    printf("\n--- Historico: Chamados Cancelados ---\n");
    for (NodoChamado *atual = hist->inicio; atual != NULL; atual = atual->prox) {
        if (atual->chamado->status == CHAMADO_CANCELADO) {
            exibir_chamado_resumo(atual->chamado);
            encontrados++;
        }
    }
    if (encontrados == 0) {
        printf("  Nenhum chamado cancelado no historico.\n");
    } else {
        printf("  Total de cancelados: %d chamado(s).\n", encontrados);
    }
    return encontrados;
}

// Consulta estratégica 4: chamados por tipo
int historico_consultar_por_tipo(const Historico *hist, TipoChamado tipo) {
    if (hist == NULL) {
        return 0;
    }

    int encontrados = 0;
    printf("\n--- Historico: Chamados do tipo '%s' ---\n", tipo_chamado_str(tipo));
    for (NodoChamado *atual = hist->inicio; atual != NULL; atual = atual->prox) {
        if (atual->chamado->tipo == tipo) {
            exibir_chamado_resumo(atual->chamado);
            encontrados++;
        }
    }
    if (encontrados == 0) {
        printf("  Nenhum chamado deste tipo no historico.\n");
    } else {
        printf("  Total encontrado: %d chamado(s).\n", encontrados);
    }
    return encontrados;
}
