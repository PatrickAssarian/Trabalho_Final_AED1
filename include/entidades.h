#ifndef ENTIDADES_H
#define ENTIDADES_H


//ENUM: CRIA UMA LISTA FECHADA DE OPÇÕES DE MÚLTIPLA ESCOLHA
typedef enum{
    INST_RESIDENCIAL,
    INST_COMERCIAL,
    INST_INDUSTRIAL,
    INST_SERVICO_ESSENCIAL
}TipoInstalacao;

typedef enum{
    INST_COM_ENERGIA,
    INST_SEM_ENERGIA
}StatusInstalacao;

typedef enum{
    EQUIPE_LINHA_VIVA,
    EQUIPE_REDE
}TipoEquipe;

typedef enum{
    EQUIPE_DISPONIVEL,
    EQUIPE_EM_ATENDIMENTO
}StatusEquipe;

typedef enum{
    CHAMADO_FIO_CAIDO,
    CHAMADO_POSTE_DANIFICADO,
    CHAMADO_TRANSFORMADOR,
    CHAMADO_FALTA_ENERGIA
}TipoChamado;

typedef enum{
    CHAMADO_EM_ATENDIMENTO,
    CHAMADO_ABERTO,
    CHAMADO_CONCLUIDO,
    CHAMADO_CANCELADO
}StatusChamado;

//STRUCT: MONTA UMA FICHA COMPLETO JUNTANDO NÚMEROS, TEXTOS E ENUM S NO MESMO PACOTE
typedef struct{
    int uc;
    char titular[100];
    TipoInstalacao tipo;
    StatusInstalacao status;
}Instalacao;

typedef struct{
    int uc;
    TipoChamado tipo;
    int urgencia;
    long ordem_chegada;// serve para desempatar na fila de prioridade: quando dosi chamados 
    // tem a mesma urgência o menor indica quem ligou primeiro
    char nome_equipe[50];
    StatusChamado status;
}Chamado;

typedef struct{
    char nome[50];      
    TipoEquipe tipo;
    StatusEquipe status;
    Chamado *chamado_atual; //esse ponteiro fica NULL quando ela está disponível
    //e aponta direto para o chamado quando ela sai para atendimento, evitando duplicar dados na memória
}Equipe;
#endif