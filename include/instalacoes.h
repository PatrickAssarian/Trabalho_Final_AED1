#ifndef INSTALACOES_H
#define INSTALACOES_H

#include "entidades.h"

// Nó da Árvore AVL (armazena ponteiro para Instalacao)
typedef struct NodoAVL {
    Instalacao *inst;
    int altura;
    struct NodoAVL *esq;
    struct NodoAVL *dir;
} NodoAVL;

// Módulo 1: Registro de Instalações (Árvore AVL)
typedef struct {
    NodoAVL *raiz;
    int total_instalacoes;
} RegistroInstalacoes;

void instalacoes_iniciar(RegistroInstalacoes *reg);
void instalacoes_liberar(RegistroInstalacoes *reg);

int instalacoes_cadastrar(RegistroInstalacoes *reg, int uc, const char *titular, TipoInstalacao tipo);
Instalacao *instalacoes_buscar(const RegistroInstalacoes *reg, int uc);
int instalacoes_atualizar(RegistroInstalacoes *reg, int uc, const char *novo_titular, TipoInstalacao novo_tipo);
int instalacoes_remover(RegistroInstalacoes *reg, int uc);

void exibir_instalacao(const Instalacao *inst);
int instalacoes_listar_sem_energia(const RegistroInstalacoes *reg);
int instalacoes_contar_sem_energia(const RegistroInstalacoes *reg);
int instalacoes_listar_por_tipo(const RegistroInstalacoes *reg, TipoInstalacao tipo);
int instalacoes_altura(const RegistroInstalacoes *reg);

#endif
