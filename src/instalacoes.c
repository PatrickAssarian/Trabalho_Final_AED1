#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "instalacoes.h"

// -------------------- Funções internas de balanceamento AVL --------------------

static int altura_no(const NodoAVL *no) {
    if (no != NULL) {
        return no->altura;
    } else {
        return 0;
    }
}

static int maior_int(int a, int b) {
    if (a > b) {
        return a;
    } else {
        return b;
    }
}

static void atualizar_altura(NodoAVL *no) {
    if (no != NULL) {
        no->altura = 1 + maior_int(altura_no(no->esq), altura_no(no->dir));
    }
}

// Fator de Balanceamento (FB) conforme slides da disciplina: altura(esq) - altura(dir)
static int fator_balanceamento(const NodoAVL *no) {
    if (no == NULL) {
        return 0;
    }
    return altura_no(no->esq) - altura_no(no->dir);
}

// Rotação simples à direita (caso Linha Reta Esquerda-Esquerda / LL)
static NodoAVL *rotacao_direita(NodoAVL *p) {
    NodoAVL *q = p->esq;
    p->esq = q->dir;
    q->dir = p;

    atualizar_altura(p);
    atualizar_altura(q);
    return q;
}

// Rotação simples à esquerda (caso Linha Reta Direita-Direita / RR)
static NodoAVL *rotacao_esquerda(NodoAVL *p) {
    NodoAVL *q = p->dir;
    p->dir = q->esq;
    q->esq = p;

    atualizar_altura(p);
    atualizar_altura(q);
    return q;
}

// Verifica o FB do nó e aplica rotação simples ou dupla se |FB| > 1
static NodoAVL *rebalancear(NodoAVL *no) {
    if (no == NULL) {
        return NULL;
    }

    atualizar_altura(no);
    int fb = fator_balanceamento(no);

    // Desbalanceado para a esquerda (FB == +2)
    if (fb > 1) {
        if (fator_balanceamento(no->esq) < 0) {
            // Caso Joelho Esquerda-Direita (LR): rotação dupla
            no->esq = rotacao_esquerda(no->esq);
        }
        return rotacao_direita(no);
    }

    // Desbalanceado para a direita (FB == -2)
    if (fb < -1) {
        if (fator_balanceamento(no->dir) > 0) {
            // Caso Joelho Direita-Esquerda (RL): rotação dupla
            no->dir = rotacao_direita(no->dir);
        }
        return rotacao_esquerda(no);
    }

    return no;
}

static NodoAVL *criar_no_avl(int uc, const char *titular, TipoInstalacao tipo) {
    Instalacao *inst = malloc(sizeof(Instalacao));
    if (inst == NULL) {
        return NULL;
    }

    inst->uc = uc;
    strncpy(inst->titular, titular, sizeof(inst->titular) - 1);
    inst->titular[sizeof(inst->titular) - 1] = '\0';
    inst->tipo = tipo;
    inst->status = INST_COM_ENERGIA;

    NodoAVL *no = malloc(sizeof(NodoAVL));
    if (no == NULL) {
        free(inst);
        return NULL;
    }

    no->inst = inst;
    no->altura = 1;
    no->esq = NULL;
    no->dir = NULL;
    return no;
}

static NodoAVL *inserir_avl_rec(NodoAVL *raiz, int uc, const char *titular, TipoInstalacao tipo, int *resultado) {
    if (raiz == NULL) {
        NodoAVL *novo = criar_no_avl(uc, titular, tipo);
        if (novo == NULL) {
            *resultado = -1;
            return NULL;
        }
        *resultado = 1;
        return novo;
    }

    if (uc < raiz->inst->uc) {
        raiz->esq = inserir_avl_rec(raiz->esq, uc, titular, tipo, resultado);
    } else if (uc > raiz->inst->uc) {
        raiz->dir = inserir_avl_rec(raiz->dir, uc, titular, tipo, resultado);
    } else {
        // Regra do enunciado: não pode haver duas instalações com a mesma UC
        *resultado = 0;
        return raiz;
    }

    return rebalancear(raiz);
}

