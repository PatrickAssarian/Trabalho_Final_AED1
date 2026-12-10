#ifndef HISTORICO_H
#define HISTORICO_H

#include "entidades.h"

#define TAMANHO_PAGINA_HISTORICO 5

// Nó de chamado reaproveitado da abertura até a Lista Duplamente Encadeada do Histórico
typedef struct NodoChamado {
    Chamado *chamado;
    struct NodoChamado *ant;
    struct NodoChamado *prox;
} NodoChamado;

// Módulo 4: Histórico de Chamados (Lista Duplamente Encadeada)
typedef struct Historico {
    NodoChamado *inicio;
    NodoChamado *fim;
    int quantidade;
} Historico;

void historico_iniciar(Historico *hist);
NodoChamado *criar_nodo_chamado(int uc, TipoChamado tipo, int urgencia, long ordem_chegada);
void historico_inserir_nodo(Historico *hist, NodoChamado *nodo);
void historico_liberar(Historico *hist);

void exibir_chamado_resumo(const Chamado *ch);
void historico_navegar(const Historico *hist);

int historico_consultar_por_equipe(const Historico *hist, const char *nome_equipe);
int historico_consultar_por_uc(const Historico *hist, int uc);
int historico_consultar_cancelados(const Historico *hist);
int historico_consultar_por_tipo(const Historico *hist, TipoChamado tipo);

#endif
