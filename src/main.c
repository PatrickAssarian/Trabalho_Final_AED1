#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "entidades.h"
#include "instalacoes.h"
#include "chamados.h"
#include "fila_equipes.h"
#include "despacho.h"
#include "historico.h"

// Agrupa os 4 módulos da Central de Despacho
typedef struct {
    RegistroInstalacoes instalacoes; // Módulo 1: Árvore AVL
    CentralChamados chamados;        // Módulo 2: Min-Heap
    GerenciadorEquipes equipes;      // Módulo 3: Filas FIFO + Lista Encadeada
    Historico historico;             // Módulo 4: Lista Duplamente Encadeada
} SistemaCentral;

// -------------------- Funções utilitárias de leitura segura --------------------

static void remover_quebra_linha(char *str) {
    if (str == NULL) {
        return;
    }
    size_t len = strlen(str);
    while (len > 0 && (str[len - 1] == '\n' || str[len - 1] == '\r')) {
        str[len - 1] = '\0';
        len--;
    }
}

static int ler_inteiro(const char *prompt, int *saida) {
    char buffer[128];
    while (1) {
        printf("%s", prompt);
        if (fgets(buffer, sizeof(buffer), stdin) == NULL) {
            return 0;
        }
        char *fim = NULL;
        long val = strtol(buffer, &fim, 10);
        if (fim != buffer && (*fim == '\n' || *fim == '\r' || *fim == '\0')) {
            *saida = (int)val;
            return 1;
        }
        printf("  -> Entrada invalida. Digite um numero inteiro.\n");
    }
}

static int ler_texto(const char *prompt, char *destino, size_t tamanho) {
    while (1) {
        printf("%s", prompt);
        if (fgets(destino, (int)tamanho, stdin) == NULL) {
            return 0;
        }
        remover_quebra_linha(destino);
        if (destino[0] != '\0') {
            return 1;
        }
        printf("  -> O campo nao pode ficar vazio.\n");
    }
}

static int escolher_tipo_instalacao(TipoInstalacao *tipo_out) {
    int op = -1;
    printf("  Tipos de Instalacao:\n");
    printf("    0 - Residencial\n");
    printf("    1 - Comercial\n");
    printf("    2 - Industrial\n");
    printf("    3 - Servico essencial (hospital, bomba d'agua, semaforo)\n");
    while (1) {
        if (!ler_inteiro("  Escolha o tipo (0-3): ", &op)) {
            return 0;
        }
        if (op >= 0 && op <= 3) {
            *tipo_out = (TipoInstalacao)op;
            return 1;
        }
        printf("  -> Opcao fora da faixa (0 a 3).\n");
    }
}

static int escolher_tipo_equipe(TipoEquipe *tipo_out) {
    int op = -1;
    printf("  Tipos de Equipe:\n");
    printf("    0 - Linha viva (rede energizada / situacoes de risco)\n");
    printf("    1 - Rede (reparos de rede comuns)\n");
    while (1) {
        if (!ler_inteiro("  Escolha o tipo (0-1): ", &op)) {
            return 0;
        }
        if (op == 0 || op == 1) {
            *tipo_out = (TipoEquipe)op;
            return 1;
        }
        printf("  -> Opcao fora da faixa (0 ou 1).\n");
    }
}

static int escolher_tipo_chamado(TipoChamado *tipo_out) {
    int op = -1;
    printf("  Tipos de Chamado:\n");
    printf("    0 - Fio caido (Urgencia 1 - Risco a vida | Equipe: Linha viva)\n");
    printf("    1 - Poste danificado (Equipe: Rede)\n");
    printf("    2 - Transformador com defeito (Equipe: Linha viva)\n");
    printf("    3 - Falta de energia (Equipe: Rede)\n");
    while (1) {
        if (!ler_inteiro("  Escolha o tipo (0-3): ", &op)) {
            return 0;
        }
        if (op >= 0 && op <= 3) {
            *tipo_out = (TipoChamado)op;
            return 1;
        }
        printf("  -> Opcao fora da faixa (0 a 3).\n");
    }
}

// -------------------- Importador de Arquivo de Dados/Comandos --------------------

