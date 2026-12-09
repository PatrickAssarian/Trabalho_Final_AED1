#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "despacho.h"

void equipes_iniciar(GerenciadorEquipes *g) {
    if (g == NULL) {
        return;
    }
    fila_iniciar(&g->disponiveis_linha_viva);
    fila_iniciar(&g->disponiveis_rede);
    g->em_atendimento = NULL;
    g->qtd_em_atendimento = 0;
    g->total_equipes = 0;
}

void equipes_liberar(GerenciadorEquipes *g) {
    if (g == NULL) {
        return;
    }

    fila_liberar(&g->disponiveis_linha_viva);
    fila_liberar(&g->disponiveis_rede);

    // Libera também equipes (e seus chamados ativos) que estivessem em campo ao encerrar o sistema
    NodoEquipe *atual = g->em_atendimento;
    while (atual != NULL) {
        NodoEquipe *prox = atual->prox;
        if (atual->nodo_chamado != NULL) {
            free(atual->nodo_chamado->chamado);
            free(atual->nodo_chamado);
        }
        free(atual->equipe);
        free(atual);
        atual = prox;
    }

    g->em_atendimento = NULL;
    g->qtd_em_atendimento = 0;
    g->total_equipes = 0;
}

static const Equipe *buscar_na_fila(const FilaEquipes *fila, const char *nome) {
    for (const NodoEquipe *n = fila->inicio; n != NULL; n = n->prox) {
        if (strcmp(n->equipe->nome, nome) == 0) {
            return n->equipe;
        }
    }
    return NULL;
}

const Equipe *equipes_buscar_por_nome(const GerenciadorEquipes *g, const char *nome) {
    if (g == NULL || nome == NULL) {
        return NULL;
    }

    const Equipe *eq = buscar_na_fila(&g->disponiveis_linha_viva, nome);
    if (eq != NULL) {
        return eq;
    }

    eq = buscar_na_fila(&g->disponiveis_rede, nome);
    if (eq != NULL) {
        return eq;
    }

    for (const NodoEquipe *n = g->em_atendimento; n != NULL; n = n->prox) {
        if (strcmp(n->equipe->nome, nome) == 0) {
            return n->equipe;
        }
    }

    return NULL;
}

int equipes_cadastrar(GerenciadorEquipes *g, const char *nome, TipoEquipe tipo) {
    if (g == NULL || nome == NULL || nome[0] == '\0') {
        return -1;
    }

    // Regra (pág. 2): o nome da equipe é único
    if (equipes_buscar_por_nome(g, nome) != NULL) {
        return 0;
    }

    NodoEquipe *nodo = criar_nodo_equipe(nome, tipo);
    if (nodo == NULL) {
        return -1;
    }

    if (tipo == EQUIPE_LINHA_VIVA) {
        fila_enqueue_nodo(&g->disponiveis_linha_viva, nodo);
    } else {
        fila_enqueue_nodo(&g->disponiveis_rede, nodo);
    }

    g->total_equipes++;
    return 1;
}

static FilaEquipes *obter_fila_por_tipo(GerenciadorEquipes *g, TipoEquipe tipo) {
    if (tipo == EQUIPE_LINHA_VIVA) {
        return &g->disponiveis_linha_viva;
    } else {
        return &g->disponiveis_rede;
    }
}

// Vincula o NodoEquipe* e o NodoChamado* já existentes e insere a equipe na lista em_atendimento (zero malloc!)
static void vincular_e_enviar_a_campo(GerenciadorEquipes *g, NodoEquipe *nodo_eq, NodoChamado *nodo_ch) {
    Chamado *ch = nodo_ch->chamado;
    Equipe *eq = nodo_eq->equipe;

    ch->status = CHAMADO_EM_ATENDIMENTO;
    strncpy(ch->nome_equipe, eq->nome, sizeof(ch->nome_equipe) - 1);
    ch->nome_equipe[sizeof(ch->nome_equipe) - 1] = '\0';

    eq->status = EQUIPE_EM_ATENDIMENTO;
    eq->chamado_atual = ch;

    nodo_eq->nodo_chamado = nodo_ch;

    // Insere o MESMO NodoEquipe* no início da lista simplesmente encadeada de atendimento em O(1)
    nodo_eq->prox = g->em_atendimento;
    g->em_atendimento = nodo_eq;
    g->qtd_em_atendimento++;
}

