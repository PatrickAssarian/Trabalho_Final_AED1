#include "entidades.h"

// Converte o tipo da instalação em texto
const char *tipo_instalacao_str(TipoInstalacao tipo) {
    switch (tipo) {
        case INST_RESIDENCIAL:       return "Residencial";
        case INST_COMERCIAL:         return "Comercial";
        case INST_INDUSTRIAL:        return "Industrial";
        case INST_SERVICO_ESSENCIAL: return "Servico essencial";
        default:                     return "Desconhecido";
    }
}

// Converte o status da instalação em texto
const char *status_instalacao_str(StatusInstalacao status) {
    switch (status) {
        case INST_COM_ENERGIA: return "Com energia";
        case INST_SEM_ENERGIA: return "Sem energia";
        default:               return "Desconhecido";
    }
}

// Converte o tipo da equipe em texto
const char *tipo_equipe_str(TipoEquipe tipo) {
    switch (tipo) {
        case EQUIPE_LINHA_VIVA: return "Linha viva";
        case EQUIPE_REDE:       return "Rede";
        default:                return "Desconhecido";
    }
}

// Converte o status da equipe em texto
const char *status_equipe_str(StatusEquipe status) {
    switch (status) {
        case EQUIPE_DISPONIVEL:     return "Disponivel";
        case EQUIPE_EM_ATENDIMENTO: return "Em atendimento";
        default:                    return "Desconhecido";
    }
}

// Converte o tipo do chamado em texto
const char *tipo_chamado_str(TipoChamado tipo) {
    switch (tipo) {
        case CHAMADO_FIO_CAIDO:        return "Fio caido";
        case CHAMADO_POSTE_DANIFICADO: return "Poste danificado";
        case CHAMADO_TRANSFORMADOR:    return "Transformador com defeito";
        case CHAMADO_FALTA_ENERGIA:    return "Falta de energia";
        default:                       return "Desconhecido";
    }
}

// Converte o status do chamado em texto
const char *status_chamado_str(StatusChamado status) {
    switch (status) {
        case CHAMADO_ABERTO:         return "Aberto";
        case CHAMADO_EM_ATENDIMENTO: return "Em atendimento";
        case CHAMADO_CONCLUIDO:      return "Concluido";
        case CHAMADO_CANCELADO:      return "Cancelado";
        default:                     return "Desconhecido";
    }
}

// Converte o nível de urgência em texto
const char *urgencia_chamado_str(int urgencia) {
    switch (urgencia) {
        case 1:  return "1 - Risco a vida";
        case 2:  return "2 - Servico essencial";
        case 3:  return "3 - Demais casos";
        default: return "Desconhecida";
    }
}

// Retorna o tipo de equipe exigido pelo tipo do chamado
TipoEquipe equipe_adequada_para_chamado(TipoChamado tipo_chamado) {
    if (tipo_chamado == CHAMADO_FIO_CAIDO || tipo_chamado == CHAMADO_TRANSFORMADOR) {
        return EQUIPE_LINHA_VIVA;
    }
    return EQUIPE_REDE;
}

// Define a faixa de urgência: 1 (Fio caído), 2 (Serviço essencial) ou 3 (Demais casos)
int calcular_urgencia_chamado(TipoChamado tipo_chamado, TipoInstalacao tipo_inst) {
    if (tipo_chamado == CHAMADO_FIO_CAIDO) {
        return 1;
    }
    if (tipo_inst == INST_SERVICO_ESSENCIAL) {
        return 2;
    }
    return 3;
}
