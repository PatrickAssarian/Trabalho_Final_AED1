#ifndef FILA_EQUIPES_H
#define FILA_EQUIPES_H

#include "entidades.h"
#include "historico.h"

// Nó encadeado reaproveitado entre a Fila FIFO de disponíveis e a Lista de atendimento
typedef struct NodoEquipe {
    Equipe *equipe;
    NodoChamado *nodo_chamado;
    struct NodoEquipe *prox;
} NodoEquipe;

// Fila FIFO encadeada de equipes disponíveis
typedef struct {
    NodoEquipe *inicio;
    NodoEquipe *fim;
    int quantidade;
} FilaEquipes;

void fila_iniciar(FilaEquipes *fila);
int fila_vazia(const FilaEquipes *fila);
NodoEquipe *criar_nodo_equipe(const char *nome, TipoEquipe tipo);
void fila_enqueue_nodo(FilaEquipes *fila, NodoEquipe *nodo);
NodoEquipe *fila_dequeue_nodo(FilaEquipes *fila);
void fila_liberar(FilaEquipes *fila);

#endif
