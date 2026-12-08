#ifndef HISTORICO_H
#define HISTORICO_H

#include "entidades.h"

#define TAMANHO_PAGINA_HISTORICO 5

// Nó duplamente encadeado: permite avançar (prox) e voltar (ant) entre páginas
typedef struct NodoChamado {
    Chamado *chamado;
    struct NodoChamado *ant;
    struct NodoChamado *prox;
} NodoChamado;

// Lista Duplamente Encadeada do Histórico (Módulo 4)
typedef struct Historico {
    NodoChamado *inicio;
    NodoChamado *fim;
    int quantidade;
} Historico;

// Funções básicas de ciclo de vida e inserção por reaproveitamento de nó
void historico_iniciar(Historico *hist);
NodoChamado *criar_nodo_chamado(int uc, TipoChamado tipo, int urgencia, long ordem_chegada);
void historico_inserir_nodo(Historico *hist, NodoChamado *nodo);
void historico_liberar(Historico *hist);

// Exibição auxiliar de um chamado
void exibir_chamado_resumo(const Chamado *ch);

// Paginação interativa de 5 em 5 chamados (avançar e voltar)
void historico_navegar(const Historico *hist);

// Consultas estratégicas (pág. 6 do enunciado — implementadas todas as 4)
int historico_consultar_por_equipe(const Historico *hist, const char *nome_equipe);
int historico_consultar_por_uc(const Historico *hist, int uc);
int historico_consultar_cancelados(const Historico *hist);
int historico_consultar_por_tipo(const Historico *hist, TipoChamado tipo);

#endif
