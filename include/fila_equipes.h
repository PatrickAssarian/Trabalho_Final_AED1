#ifndef FILA_EQUIPES_H
#define FILA_EQUIPES_H

#include "entidades.h"

//Nó da fila: guarda um ponteiro para a equipe e aponta para o próximo nó
typedef struct NodoEquipe{
    Equipe *equipe;
    struct NodoEquipe *prox;
}NodoEquipe;

//Fila: controla o inicio, o fim e quantas equipes estão nela
typedef struct{
    NodoEquipe *inicio;
    NodoEquipe *fim;
    int quantidade;
}FilaEquipes;

//funções
void fila_iniciar(FilaEquipes *fila);
int fila_vazia(FilaEquipes *fila);
NodoEquipe *criar_nodo_equipe(const char *nome, TipoEquipe tipo);
void fila_enqueue_nodo(FilaEquipes *fila, NodoEquipe *nodo);
NodoEquipe *fila_dequeue_nodo(FilaEquipes *fila);
void fila_liberar(FilaEquipes *fila);

#endif  
