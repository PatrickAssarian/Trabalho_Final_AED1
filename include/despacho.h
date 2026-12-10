#ifndef DESPACHO_H
#define DESPACHO_H

#include "entidades.h"
#include "fila_equipes.h"
#include "instalacoes.h"
#include "chamados.h"
#include "historico.h"

// Módulo 3: Gerenciador de Equipes (2 Filas FIFO por tipo + Lista Encadeada em campo)
typedef struct {
    FilaEquipes disponiveis_linha_viva;
    FilaEquipes disponiveis_rede;
    NodoEquipe *em_atendimento;
    int qtd_em_atendimento;
    int total_equipes;
} GerenciadorEquipes;

void equipes_iniciar(GerenciadorEquipes *g);
void equipes_liberar(GerenciadorEquipes *g);

int equipes_cadastrar(GerenciadorEquipes *g, const char *nome, TipoEquipe tipo);
const Equipe *equipes_buscar_por_nome(const GerenciadorEquipes *g, const char *nome);
const Equipe *equipes_consultar_por_instalacao(const GerenciadorEquipes *g, int uc);

int equipes_despachar_proximo(GerenciadorEquipes *g, CentralChamados *central);
int equipes_encerrar_atendimento(GerenciadorEquipes *g,
                                 RegistroInstalacoes *reg,
                                 Historico *hist,
                                 const char *nome_equipe);

void exibir_equipe(const Equipe *eq);
void equipes_listar_todas(const GerenciadorEquipes *g);
void equipes_listar_disponiveis(const GerenciadorEquipes *g);
void equipes_listar_em_atendimento(const GerenciadorEquipes *g);

#endif