int equipes_despachar_proximo(GerenciadorEquipes *g, CentralChamados *central) {
    if (g == NULL || central == NULL || central_vazia(central)) {
        printf("\n[Despacho] Nao ha chamados pendentes na Central no momento.\n");
        return 0;
    }

    const Chamado *topo = central_consultar_proximo(central);
    TipoEquipe tipo_ideal = equipe_adequada_para_chamado(topo->tipo);
    FilaEquipes *fila_ideal = obter_fila_por_tipo(g, tipo_ideal);

    // Caso 1: há equipe disponível do tipo exigido pelo chamado mais urgente do topo
    if (!fila_vazia(fila_ideal)) {
        NodoChamado *nodo_ch = central_extrair_proximo(central);
        NodoEquipe *nodo_eq = fila_dequeue_nodo(fila_ideal);
        vincular_e_enviar_a_campo(g, nodo_eq, nodo_ch);

        printf("\n[Despacho] Equipe '%s' (%s) despachada para o chamado #%ld (UC %d - %s | Urgencia %d).\n",
               nodo_eq->equipe->nome,
               tipo_equipe_str(nodo_eq->equipe->tipo),
               nodo_ch->chamado->ordem_chegada,
               nodo_ch->chamado->uc,
               tipo_chamado_str(nodo_ch->chamado->tipo),
               nodo_ch->chamado->urgencia);
        return 1;
    }

    // Caso 2: falta equipe para o chamado do topo -> sistema NÃO trava!
    printf("\n[Aviso de Falta de Equipe] O chamado mais urgente (#%ld | UC %d | %s) exige equipe '%s', "
           "mas nao ha nenhuma disponivel.\n",
           topo->ordem_chegada,
           topo->uc,
           tipo_chamado_str(topo->tipo),
           tipo_equipe_str(tipo_ideal));

    // Verifica se o outro tipo de equipe está ocioso e se há chamado compatível na fila
    TipoEquipe tipo_alternativo;
    if (tipo_ideal == EQUIPE_LINHA_VIVA) {
        tipo_alternativo = EQUIPE_REDE;
    } else {
        tipo_alternativo = EQUIPE_LINHA_VIVA;
    }
    FilaEquipes *fila_alternativa = obter_fila_por_tipo(g, tipo_alternativo);

    if (!fila_vazia(fila_alternativa)) {
        NodoChamado *nodo_alt = central_extrair_proximo_compativel(central, tipo_alternativo);
        if (nodo_alt != NULL) {
            NodoEquipe *nodo_eq = fila_dequeue_nodo(fila_alternativa);
            vincular_e_enviar_a_campo(g, nodo_eq, nodo_alt);

            printf("[Despacho Alternativo] Para nao deixar equipes ociosas, a equipe '%s' (%s) foi "
                   "despachada para o chamado compativel #%ld (UC %d - %s).\n",
                   nodo_eq->equipe->nome,
                   tipo_equipe_str(nodo_eq->equipe->tipo),
                   nodo_alt->chamado->ordem_chegada,
                   nodo_alt->chamado->uc,
                   tipo_chamado_str(nodo_alt->chamado->tipo));
            return 2;
        }
    }

    printf("[Despacho] Nenhuma equipe compativel disponivel para os chamados pendentes. A central segue operando.\n");
    return -1;
}

