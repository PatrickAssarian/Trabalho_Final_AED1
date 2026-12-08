#ifndef CHAMADOS_H
#define CHAMADOS_H

#include "entidades.h"
#include "instalacoes.h"
#include "historico.h"

#define CAPACIDADE_INICIAL_HEAP 64

// TAD do Módulo 2: Central de Chamados implementada com Min-Heap dinâmico.
// O vetor 'itens' guarda apenas ponteiros para NodoChamado (alocados uma única vez).
typedef struct {
    NodoChamado **itens;
    int tamanho;
    int capacidade;
    long contador_chegada;
} CentralChamados;

// Ciclo de vida
int central_iniciar(CentralChamados *central);
void central_liberar(CentralChamados *central);
int central_vazia(const CentralChamados *central);

// Operações principais da Central de Chamados (pág. 4 e 5)
// Retorno abrir: 1 = aberto | 0 = bloqueado (já existe chamado ativo na UC) | -1 = UC inexistente | -2 = erro memória
int central_abrir_chamado(CentralChamados *central,
                          RegistroInstalacoes *reg,
                          int uc,
                          TipoChamado tipo,
                          Chamado **chamado_aberto_out);

// Cancela um chamado pendente na Central pela UC, volta a instalação para Com Energia
// e move o MESMO NodoChamado* para o Histórico como Cancelado.
// Retorno: 1 = cancelado | 0 = não há chamado pendente na Central para esta UC
int central_cancelar_chamado(CentralChamados *central,
                             RegistroInstalacoes *reg,
                             Historico *hist,
                             int uc);

// Visualiza o próximo chamado a ser atendido em O(1) sem removê-lo
const Chamado *central_consultar_proximo(const CentralChamados *central);

// Extrai o NodoChamado* mais urgente do topo do Min-Heap em O(log n) (para despacho)
NodoChamado *central_extrair_proximo(CentralChamados *central);

// Extrai o NodoChamado* mais urgente compatível com um tipo específico de equipe
NodoChamado *central_extrair_proximo_compativel(CentralChamados *central, TipoEquipe tipo_equipe);

// Lista todos os chamados pendentes na Central
void central_listar_pendentes(const CentralChamados *central);

#endif
