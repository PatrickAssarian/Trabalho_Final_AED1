#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fila_equipes.h"

// Inicia a fila de equipes vazia
void fila_iniciar(FilaEquipes *fila) {
    fila->inicio = NULL;
    fila->fim = NULL;
    fila->quantidade = 0;
}

// Retorna 1 se a fila estiver vazia ou 0 se tiver equipe
int fila_vazia(const FilaEquipes *fila) {
    if (fila == NULL || fila->quantidade == 0) {
        return 1;
    }
    return 0;
}

// Aloca 1 Equipe e 1 NodoEquipe uma única vez no cadastro
NodoEquipe *criar_nodo_equipe(const char *nome, TipoEquipe tipo) {
    Equipe *eq = malloc(sizeof(Equipe));
    if (eq == NULL) {
        return NULL;
    }

    strncpy(eq->nome, nome, sizeof(eq->nome) - 1);
    eq->nome[sizeof(eq->nome) - 1] = '\0';
    eq->tipo = tipo;
    eq->status = EQUIPE_DISPONIVEL;
    eq->chamado_atual = NULL;

    NodoEquipe *nodo = malloc(sizeof(NodoEquipe));
    if (nodo == NULL) {
        free(eq);
        return NULL;
    }

    nodo->equipe = eq;
    nodo->nodo_chamado = NULL;
    nodo->prox = NULL;
    return nodo;
}

// Coloca um nó já existente no FIM da fila em O(1) (reaproveitamento de nó)
void fila_enqueue_nodo(FilaEquipes *fila, NodoEquipe *nodo) {
    if (fila == NULL || nodo == NULL) {
        return;
    }

    nodo->prox = NULL;

    if (fila_vazia(fila)) {
        fila->inicio = nodo;
    } else {
        fila->fim->prox = nodo;
    }

    fila->fim = nodo;
    fila->quantidade++;
}

// Tira o nó da FRENTE da fila em O(1) e o devolve sem free (reaproveitamento de nó)
NodoEquipe *fila_dequeue_nodo(FilaEquipes *fila) {
    if (fila_vazia(fila)) {
        return NULL;
    }

    NodoEquipe *removido = fila->inicio;
    fila->inicio = removido->prox;

    if (fila->inicio == NULL) {
        fila->fim = NULL;
    }

    removido->prox = NULL;
    fila->quantidade--;

    return removido;
}

void fila_liberar(FilaEquipes *fila) {
    if (fila == NULL) {
        return;
    }
    while (!fila_vazia(fila)) {
        NodoEquipe *atual = fila_dequeue_nodo(fila);
        if (atual->nodo_chamado != NULL) {
            free(atual->nodo_chamado->chamado);
            free(atual->nodo_chamado);
        }
        free(atual->equipe);
        free(atual);
    }
}