static NodoAVL *menor_no(NodoAVL *no) {
    NodoAVL *atual = no;
    while (atual != NULL && atual->esq != NULL) {
        atual = atual->esq;
    }
    return atual;
}

// Remove apenas o NodoAVL do menor elemento da subárvore sem dar free na Instalacao*,
// pois o ponteiro dessa Instalacao* foi movido para o nó superior (zero cópia de struct!).
static NodoAVL *extrair_menor_no_casca(NodoAVL *raiz) {
    if (raiz == NULL) {
        return NULL;
    }
    if (raiz->esq == NULL) {
        NodoAVL *filho_dir = raiz->dir;
        free(raiz);
        return filho_dir;
    }
    raiz->esq = extrair_menor_no_casca(raiz->esq);
    return rebalancear(raiz);
}

static NodoAVL *remover_avl_rec(NodoAVL *raiz, int uc, int *resultado) {
    if (raiz == NULL) {
        *resultado = 0;
        return NULL;
    }

    if (uc < raiz->inst->uc) {
        raiz->esq = remover_avl_rec(raiz->esq, uc, resultado);
    } else if (uc > raiz->inst->uc) {
        raiz->dir = remover_avl_rec(raiz->dir, uc, resultado);
    } else {
        // Encontrou a UC! Verifica se há chamado ativo (Sem energia)
        if (raiz->inst->status == INST_SEM_ENERGIA) {
            *resultado = -1;
            return raiz;
        }

        *resultado = 1;

        // Caso 1: folha ou apenas 1 filho
        if (raiz->esq == NULL || raiz->dir == NULL) {
            NodoAVL *substituto;
            if (raiz->esq != NULL) {
                substituto = raiz->esq;
            } else {
                substituto = raiz->dir;
            }
            free(raiz->inst);
            free(raiz);
            return substituto;
        }

        // Caso 2: dois filhos -> promove apenas o PONTEIRO da Instalacao do sucessor em-ordem
        NodoAVL *sucessor = menor_no(raiz->dir);
        free(raiz->inst);
        raiz->inst = sucessor->inst; // Muda apenas o ponteiro, nunca copia a struct Instalacao!
        raiz->dir = extrair_menor_no_casca(raiz->dir);
    }

    return rebalancear(raiz);
}

static void liberar_avl_rec(NodoAVL *raiz) {
    if (raiz == NULL) {
        return;
    }
    liberar_avl_rec(raiz->esq);
    liberar_avl_rec(raiz->dir);
    free(raiz->inst);
    free(raiz);
}

// -------------------- Interface pública do TAD Instalações --------------------

void instalacoes_iniciar(RegistroInstalacoes *reg) {
    if (reg != NULL) {
        reg->raiz = NULL;
        reg->total_instalacoes = 0;
    }
}

void instalacoes_liberar(RegistroInstalacoes *reg) {
    if (reg != NULL) {
        liberar_avl_rec(reg->raiz);
        reg->raiz = NULL;
        reg->total_instalacoes = 0;
    }
}

int instalacoes_cadastrar(RegistroInstalacoes *reg, int uc, const char *titular, TipoInstalacao tipo) {
    if (reg == NULL || titular == NULL || uc <= 0) {
        return -1;
    }
    int resultado = 0;
    reg->raiz = inserir_avl_rec(reg->raiz, uc, titular, tipo, &resultado);
    if (resultado == 1) {
        reg->total_instalacoes++;
    }
    return resultado;
}

// Busca iterativa em O(log n): rápida e sem gasto de pilha de recursão mesmo com milhões de UCs
Instalacao *instalacoes_buscar(const RegistroInstalacoes *reg, int uc) {
    if (reg == NULL) {
        return NULL;
    }
    const NodoAVL *atual = reg->raiz;
    while (atual != NULL) {
        if (uc == atual->inst->uc) {
            return atual->inst;
        } else if (uc < atual->inst->uc) {
            atual = atual->esq;
        } else {
            atual = atual->dir;
        }
    }
    return NULL;
}

