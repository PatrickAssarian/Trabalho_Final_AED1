#include <stdio.h>
#include <stdlib.h>
#include "chamados.h"

// -------------------- Funções internas do Min-Heap --------------------

// Retorna 1 se o chamado 'a' deve ser atendido ANTES do chamado 'b'.
// Regra (pág. 4 e 5): menor número de urgência vence (1 < 2 < 3);
// em caso de empate, menor ordem_chegada (chamado mais antigo) vence.
static int tem_maior_prioridade(const Chamado *a, const Chamado *b) {
    if (a->urgencia != b->urgencia) {
        return a->urgencia < b->urgencia;
    }
    return a->ordem_chegada < b->ordem_chegada;
}

static void trocar_ponteiros_heap(NodoChamado **a, NodoChamado **b) {
    NodoChamado *temp = *a;
    *a = *b;
    *b = temp;
}

// Heapify-Up: sobe o elemento recém-inserido até restaurar o Min-Heap em O(log n)
static void heap_sobe(CentralChamados *c, int i) {
    while (i > 0) {
        int pai = (i - 1) / 2;
        if (tem_maior_prioridade(c->itens[i]->chamado, c->itens[pai]->chamado)) {
            trocar_ponteiros_heap(&c->itens[i], &c->itens[pai]);
            i = pai;
        } else {
            break;
        }
    }
}

// Heapify-Down: desce o elemento a partir de 'i' trocando com o filho mais prioritário em O(log n)
static void heap_desce(CentralChamados *c, int i) {
    while (1) {
        int esq = 2 * i + 1;
        int dir = 2 * i + 2;
        int mais_prioritario = i;

        if (esq < c->tamanho &&
            tem_maior_prioridade(c->itens[esq]->chamado, c->itens[mais_prioritario]->chamado)) {
            mais_prioritario = esq;
        }

        if (dir < c->tamanho &&
            tem_maior_prioridade(c->itens[dir]->chamado, c->itens[mais_prioritario]->chamado)) {
            mais_prioritario = dir;
        }

        if (mais_prioritario == i) {
            break;
        }

        trocar_ponteiros_heap(&c->itens[i], &c->itens[mais_prioritario]);
        i = mais_prioritario;
    }
}

static int garantir_capacidade(CentralChamados *c) {
    if (c->tamanho < c->capacidade) {
        return 1;
    }

    int nova_cap = (c->capacidade > 0) ? (c->capacidade * 2) : CAPACIDADE_INICIAL_HEAP;
    NodoChamado **novo_vetor = realloc(c->itens, (size_t)nova_cap * sizeof(NodoChamado *));
    if (novo_vetor == NULL) {
        return 0;
    }

    c->itens = novo_vetor;
    c->capacidade = nova_cap;
    return 1;
}

// Remove um elemento em qualquer posição 'idx' do Heap e restaura a propriedade de Min-Heap
static NodoChamado *remover_indice_heap(CentralChamados *c, int idx) {
    if (idx < 0 || idx >= c->tamanho) {
        return NULL;
    }

    NodoChamado *removido = c->itens[idx];
    c->tamanho--;

    if (idx < c->tamanho) {
        c->itens[idx] = c->itens[c->tamanho];
        heap_sobe(c, idx);
        heap_desce(c, idx);
    }

    c->itens[c->tamanho] = NULL;
    return removido;
}

// -------------------- Interface pública da Central de Chamados --------------------

int central_iniciar(CentralChamados *central) {
    if (central == NULL) {
        return 0;
    }

    central->itens = malloc(CAPACIDADE_INICIAL_HEAP * sizeof(NodoChamado *));
    if (central->itens == NULL) {
        central->tamanho = 0;
        central->capacidade = 0;
        central->contador_chegada = 0;
        return 0;
    }

    central->tamanho = 0;
    central->capacidade = CAPACIDADE_INICIAL_HEAP;
    central->contador_chegada = 0;
    return 1;
}

void central_liberar(CentralChamados *central) {
    if (central == NULL) {
        return;
    }

    // Libera chamados que ainda estavam aguardando na fila ao fechar o sistema
    for (int i = 0; i < central->tamanho; i++) {
        if (central->itens[i] != NULL) {
            free(central->itens[i]->chamado);
            free(central->itens[i]);
        }
    }

    free(central->itens);
    central->itens = NULL;
    central->tamanho = 0;
    central->capacidade = 0;
}

