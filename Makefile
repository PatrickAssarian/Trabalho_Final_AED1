# Compilador e flags exigidas pelo enunciado (-Wall -Wextra sem erros)
CC = gcc
CFLAGS = -Wall -Wextra -g -Iinclude

# Código-fonte dos módulos da Central de Despacho
SRCS_CENTRAL = src/main.c \
               src/entidades.c \
               src/instalacoes.c \
               src/chamados.c \
               src/fila_equipes.c \
               src/despacho.c \
               src/historico.c

HEADERS = include/entidades.h \
          include/instalacoes.h \
          include/chamados.h \
          include/fila_equipes.h \
          include/despacho.h \
          include/historico.h

TARGET_CENTRAL = central
TARGET_GERADOR = gerador

.PHONY: all clean

all: $(TARGET_CENTRAL) $(TARGET_GERADOR)

$(TARGET_CENTRAL): $(SRCS_CENTRAL) $(HEADERS)
	$(CC) $(CFLAGS) $(SRCS_CENTRAL) -o $(TARGET_CENTRAL)

$(TARGET_GERADOR): src/gerador.c
	$(CC) $(CFLAGS) src/gerador.c -o $(TARGET_GERADOR)

clean:
	rm -f $(TARGET_CENTRAL) $(TARGET_CENTRAL).exe $(TARGET_GERADOR) $(TARGET_GERADOR).exe *.o dados_ficticios.txt
