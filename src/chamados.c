#include <stdio.h>
#include <stdlib.h>
#include "chamados.h"

// Compara prioridade entre dois chamados: menor urgência vence; empate desempata por ordem de chegada
static int tem_maior_prioridade(const Chamado *a, const Chamado *b) {
    if (a->urgencia != b->urgencia) {
        return a->urgencia < b->urgencia;
    }
    return a->ordem_chegada < b->ordem_chegada;
}

// Troca dois ponteiros de NodoChamado no vetor do Heap
static void trocar_ponteiros_heap(NodoChamado **a, NodoChamado **b) {
    NodoChamado *temp = *a;
    *a = *b;
    *b = temp;
}

// Restaura a propriedade do Min-Heap subindo o elemento a partir de 'i' em O(log n)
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

// Restaura a propriedade do Min-Heap descendo o elemento a partir de 'i' em O(log n)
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

// Redimensiona dinamicamente o vetor do Heap quando necessário
static int garantir_capacidade(CentralChamados *c) {
    if (c->tamanho < c->capacidade) {
        return 1;
    }

    int nova_cap;
    if (c->capacidade > 0) {
        nova_cap = c->capacidade * 2;
    } else {
        nova_cap = CAPACIDADE_INICIAL_HEAP;
    }

    NodoChamado **novo_vetor = realloc(c->itens, (size_t)nova_cap * sizeof(NodoChamado *));
    if (novo_vetor == NULL) {
        return 0;
    }

    c->itens = novo_vetor;
    c->capacidade = nova_cap;
    return 1;
}

// Remove e retorna o nó na posição 'idx' do Heap sem liberá-lo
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

// Inicializa o Min-Heap da Central de Chamados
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

// Libera chamados pendentes remanescentes e o vetor do Heap
void central_liberar(CentralChamados *central) {
    if (central == NULL) {
        return;
    }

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

// Verifica se não há chamados pendentes na Central
int central_vazia(const CentralChamados *central) {
    return (central == NULL || central->tamanho == 0);
}

// Abre um novo chamado evitando duplicidade e insere no Min-Heap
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

    Instalacao *inst = instalacoes_buscar(reg, uc);
    if (inst == NULL) {
        return -1;
    }

    if (inst->status == INST_SEM_ENERGIA) {
        return 0;
    }

    if (!garantir_capacidade(central)) {
        return -2;
    }

    int urgencia = calcular_urgencia_chamado(tipo, inst->tipo);
    long ordem = ++central->contador_chegada;

    NodoChamado *nodo = criar_nodo_chamado(uc, tipo, urgencia, ordem);
    if (nodo == NULL) {
        central->contador_chegada--;
        return -2;
    }

    central->itens[central->tamanho] = nodo;
    heap_sobe(central, central->tamanho);
    central->tamanho++;

    inst->status = INST_SEM_ENERGIA;

    if (chamado_aberto_out != NULL) {
        *chamado_aberto_out = nodo->chamado;
    }
    return 1;
}

// Cancela um chamado pendente pela UC e move o mesmo nó para o Histórico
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

    NodoChamado *nodo = remover_indice_heap(central, idx_encontrado);
    nodo->chamado->status = CHAMADO_CANCELADO;

    Instalacao *inst = instalacoes_buscar(reg, uc);
    if (inst != NULL) {
        inst->status = INST_COM_ENERGIA;
    }

    historico_inserir_nodo(hist, nodo);
    return 1;
}

// Consulta o chamado mais prioritário no topo em O(1) sem removê-lo
const Chamado *central_consultar_proximo(const CentralChamados *central) {
    if (central_vazia(central)) {
        return NULL;
    }
    return central->itens[0]->chamado;
}

// Extrai o nó do chamado mais prioritário da raiz do Min-Heap em O(log n)
NodoChamado *central_extrair_proximo(CentralChamados *central) {
    if (central_vazia(central)) {
        return NULL;
    }
    return remover_indice_heap(central, 0);
}

// Extrai o chamado mais prioritário compatível com o tipo de equipe informado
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

// Lista todos os chamados pendentes na Central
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