static int carregar_arquivo_lote(SistemaCentral *sys, const char *caminho) {
    FILE *arq = fopen(caminho, "r");
    if (arq == NULL) {
        printf("\n[Erro] Nao foi possivel abrir o arquivo '%s'.\n", caminho);
        printf("Dica: gere um arquivo primeiro com './gerador' no terminal!\n");
        return 0;
    }

    clock_t inicio_tempo = clock();
    char linha[256];
    int cont_inst = 0, cont_eq = 0, cont_ch = 0, cont_dup = 0;
    int cont_desp = 0, cont_enc = 0, cont_canc = 0;

    // Redireciona mensagens verbosas de despacho durante carga massiva
    while (fgets(linha, sizeof(linha), arq) != NULL) {
        remover_quebra_linha(linha);
        if (linha[0] == '\0' || linha[0] == '#') {
            continue;
        }

        char *cmd = strtok(linha, ";");
        if (cmd == NULL) {
            continue;
        }

        if (strcmp(cmd, "INST") == 0) {
            char *s_uc = strtok(NULL, ";");
            char *s_tipo = strtok(NULL, ";");
            char *s_titular = strtok(NULL, ";");
            if (s_uc && s_tipo && s_titular) {
                int uc = atoi(s_uc);
                int t = atoi(s_tipo);
                if (t >= 0 && t <= 3) {
                    if (instalacoes_cadastrar(&sys->instalacoes, uc, s_titular, (TipoInstalacao)t) == 1) {
                        cont_inst++;
                    }
                }
            }
        } else if (strcmp(cmd, "EQUIPE") == 0) {
            char *s_tipo = strtok(NULL, ";");
            char *s_nome = strtok(NULL, ";");
            if (s_tipo && s_nome) {
                int t = atoi(s_tipo);
                if (t == 0 || t == 1) {
                    if (equipes_cadastrar(&sys->equipes, s_nome, (TipoEquipe)t) == 1) {
                        cont_eq++;
                    }
                }
            }
        } else if (strcmp(cmd, "CHAMADO") == 0) {
            char *s_uc = strtok(NULL, ";");
            char *s_tipo = strtok(NULL, ";");
            if (s_uc && s_tipo) {
                int uc = atoi(s_uc);
                int t = atoi(s_tipo);
                if (t >= 0 && t <= 3) {
                    int r = central_abrir_chamado(&sys->chamados, &sys->instalacoes, uc, (TipoChamado)t, NULL);
                    if (r == 1) {
                        cont_ch++;
                    } else if (r == 0) {
                        cont_dup++;
                    }
                }
            }
        } else if (strcmp(cmd, "CANCELAR") == 0) {
            char *s_uc = strtok(NULL, ";");
            if (s_uc) {
                if (central_cancelar_chamado(&sys->chamados, &sys->instalacoes, &sys->historico, atoi(s_uc)) == 1) {
                    cont_canc++;
                }
            }
        } else if (strcmp(cmd, "DESPACHAR") == 0) {
            int r = equipes_despachar_proximo(&sys->equipes, &sys->chamados);
            if (r == 1 || r == 2) {
                cont_desp++;
            }
        } else if (strcmp(cmd, "ENCERRAR") == 0) {
            char *s_nome = strtok(NULL, ";");
            if (s_nome) {
                if (equipes_encerrar_atendimento(&sys->equipes, &sys->instalacoes, &sys->historico, s_nome) == 1) {
                    cont_enc++;
                }
            }
        }
    }

    fclose(arq);
    double ms = ((double)(clock() - inicio_tempo) * 1000.0) / (double)CLOCKS_PER_SEC;

    printf("\n==================== RESUMO DA CARGA DO ARQUIVO '%s' ====================\n", caminho);
    printf("  Tempo total de processamento:  %.2f ms\n", ms);
    printf("  Instalacoes cadastradas:       %d (Altura atual da Arvore AVL: %d)\n",
           cont_inst, instalacoes_altura(&sys->instalacoes));
    printf("  Equipes cadastradas:           %d\n", cont_eq);
    printf("  Chamados abertos:              %d (Duplicados bloqueados: %d)\n", cont_ch, cont_dup);
    printf("  Chamados cancelados na fila:   %d\n", cont_canc);
    printf("  Despachos realizados:          %d\n", cont_desp);
    printf("  Atendimentos concluidos:       %d\n", cont_enc);
    printf("==========================================================================\n");
    return 1;
}

// -------------------- Submenus dos 4 Módulos --------------------

