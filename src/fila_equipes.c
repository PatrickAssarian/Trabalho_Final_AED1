#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fila_equipes.h"

//inicia a fila de equipes vazia
void fila_iniciar(FilaEquipes *fila){
    fila->inicio = NULL;
    fila->fim = NULL;
    fila->quantidade = 0;
}

//retorna 1 se a fila estiver vazia ou zero se a fila tiver equipe
int fila_vazia(FilaEquipes *fila){
    if(fila->quantidade == 0){
        return 1;
    }else{
        return 0;
    }
}

NodoEquipe *criar_nodo_equipe(const char *nome, TipoEquipe tipo){
    Equipe *eq = (Equipe*)malloc(sizeof(Equipe));
    if(eq == NULL){
        return NULL;
    }
    strncpy(eq->nome, nome, sizeof(eq->nome) -  1);
    eq->nome[sizeof(eq->nome) - 1] = '\0'; //ponto final para o texto
    eq->tipo = tipo;
    eq->status = EQUIPE_DISPONIVEL;
    eq->chamado_atual = NULL;

    NodoEquipe *nodo = malloc(sizeof(NodoEquipe));
    if(nodo == NULL){
        free(eq);
        return NULL;
    }
    nodo->equipe = eq;
    nodo->prox = NULL;
    return nodo;
}

//FUNÇÃO PARA COLOCAR UM NÓ NO FIM DA FILA
void fila_enqueue_nodo(FilaEquipes *fila, NodoEquipe *nodo){
    if(nodo == NULL)return;
    //se o nodo vai para o fim da fila, ninguém vem depois dele
    nodo->prox = NULL;

    //se a fila estiver vazia, ele vai ser o primeiro
    if(fila_vazia(fila)){
        fila->inicio = nodo;
    }else{
        //o último nodo agora aponta para o novo novo
        fila->fim->prox = nodo;
    }

    fila->fim = nodo;
    fila->quantidade++;
}

//FUNÇÃO PARA TIRAR O NÓ DA FRENTE E DEVOLVE ELE
NodoEquipe *fila_dequeue_nodo(FilaEquipes *fila){
    if(fila_vazia(fila))return NULL;

    NodoEquipe *removido = fila->inicio;
    fila->inicio = removido->prox;

    //se no inicio da fila não tem nenhuma equipe, no final também não tem ninguém
    if(fila->inicio == NULL)fila->fim = NULL;

    //solta o nó removido da fila antiga
    removido->prox = NULL;

    fila->quantidade--;

    return removido;
}

void fila_liberar(FilaEquipes *fila){
    while(!fila_vazia(fila)){
        NodoEquipe *atual = fila_dequeue_nodo(fila);
        free(atual->equipe);
        free(atual);
    }
}

