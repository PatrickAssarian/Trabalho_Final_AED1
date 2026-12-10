#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "instalacoes.h"

// Retorna a altura armazenada no nó (0 se NULL)
static int altura_no(const NodoAVL *no) {
    if (no != NULL) {
        return no->altura;
    } else {
        return 0;
    }
}

// Retorna o maior entre dois inteiros
static int maior_int(int a, int b) {
    if (a > b) {
        return a;
    } else {
        return b;
    }
}

// Recalcula a altura do nó a partir dos filhos em O(1)
static void atualizar_altura(NodoAVL *no) {
    if (no != NULL) {
        no->altura = 1 + maior_int(altura_no(no->esq), altura_no(no->dir));
    }
}

// Calcula o Fator de Balanceamento: altura(esq) - altura(dir)
static int fator_balanceamento(const NodoAVL *no) {
    if (no == NULL) {
        return 0;
    }
    return altura_no(no->esq) - altura_no(no->dir);
}

// Rotação simples à direita
static NodoAVL *rotacao_direita(NodoAVL *p) {
    NodoAVL *q = p->esq;
    p->esq = q->dir;
    q->dir = p;

    atualizar_altura(p);
    atualizar_altura(q);
    return q;
}

// Rotação simples à esquerda
static NodoAVL *rotacao_esquerda(NodoAVL *p) {
    NodoAVL *q = p->dir;
    p->dir = q->esq;
    q->esq = p;

    atualizar_altura(p);
    atualizar_altura(q);
    return q;
}

// Rebalanceia o nó aplicando rotação simples ou dupla quando |FB| > 1
static NodoAVL *rebalancear(NodoAVL *no) {
    if (no == NULL) {
        return NULL;
    }

    atualizar_altura(no);
    int fb = fator_balanceamento(no);

    if (fb > 1) {
        if (fator_balanceamento(no->esq) < 0) {
            no->esq = rotacao_esquerda(no->esq);
        }
        return rotacao_direita(no);
    }

    if (fb < -1) {
        if (fator_balanceamento(no->dir) > 0) {
            no->dir = rotacao_direita(no->dir);
        }
        return rotacao_esquerda(no);
    }

    return no;
}

// Aloca uma única vez a Instalacao e o NodoAVL correspondente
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

// Insere recursivamente pela chave UC e rebalanceia na subida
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
        *resultado = 0;
        return raiz;
    }

    return rebalancear(raiz);
}

// Localiza o nó de menor chave na subárvore
static NodoAVL *menor_no(NodoAVL *no) {
    NodoAVL *atual = no;
    while (atual != NULL && atual->esq != NULL) {
        atual = atual->esq;
    }
    return atual;
}

// Remove o nó do sucessor em-ordem sem liberar sua Instalacao* (cujo ponteiro foi promovido)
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

// Remove uma instalação pela UC mantendo o balanceamento AVL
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
        if (raiz->inst->status == INST_SEM_ENERGIA) {
            *resultado = -1;
            return raiz;
        }

        *resultado = 1;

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

        NodoAVL *sucessor = menor_no(raiz->dir);
        free(raiz->inst);
        raiz->inst = sucessor->inst;
        raiz->dir = extrair_menor_no_casca(raiz->dir);
    }

    return rebalancear(raiz);
}

// Libera recursivamente todos os nós e instalações em pós-ordem
static void liberar_avl_rec(NodoAVL *raiz) {
    if (raiz == NULL) {
        return;
    }
    liberar_avl_rec(raiz->esq);
    liberar_avl_rec(raiz->dir);
    free(raiz->inst);
    free(raiz);
}

// Inicializa o registro de instalações vazio
void instalacoes_iniciar(RegistroInstalacoes *reg) {
    if (reg != NULL) {
        reg->raiz = NULL;
        reg->total_instalacoes = 0;
    }
}

// Libera toda a memória do registro de instalações
void instalacoes_liberar(RegistroInstalacoes *reg) {
    if (reg != NULL) {
        liberar_avl_rec(reg->raiz);
        reg->raiz = NULL;
        reg->total_instalacoes = 0;
    }
}

// Cadastra uma nova instalação (1 = sucesso, 0 = UC duplicada, -1 = erro)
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

// Busca iterativa de instalação pela UC em O(log n)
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

// Atualiza titular e tipo de uma instalação existente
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

// Remove uma instalação pela UC (bloqueia se estiver sem energia)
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

// Imprime os dados de uma instalação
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

// Lista em ordem crescente de UC todas as instalações sem energia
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

// Conta quantas instalações estão sem energia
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

// Lista instalações filtradas por tipo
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

// Retorna a altura atual da Árvore AVL
int instalacoes_altura(const RegistroInstalacoes *reg) {
    if (reg != NULL) {
        return altura_no(reg->raiz);
    } else {
        return 0;
    }
}