int instalacoes_atualizar(RegistroInstalacoes *reg, int uc, const char *novo_titular, TipoInstalacao novo_tipo) {
    Instalacao *inst = instalacoes_buscar(reg, uc);
    if (inst == NULL) {
        return 0;
    }
    if (novo_titular != NULL && novo_titular[0] != '\0') {
        strncpy(inst->titular, novo_titular, sizeof(inst->titular) - 1);
        inst->titular[sizeof(inst->titular) - 1] = '\0';
    }
    inst->tipo = novo_tipo;
    return 1;
}

int instalacoes_remover(RegistroInstalacoes *reg, int uc) {
    if (reg == NULL) {
        return 0;
    }
    int resultado = 0;
    reg->raiz = remover_avl_rec(reg->raiz, uc, &resultado);
    if (resultado == 1) {
        reg->total_instalacoes--;
    }
    return resultado;
}

void exibir_instalacao(const Instalacao *inst) {
    if (inst == NULL) {
        return;
    }
    printf("  UC: %-9d | Titular: %-28s | Tipo: %-18s | Status: %s\n",
           inst->uc,
           inst->titular,
           tipo_instalacao_str(inst->tipo),
           status_instalacao_str(inst->status));
}

static void listar_sem_energia_rec(const NodoAVL *no, int *cont) {
    if (no == NULL) {
        return;
    }
    listar_sem_energia_rec(no->esq, cont);
    if (no->inst->status == INST_SEM_ENERGIA) {
        exibir_instalacao(no->inst);
        (*cont)++;
    }
    listar_sem_energia_rec(no->dir, cont);
}

int instalacoes_listar_sem_energia(const RegistroInstalacoes *reg) {
    if (reg == NULL) {
        return 0;
    }
    int cont = 0;
    printf("\n--- Instalacoes SEM ENERGIA ---\n");
    listar_sem_energia_rec(reg->raiz, &cont);
    if (cont == 0) {
        printf("  Nenhuma instalacao esta sem energia no momento.\n");
    } else {
        printf("  Total sem energia: %d instalacao(oes).\n", cont);
    }
    return cont;
}

static int contar_sem_energia_rec(const NodoAVL *no) {
    if (no == NULL) {
        return 0;
    }
    int atual;
    if (no->inst->status == INST_SEM_ENERGIA) {
        atual = 1;
    } else {
        atual = 0;
    }
    return atual + contar_sem_energia_rec(no->esq) + contar_sem_energia_rec(no->dir);
}

int instalacoes_contar_sem_energia(const RegistroInstalacoes *reg) {
    if (reg == NULL) {
        return 0;
    }
    return contar_sem_energia_rec(reg->raiz);
}

static void listar_por_tipo_rec(const NodoAVL *no, TipoInstalacao tipo, int *cont) {
    if (no == NULL) {
        return;
    }
    listar_por_tipo_rec(no->esq, tipo, cont);
    if (no->inst->tipo == tipo) {
        exibir_instalacao(no->inst);
        (*cont)++;
    }
    listar_por_tipo_rec(no->dir, tipo, cont);
}

int instalacoes_listar_por_tipo(const RegistroInstalacoes *reg, TipoInstalacao tipo) {
    if (reg == NULL) {
        return 0;
    }
    int cont = 0;
    printf("\n--- Instalacoes do tipo '%s' ---\n", tipo_instalacao_str(tipo));
    listar_por_tipo_rec(reg->raiz, tipo, &cont);
    if (cont == 0) {
        printf("  Nenhuma instalacao deste tipo cadastrada.\n");
    } else {
        printf("  Total encontrado: %d instalacao(oes).\n", cont);
    }
    return cont;
}

int instalacoes_altura(const RegistroInstalacoes *reg) {
    if (reg != NULL) {
        return altura_no(reg->raiz);
    } else {
        return 0;
    }
}