int equipes_encerrar_atendimento(GerenciadorEquipes *g,
                                 RegistroInstalacoes *reg,
                                 Historico *hist,
                                 const char *nome_equipe) {
    if (g == NULL || reg == NULL || hist == NULL || nome_equipe == NULL) {
        return 0;
    }

    NodoEquipe *anterior = NULL;
    NodoEquipe *atual = g->em_atendimento;

    while (atual != NULL && strcmp(atual->equipe->nome, nome_equipe) != 0) {
        anterior = atual;
        atual = atual->prox;
    }

    if (atual == NULL) {
        return 0; // Equipe não está em atendimento
    }

    // 1. Retira o NodoEquipe* da lista em_atendimento (apenas ajustando ponteiros, sem free!)
    if (anterior == NULL) {
        g->em_atendimento = atual->prox;
    } else {
        anterior->prox = atual->prox;
    }
    atual->prox = NULL;
    g->qtd_em_atendimento--;

    // 2. Finaliza o chamado e restaura a energia da instalação
    NodoChamado *nodo_ch = atual->nodo_chamado;
    if (nodo_ch != NULL) {
        nodo_ch->chamado->status = CHAMADO_CONCLUIDO;

        Instalacao *inst = instalacoes_buscar(reg, nodo_ch->chamado->uc);
        if (inst != NULL) {
            inst->status = INST_COM_ENERGIA;
        }

        // Move o MESMO NodoChamado* diretamente para o fim do Histórico!
        historico_inserir_nodo(hist, nodo_ch);
    }

    // 3. Devolve o MESMO NodoEquipe* para o fim da Fila FIFO do seu tipo!
    atual->nodo_chamado = NULL;
    atual->equipe->chamado_atual = NULL;
    atual->equipe->status = EQUIPE_DISPONIVEL;

    FilaEquipes *fila_destino = obter_fila_por_tipo(g, atual->equipe->tipo);
    fila_enqueue_nodo(fila_destino, atual);

    return 1;
}

const Equipe *equipes_consultar_por_instalacao(const GerenciadorEquipes *g, int uc) {
    if (g == NULL) {
        return NULL;
    }
    for (const NodoEquipe *n = g->em_atendimento; n != NULL; n = n->prox) {
        if (n->equipe->chamado_atual != NULL && n->equipe->chamado_atual->uc == uc) {
            return n->equipe;
        }
    }
    return NULL;
}

void exibir_equipe(const Equipe *eq) {
    if (eq == NULL) {
        return;
    }
    if (eq->status == EQUIPE_DISPONIVEL || eq->chamado_atual == NULL) {
        printf("  Equipe: %-16s | Tipo: %-12s | Status: Disponivel\n",
               eq->nome,
               tipo_equipe_str(eq->tipo));
    } else {
        printf("  Equipe: %-16s | Tipo: %-12s | Status: Em atendimento -> Chamado #%ld (UC %d - %s)\n",
               eq->nome,
               tipo_equipe_str(eq->tipo),
               eq->chamado_atual->ordem_chegada,
               eq->chamado_atual->uc,
               tipo_chamado_str(eq->chamado_atual->tipo));
    }
}

void equipes_listar_disponiveis(const GerenciadorEquipes *g) {
    if (g == NULL) {
        return;
    }
    printf("\n--- Equipes Disponiveis (por ordem de preferencia FIFO) ---\n");
    printf("  [Linha Viva - %d disponivel(is)]:\n", g->disponiveis_linha_viva.quantidade);
    if (fila_vazia(&g->disponiveis_linha_viva)) {
        printf("    (nenhuma)\n");
    } else {
        for (const NodoEquipe *n = g->disponiveis_linha_viva.inicio; n != NULL; n = n->prox) {
            exibir_equipe(n->equipe);
        }
    }

    printf("  [Rede - %d disponivel(is)]:\n", g->disponiveis_rede.quantidade);
    if (fila_vazia(&g->disponiveis_rede)) {
        printf("    (nenhuma)\n");
    } else {
        for (const NodoEquipe *n = g->disponiveis_rede.inicio; n != NULL; n = n->prox) {
            exibir_equipe(n->equipe);
        }
    }
}

void equipes_listar_em_atendimento(const GerenciadorEquipes *g) {
    if (g == NULL) {
        return;
    }
    printf("\n--- Equipes em Atendimento em Campo (Total: %d) ---\n", g->qtd_em_atendimento);
    if (g->em_atendimento == NULL) {
        printf("  Nenhuma equipe em atendimento no momento.\n");
        return;
    }
    for (const NodoEquipe *n = g->em_atendimento; n != NULL; n = n->prox) {
        exibir_equipe(n->equipe);
    }
}

void equipes_listar_todas(const GerenciadorEquipes *g) {
    if (g == NULL) {
        return;
    }
    printf("\n==================== TODAS AS EQUIPES CADASTRADAS (Total: %d) ====================\n",
           g->total_equipes);
    if (g->total_equipes == 0) {
        printf("  Nenhuma equipe cadastrada.\n");
        return;
    }
    equipes_listar_disponiveis(g);
    equipes_listar_em_atendimento(g);
}