static void menu_instalacoes(SistemaCentral *sys) {
    int op = -1;
    while (1) {
        printf("\n----------- MODULO 1: REGISTRO DE INSTALACOES (Arvore AVL) -----------\n");
        printf("  Total cadastradas: %d | Altura da AVL: %d\n",
               sys->instalacoes.total_instalacoes, instalacoes_altura(&sys->instalacoes));
        printf("  1 - Cadastrar instalacao\n");
        printf("  2 - Consultar instalacao pela UC\n");
        printf("  3 - Atualizar informacoes de instalacao\n");
        printf("  4 - Remover instalacao\n");
        printf("  5 - Listar instalacoes sem energia\n");
        printf("  6 - Contar quantas instalacoes estao sem energia\n");
        printf("  7 - Listar instalacoes por tipo\n");
        printf("  0 - Voltar ao menu principal\n");

        if (!ler_inteiro("Opcao: ", &op) || op == 0) {
            break;
        }

        if (op == 1) {
            int uc;
            char titular[100];
            TipoInstalacao tipo;
            if (!ler_inteiro("  Numero da UC (> 0): ", &uc)) break;
            if (!ler_texto("  Nome do titular: ", titular, sizeof(titular))) break;
            if (!escolher_tipo_instalacao(&tipo)) break;

            int r = instalacoes_cadastrar(&sys->instalacoes, uc, titular, tipo);
            if (r == 1) {
                printf("  -> Instalacao UC %d cadastrada com sucesso!\n", uc);
            } else if (r == 0) {
                printf("  -> [Bloqueado] Ja existe uma instalacao cadastrada com a UC %d.\n", uc);
            } else {
                printf("  -> [Erro] Falha ao cadastrar instalacao (verifique se UC > 0).\n");
            }
        } else if (op == 2) {
            int uc;
            if (!ler_inteiro("  Numero da UC para busca: ", &uc)) break;
            Instalacao *inst = instalacoes_buscar(&sys->instalacoes, uc);
            if (inst != NULL) {
                printf("\n  Instalacao encontrada:\n");
                exibir_instalacao(inst);
            } else {
                printf("  -> Instalacao UC %d nao encontrada.\n", uc);
            }
        } else if (op == 3) {
            int uc;
            if (!ler_inteiro("  Numero da UC para atualizar: ", &uc)) break;
            Instalacao *inst = instalacoes_buscar(&sys->instalacoes, uc);
            if (inst == NULL) {
                printf("  -> Instalacao UC %d nao encontrada.\n", uc);
            } else {
                char novo_titular[100];
                TipoInstalacao novo_tipo;
                printf("  Dados atuais:\n");
                exibir_instalacao(inst);
                if (!ler_texto("  Novo nome do titular: ", novo_titular, sizeof(novo_titular))) break;
                if (!escolher_tipo_instalacao(&novo_tipo)) break;
                instalacoes_atualizar(&sys->instalacoes, uc, novo_titular, novo_tipo);
                printf("  -> Instalacao UC %d atualizada com sucesso!\n", uc);
            }
        } else if (op == 4) {
            int uc;
            if (!ler_inteiro("  Numero da UC para remover: ", &uc)) break;
            int r = instalacoes_remover(&sys->instalacoes, uc);
            if (r == 1) {
                printf("  -> Instalacao UC %d removida e Arvore AVL rebalanceada!\n", uc);
            } else if (r == -1) {
                printf("  -> [Bloqueado] A UC %d esta sem energia (possui chamado ativo). Encerre ou cancele o chamado antes.\n", uc);
            } else {
                printf("  -> Instalacao UC %d nao encontrada.\n", uc);
            }
        } else if (op == 5) {
            instalacoes_listar_sem_energia(&sys->instalacoes);
        } else if (op == 6) {
            int qtd = instalacoes_contar_sem_energia(&sys->instalacoes);
            printf("\n  -> Total de instalacoes sem energia no momento: %d\n", qtd);
        } else if (op == 7) {
            TipoInstalacao tipo;
            if (!escolher_tipo_instalacao(&tipo)) break;
            instalacoes_listar_por_tipo(&sys->instalacoes, tipo);
        } else {
            printf("  -> Opcao invalida.\n");
        }
    }
}