int central_vazia(const CentralChamados *central) {
    return (central == NULL || central->tamanho == 0);
}

int central_abrir_chamado(CentralChamados *central,
                          RegistroInstalacoes *reg,
                          int uc,
                          TipoChamado tipo,
                          Chamado **chamado_aberto_out) {
    if (chamado_aberto_out != NULL) {
        *chamado_aberto_out = NULL;
    }
    if (central == NULL || reg == NULL) {
        return -2;
    }

    // 1. Localiza a instalação pela UC na Árvore AVL em O(log n)
    Instalacao *inst = instalacoes_buscar(reg, uc);
    if (inst == NULL) {
        return -1;
    }

    // 2. Evita chamados duplicados: se já está Sem Energia, já há chamado aberto ou em campo!
    if (inst->status == INST_SEM_ENERGIA) {
        return 0;
    }

    if (!garantir_capacidade(central)) {
        return -2;
    }

    // 3. Define a urgência e aloca o Chamado + NodoChamado UMA ÚNICA VEZ
    int urgencia = calcular_urgencia_chamado(tipo, inst->tipo);
    long ordem = ++central->contador_chegada;

    NodoChamado *nodo = criar_nodo_chamado(uc, tipo, urgencia, ordem);
    if (nodo == NULL) {
        central->contador_chegada--;
        return -2;
    }

    // 4. Insere o ponteiro no Min-Heap e atualiza status da instalação
    central->itens[central->tamanho] = nodo;
    heap_sobe(central, central->tamanho);
    central->tamanho++;

    inst->status = INST_SEM_ENERGIA;

    if (chamado_aberto_out != NULL) {
        *chamado_aberto_out = nodo->chamado;
    }
    return 1;
}

int central_cancelar_chamado(CentralChamados *central,
                             RegistroInstalacoes *reg,
                             Historico *hist,
                             int uc) {
    if (central == NULL || reg == NULL || hist == NULL) {
        return 0;
    }

    int idx_encontrado = -1;
    for (int i = 0; i < central->tamanho; i++) {
        if (central->itens[i]->chamado->uc == uc) {
            idx_encontrado = i;
            break;
        }
    }

    if (idx_encontrado == -1) {
        return 0;
    }

    // Retira o nó do Heap sem liberá-lo e o move direto para o Histórico!
    NodoChamado *nodo = remover_indice_heap(central, idx_encontrado);
    nodo->chamado->status = CHAMADO_CANCELADO;

    Instalacao *inst = instalacoes_buscar(reg, uc);
    if (inst != NULL) {
        inst->status = INST_COM_ENERGIA;
    }

    historico_inserir_nodo(hist, nodo);
    return 1;
}

const Chamado *central_consultar_proximo(const CentralChamados *central) {
    if (central_vazia(central)) {
        return NULL;
    }
    return central->itens[0]->chamado;
}

NodoChamado *central_extrair_proximo(CentralChamados *central) {
    if (central_vazia(central)) {
        return NULL;
    }
    return remover_indice_heap(central, 0);
}

NodoChamado *central_extrair_proximo_compativel(CentralChamados *central, TipoEquipe tipo_equipe) {
    if (central_vazia(central)) {
        return NULL;
    }

    int melhor_idx = -1;
    for (int i = 0; i < central->tamanho; i++) {
        Chamado *ch = central->itens[i]->chamado;
        if (equipe_adequada_para_chamado(ch->tipo) == tipo_equipe) {
            if (melhor_idx == -1 ||
                tem_maior_prioridade(ch, central->itens[melhor_idx]->chamado)) {
                melhor_idx = i;
            }
        }
    }

    if (melhor_idx == -1) {
        return NULL;
    }
    return remover_indice_heap(central, melhor_idx);
}

void central_listar_pendentes(const CentralChamados *central) {
    if (central_vazia(central)) {
        printf("\n[Central de Chamados] Nenhum chamado pendente no momento.\n");
        return;
    }

    printf("\n--- Chamados Pendentes na Central (Total: %d) ---\n", central->tamanho);
    printf("  Proximo a ser atendido (raiz do Min-Heap):\n");
    exibir_chamado_resumo(central->itens[0]->chamado);

    if (central->tamanho > 1) {
        printf("  Demais chamados aguardando no Heap:\n");
        for (int i = 1; i < central->tamanho; i++) {
            exibir_chamado_resumo(central->itens[i]->chamado);
        }
    }
}
