#ifndef DESPACHO_H
#define DESPACHO_H

#include "entidades.h"
#include "fila_equipes.h"
#include "instalacoes.h"
#include "chamados.h"
#include "historico.h"

// TAD do Módulo 3: Gerencia equipes disponíveis (2 Filas FIFO por tipo)
// e equipes em campo (Lista Simplesmente Encadeada reaproveitando os mesmos NodoEquipe*).
typedef struct {
    FilaEquipes disponiveis_linha_viva;
    FilaEquipes disponiveis_rede;
    NodoEquipe *em_atendimento; // Cabeça da lista encadeada de equipes trabalhando em campo
    int qtd_em_atendimento;
    int total_equipes;
} GerenciadorEquipes;

// Ciclo de vida
void equipes_iniciar(GerenciadorEquipes *g);
void equipes_liberar(GerenciadorEquipes *g);

// Cadastro e buscas
// Retorno cadastrar: 1 = sucesso | 0 = nome já existe | -1 = erro memória
int equipes_cadastrar(GerenciadorEquipes *g, const char *nome, TipoEquipe tipo);
const Equipe *equipes_buscar_por_nome(const GerenciadorEquipes *g, const char *nome);
const Equipe *equipes_consultar_por_instalacao(const GerenciadorEquipes *g, int uc);

// Despacho e Encerramento (reaproveitando nós entre Fila <-> Lista e Heap -> Histórico)
// Retorno despachar: 1 = despachou topo | 2 = despachou chamado alternativo por falta de equipe pro topo
//                    0 = sem chamados na Central | -1 = sem equipe adequada disponível no momento
int equipes_despachar_proximo(GerenciadorEquipes *g, CentralChamados *central);

// Encerra o atendimento da equipe informada, devolve a equipe ao fim da Fila FIFO,
// restaura a energia da instalação e move o nó do chamado ao Histórico.
// Retorno: 1 = encerrado com sucesso | 0 = equipe não encontrada em atendimento
int equipes_encerrar_atendimento(GerenciadorEquipes *g,
                                 RegistroInstalacoes *reg,
                                 Historico *hist,
                                 const char *nome_equipe);

// Exibição e listagens sugeridas (pág. 5 do enunciado)
void exibir_equipe(const Equipe *eq);
void equipes_listar_todas(const GerenciadorEquipes *g);
void equipes_listar_disponiveis(const GerenciadorEquipes *g);
void equipes_listar_em_atendimento(const GerenciadorEquipes *g);

#endif