static void menu_chamados(SistemaCentral *sys) {
    int op = -1;
    while (1) {
        printf("\n----------- MODULO 2: CENTRAL DE CHAMADOS (Fase de Abertura / Min-Heap) -----------\n");
        printf("  Chamados aguardando na Central: %d\n", sys->chamados.tamanho);
        printf("  1 - Receber ligacao e abrir chamado\n");
        printf("  2 - Cancelar chamado pendente (pela UC)\n");
        printf("  3 - Consultar o proximo chamado a ser atendido\n");
        printf("  4 - Listar todos os chamados pendentes\n");
        printf("  0 - Voltar ao menu principal\n");

        if (!ler_inteiro("Opcao: ", &op) || op == 0) {
            break;
        }

        if (op == 1) {
            int uc;
            TipoChamado tipo;
            if (!ler_inteiro("  UC informada pelo cliente: ", &uc)) break;

            Instalacao *inst = instalacoes_buscar(&sys->instalacoes, uc);
            if (inst == NULL) {
                printf("  -> [Erro] UC %d nao encontrada no cadastro da distribuidora.\n", uc);
                continue;
            }
            if (inst->status == INST_SEM_ENERGIA) {
                printf("  -> [Aviso ao Cliente] Ja existe uma solicitacao aberta ou em atendimento para a UC %d (%s). Chamado duplicado evitado!\n",
                       uc, inst->titular);
                continue;
            }

            printf("  Cliente localizado: %s (%s)\n", inst->titular, tipo_instalacao_str(inst->tipo));
            if (!escolher_tipo_chamado(&tipo)) break;

            Chamado *criado = NULL;
            int r = central_abrir_chamado(&sys->chamados, &sys->instalacoes, uc, tipo, &criado);
            if (r == 1 && criado != NULL) {
                printf("  -> Chamado #%ld aberto com sucesso! Urgencia definida: [%s]. Instalacao marcada como Sem Energia.\n",
                       criado->ordem_chegada, urgencia_chamado_str(criado->urgencia));
            } else {
                printf("  -> [Erro] Nao foi possivel abrir o chamado.\n");
            }
        } else if (op == 2) {
            int uc;
            if (!ler_inteiro("  UC do chamado pendente a cancelar: ", &uc)) break;
            if (central_cancelar_chamado(&sys->chamados, &sys->instalacoes, &sys->historico, uc) == 1) {
                printf("  -> Chamado da UC %d cancelado! A instalacao voltou a ter energia e o registro foi movido ao Historico.\n", uc);
            } else {
                printf("  -> Nao ha chamado pendente na Central para a UC %d (verifique se ja esta em atendimento ou se nao existe).\n", uc);
            }
        } else if (op == 3) {
            const Chamado *prox = central_consultar_proximo(&sys->chamados);
            if (prox == NULL) {
                printf("\n  -> Nenhum chamado aguardando na Central.\n");
            } else {
                printf("\n  Proximo chamado na fila de prioridade (raiz do Min-Heap):\n");
                exibir_chamado_resumo(prox);
            }
        } else if (op == 4) {
            central_listar_pendentes(&sys->chamados);
        } else {
            printf("  -> Opcao invalida.\n");
        }
    }
}

