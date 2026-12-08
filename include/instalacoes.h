#ifndef INSTALACOES_H
#define INSTALACOES_H

#include "entidades.h"

// Nó da Árvore AVL: guarda apenas o PONTEIRO para a Instalacao (alocada uma única vez)
typedef struct NodoAVL {
    Instalacao *inst;
    int altura;
    struct NodoAVL *esq;
    struct NodoAVL *dir;
} NodoAVL;

// TAD do Módulo 1: Registro de Instalações
typedef struct {
    NodoAVL *raiz;
    int total_instalacoes;
} RegistroInstalacoes;

// Ciclo de vida
void instalacoes_iniciar(RegistroInstalacoes *reg);
void instalacoes_liberar(RegistroInstalacoes *reg);

// Operações principais em O(log n)
// Retorno cadastrar: 1 = sucesso | 0 = UC já existe | -1 = erro de memória
int instalacoes_cadastrar(RegistroInstalacoes *reg, int uc, const char *titular, TipoInstalacao tipo);
Instalacao *instalacoes_buscar(const RegistroInstalacoes *reg, int uc);
// Retorno atualizar: 1 = sucesso | 0 = UC não encontrada
int instalacoes_atualizar(RegistroInstalacoes *reg, int uc, const char *novo_titular, TipoInstalacao novo_tipo);
// Retorno remover: 1 = removida | 0 = UC não encontrada | -1 = bloqueado (instalação sem energia / chamado ativo)
int instalacoes_remover(RegistroInstalacoes *reg, int uc);

// Exibição e consultas sugeridas (pág. 4 do enunciado)
void exibir_instalacao(const Instalacao *inst);
int instalacoes_listar_sem_energia(const RegistroInstalacoes *reg);
int instalacoes_contar_sem_energia(const RegistroInstalacoes *reg);
int instalacoes_listar_por_tipo(const RegistroInstalacoes *reg, TipoInstalacao tipo);
int instalacoes_altura(const RegistroInstalacoes *reg);

#endif
