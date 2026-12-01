#include <stdio.h>
#include "entidades.h"

int main(){
    Instalacao teste;
    teste.uc = 1001;
    teste.tipo = INST_SERVICO_ESSENCIAL;
    teste.status = INST_COM_ENERGIA;

    printf("central iniciada! UC de teste %d\n",teste.uc);
    return 0;
}