static void menu_equipes_despacho(SistemaCentral *sys) {
    int op = -1;
    while (1) {
        printf("\n----------- MODULO 3: EQUIPES E DESPACHO (Fase de Atendimento / Filas FIFO) -----------\n");
        printf("  Disponiveis -> Linha Viva: %d | Rede: %d || Em campo: %d\n",
               sys->equipes.disponiveis_linha_viva.quantidade,
               sys->equipes.disponiveis_rede.quantidade,
               sys->equipes.qtd_em_atendimento);
        printf("  1 - Cadastrar equipe\n");
        printf("  2 - Despachar o proximo chamado\n");
        printf("  3 - Encerrar atendimento (equipe concluiu servico em campo)\n");
        printf("  4 - Listar todas as equipes\n");
        printf("  5 - Listar equipes disponiveis (ordem FIFO)\n");
        printf("  6 - Listar equipes em atendimento e seus chamados\n");
        printf("  7 - Consultar equipe pelo nome\n");
        printf("  8 - Consultar qual equipe atende o chamado de uma instalacao (UC)\n");
        printf("  0 - Voltar ao menu principal\n");

        if (!ler_inteiro("Opcao: ", &op) || op == 0) {
            break;
        }

        if (op == 1) {
            char nome[50];
            TipoEquipe tipo;
            if (!ler_texto("  Nome unico da equipe (ex: Equipe 07): ", nome, sizeof(nome))) break;
            if (!escolher_tipo_equipe(&tipo)) break;

            int r = equipes_cadastrar(&sys->equipes, nome, tipo);
            if (r == 1) {
                printf("  -> Equipe '%s' (%s) cadastrada e adicionada ao fim da fila de disponiveis!\n",
                       nome, tipo_equipe_str(tipo));
            } else if (r == 0) {
                printf("  -> [Bloqueado] Ja existe uma equipe com o nome '%s'.\n", nome);
            } else {
                printf("  -> [Erro] Falha ao cadastrar equipe.\n");
            }
        } else if (op == 2) {
            equipes_despachar_proximo(&sys->equipes, &sys->chamados);
        } else if (op == 3) {
            if (sys->equipes.qtd_em_atendimento == 0) {
                printf("\n  -> Nenhuma equipe esta em atendimento no momento.\n");
                continue;
            }
            equipes_listar_em_atendimento(&sys->equipes);
            char nome[50];
            if (!ler_texto("  Informe o nome da equipe que terminou o servico: ", nome, sizeof(nome))) break;
            if (equipes_encerrar_atendimento(&sys->equipes, &sys->instalacoes, &sys->historico, nome) == 1) {
                printf("  -> Atendimento encerrado! Equipe '%s' voltou ao fim da fila de disponiveis, instalacao voltou a ter energia e chamado foi registrado no Historico.\n", nome);
            } else {
                printf("  -> Equipe '%s' nao foi encontrada na lista de equipes em atendimento.\n", nome);
            }
        } else if (op == 4) {
            equipes_listar_todas(&sys->equipes);
        } else if (op == 5) {
            equipes_listar_disponiveis(&sys->equipes);
        } else if (op == 6) {
            equipes_listar_em_atendimento(&sys->equipes);
        } else if (op == 7) {
            char nome[50];
            if (!ler_texto("  Nome da equipe: ", nome, sizeof(nome))) break;
            const Equipe *eq = equipes_buscar_por_nome(&sys->equipes, nome);
            if (eq != NULL) {
                printf("\n  Equipe localizada:\n");
                exibir_equipe(eq);
            } else {
                printf("  -> Equipe '%s' nao encontrada.\n", nome);
            }
        } else if (op == 8) {
            int uc;
            if (!ler_inteiro("  Numero da UC da instalacao: ", &uc)) break;
            const Equipe *eq = equipes_consultar_por_instalacao(&sys->equipes, uc);
            if (eq != NULL) {
                printf("\n  A instalacao UC %d esta sendo atendida por:\n", uc);
                exibir_equipe(eq);
            } else {
                printf("  -> Nenhuma equipe esta atendendo a UC %d em campo neste momento.\n", uc);
            }
        } else {
            printf("  -> Opcao invalida.\n");
        }
    }
}

static void menu_historico(SistemaCentral *sys) {
    int op = -1;
    while (1) {
        printf("\n----------- MODULO 4: ENCERRAMENTO E HISTORICO (Lista Duplamente Encadeada) -----------\n");
        printf("  Total de chamados no Historico: %d\n", sys->historico.quantidade);
        printf("  1 - Navegar pelo historico pagina a pagina (5 por pagina)\n");
        printf("  2 - Encerrar atendimento de equipe em campo\n");
        printf("  3 - Consulta estrategica: Chamados atendidos por uma equipe\n");
        printf("  4 - Consulta estrategica: Chamados de uma instalacao (UC)\n");
        printf("  5 - Consulta estrategica: Chamados cancelados\n");
        printf("  6 - Consulta estrategica: Chamados por tipo\n");
        printf("  0 - Voltar ao menu principal\n");

        if (!ler_inteiro("Opcao: ", &op) || op == 0) {
            break;
        }

        if (op == 1) {
            historico_navegar(&sys->historico);
        } else if (op == 2) {
            if (sys->equipes.qtd_em_atendimento == 0) {
                printf("\n  -> Nenhuma equipe esta em atendimento no momento.\n");
                continue;
            }
            equipes_listar_em_atendimento(&sys->equipes);
            char nome[50];
            if (!ler_texto("  Informe o nome da equipe que terminou o servico: ", nome, sizeof(nome))) break;
            if (equipes_encerrar_atendimento(&sys->equipes, &sys->instalacoes, &sys->historico, nome) == 1) {
                printf("  -> Atendimento encerrado com sucesso e registrado automaticamente no Historico!\n");
            } else {
                printf("  -> Equipe '%s' nao esta em atendimento no momento.\n", nome);
            }
        } else if (op == 3) {
            char nome[50];
            if (!ler_texto("  Nome da equipe: ", nome, sizeof(nome))) break;
            historico_consultar_por_equipe(&sys->historico, nome);
        } else if (op == 4) {
            int uc;
            if (!ler_inteiro("  Numero da UC: ", &uc)) break;
            historico_consultar_por_uc(&sys->historico, uc);
        } else if (op == 5) {
            historico_consultar_cancelados(&sys->historico);
        } else if (op == 6) {
            TipoChamado tipo;
            if (!escolher_tipo_chamado(&tipo)) break;
            historico_consultar_por_tipo(&sys->historico, tipo);
        } else {
            printf("  -> Opcao invalida.\n");
        }
    }
}

