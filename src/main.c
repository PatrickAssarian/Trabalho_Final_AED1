#include <stdio.h>
#include <stdlib.h>
#include "entidades.h"
#include "fila_equipes.h"

int main(){
    //cria a fila e inicializa ela vazia
    FilaEquipes fila_rede;
    fila_iniciar(&fila_rede);

    //fabrica 2 equipes na memória
    NodoEquipe *e1 = criar_nodo_equipe("Equipe 01", EQUIPE_REDE);
    NodoEquipe *e2 = criar_nodo_equipe("Equipe 02", EQUIPE_REDE);

    //coloca as duas na fila
    fila_enqueue_nodo(&fila_rede, e1);
    fila_enqueue_nodo(&fila_rede, e2);
    NodoEquipe *atendendo = fila_dequeue_nodo(&fila_rede);
    if(atendendo != NULL){
        printf("Equipe despachada: %s\n" , atendendo->equipe->nome);
        free(atendendo->equipe);
        free(atendendo);
    }
    fila_liberar(&fila_rede);
    return 0;
}