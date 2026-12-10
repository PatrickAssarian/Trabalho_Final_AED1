#ifndef ENTIDADES_H
#define ENTIDADES_H

typedef enum {
    INST_RESIDENCIAL,
    INST_COMERCIAL,
    INST_INDUSTRIAL,
    INST_SERVICO_ESSENCIAL
} TipoInstalacao;

typedef enum {
    INST_COM_ENERGIA,
    INST_SEM_ENERGIA
} StatusInstalacao;

typedef enum {
    EQUIPE_LINHA_VIVA,
    EQUIPE_REDE
} TipoEquipe;

typedef enum {
    EQUIPE_DISPONIVEL,
    EQUIPE_EM_ATENDIMENTO
} StatusEquipe;

typedef enum {
    CHAMADO_FIO_CAIDO,
    CHAMADO_POSTE_DANIFICADO,
    CHAMADO_TRANSFORMADOR,
    CHAMADO_FALTA_ENERGIA
} TipoChamado;

typedef enum {
    CHAMADO_ABERTO,
    CHAMADO_EM_ATENDIMENTO,
    CHAMADO_CONCLUIDO,
    CHAMADO_CANCELADO
} StatusChamado;

// Entidade Unidade Consumidora (Instalação)
typedef struct {
    int uc;
    char titular[100];
    TipoInstalacao tipo;
    StatusInstalacao status;
} Instalacao;

// Entidade Chamado de Emergência
typedef struct {
    int uc;
    TipoChamado tipo;
    int urgencia;
    long ordem_chegada;
    char nome_equipe[50];
    StatusChamado status;
} Chamado;

// Entidade Equipe de Campo
typedef struct {
    char nome[50];
    TipoEquipe tipo;
    StatusEquipe status;
    Chamado *chamado_atual;
} Equipe;

// Conversão de enums para texto legível
const char *tipo_instalacao_str(TipoInstalacao tipo);
const char *status_instalacao_str(StatusInstalacao status);
const char *tipo_equipe_str(TipoEquipe tipo);
const char *status_equipe_str(StatusEquipe status);
const char *tipo_chamado_str(TipoChamado tipo);
const char *status_chamado_str(StatusChamado status);
const char *urgencia_chamado_str(int urgencia);

// Define qual tipo de equipe atende cada tipo de chamado
TipoEquipe equipe_adequada_para_chamado(TipoChamado tipo_chamado);

// Calcula a faixa de urgência (1, 2 ou 3) na abertura do chamado
int calcular_urgencia_chamado(TipoChamado tipo_chamado, TipoInstalacao tipo_inst);

#endif