// -------------------- Inicialização, Loop Principal e Liberação Total --------------------

int main(int argc, char *argv[]) {
    SistemaCentral sys;
    instalacoes_iniciar(&sys.instalacoes);
    if (!central_iniciar(&sys.chamados)) {
        fprintf(stderr, "Erro fatal ao inicializar a Central de Chamados.\n");
        return 1;
    }
    equipes_iniciar(&sys.equipes);
    historico_iniciar(&sys.historico);

    // Se um arquivo de lote for passado na linha de comando (ex: ./central dados_ficticios.txt)
    if (argc > 1) {
        carregar_arquivo_lote(&sys, argv[1]);
        // Modo batch opcional (--batch) para testes automatizados de estresse e Valgrind
        if (argc > 2 && strcmp(argv[2], "--batch") == 0) {
            equipes_liberar(&sys.equipes);
            central_liberar(&sys.chamados);
            historico_liberar(&sys.historico);
            instalacoes_liberar(&sys.instalacoes);
            return 0;
        }
    }

    int op = -1;
    while (1) {
        printf("\n===========================================================================\n");
        printf("       OPERACAO TEMPORAL - CENTRAL DE DESPACHO DA REDE ELETRICA\n");
        printf("===========================================================================\n");
        printf("  [Status] Instalacoes: %d | Fila Central: %d | Equipes Livres: %d | Em Campo: %d | Historico: %d\n",
               sys.instalacoes.total_instalacoes,
               sys.chamados.tamanho,
               sys.equipes.disponiveis_linha_viva.quantidade + sys.equipes.disponiveis_rede.quantidade,
               sys.equipes.qtd_em_atendimento,
               sys.historico.quantidade);
        printf("---------------------------------------------------------------------------\n");
        printf("  1 - Modulo 1: Registro de Instalacoes (Arvore AVL)\n");
        printf("  2 - Modulo 2: Central de Chamados - Fase de Abertura (Min-Heap)\n");
        printf("  3 - Modulo 3: Equipes e Despacho - Fase de Atendimento (Filas FIFO)\n");
        printf("  4 - Modulo 4: Encerramento e Historico Paginado (Lista Dupla)\n");
        printf("  5 - Carregar arquivo de dados ficticios em lote\n");
        printf("  0 - Encerrar sistema\n");
        printf("---------------------------------------------------------------------------\n");

        if (!ler_inteiro("Escolha um modulo: ", &op) || op == 0) {
            break;
        }

        switch (op) {
            case 1:
                menu_instalacoes(&sys);
                break;
            case 2:
                menu_chamados(&sys);
                break;
            case 3:
                menu_equipes_despacho(&sys);
                break;
            case 4:
                menu_historico(&sys);
                break;
            case 5: {
                char caminho[128];
                printf("  Arquivo para carregar (Enter para 'dados_ficticios.txt'): ");
                if (fgets(caminho, sizeof(caminho), stdin) != NULL) {
                    remover_quebra_linha(caminho);
                    const char *alvo = (caminho[0] != '\0') ? caminho : "dados_ficticios.txt";
                    carregar_arquivo_lote(&sys, alvo);
                }
                break;
            }
            default:
                printf("  -> Opcao invalida.\n");
                break;
        }
    }

    printf("\nEncerrando Central de Despacho e liberando toda a memoria...\n");
    equipes_liberar(&sys.equipes);
    central_liberar(&sys.chamados);
    historico_liberar(&sys.historico);
    instalacoes_liberar(&sys.instalacoes);
    printf("Sistema encerrado com sucesso.\n");
    return 0;
}
