CC = gcc 								#CC: qual compilador vamos usar
CFLAGS = -Wall -Wextra -g -Iinclude		#- Wall -Wextra:exigência do enunciado:liga todos os avisos de erro do C
#-g: guarda informações do debug
# -Iinclude: avisa ao gcc que os arquivos .h estão na pasta include
SRCS = src/main.c src/fila_equipes.c						#SRCS: lista os arquivos .c
TARGET = central						#TARGET: nome do programa executável que será gerado

all: $(TARGET)
$(TARGET): $(SRCS)
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET)
