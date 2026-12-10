#ifndef CHAMADOS_H
#define CHAMADOS_H

#include "entidades.h"
#include "instalacoes.h"
#include "historico.h"

#define CAPACIDADE_INICIAL_HEAP 64

// Módulo 2: Central de Chamados (Fila de Prioridade com Min-Heap dinâmico)
typedef struct {
    NodoChamado **itens;
    int tamanho;
    int capacidade;
    long contador_chegada;
} CentralChamados;

int central_iniciar(CentralChamados *central);
void central_liberar(CentralChamados *central);
int central_vazia(const CentralChamados *central);

int central_abrir_chamado(CentralChamados *central,
                          RegistroInstalacoes *reg,
                          int uc,
                          TipoChamado tipo,
                          Chamado **chamado_aberto_out);

int central_cancelar_chamado(CentralChamados *central,
                             RegistroInstalacoes *reg,
                             Historico *hist,
                             int uc);

const Chamado *central_consultar_proximo(const CentralChamados *central);
NodoChamado *central_extrair_proximo(CentralChamados *central);
NodoChamado *central_extrair_proximo_compativel(CentralChamados *central, TipoEquipe tipo_equipe);
void central_listar_pendentes(const CentralChamados *central);

#endif
