# Operação Temporal: Central de Despacho da Rede Elétrica

**Trabalho Final — Algoritmos e Estruturas de Dados I (UFPel)**

Sistema em linguagem C pura para gerenciamento e despacho emergencial de equipes da rede elétrica durante eventos climáticos severos, projetado para operar com baixo consumo de recursos, zero vazamentos de memória e alta eficiência mesmo com milhões de unidades consumidoras (UCs) cadastradas.

---

## 1. Arquitetura e Organização de Pastas

```text
TRABALHO/
├── include/
│   ├── entidades.h      # Enums, structs (Instalacao, Chamado, Equipe) e regras de urgência
│   ├── instalacoes.h    # Módulo 1: TAD Árvore AVL para Registro de Instalações
│   ├── chamados.h       # Módulo 2: TAD Fila de Prioridade (Min-Heap dinâmico)
│   ├── fila_equipes.h   # Módulo 3 (apoio): TAD Fila FIFO Encadeada de Equipes
│   ├── despacho.h       # Módulo 3: Gestão de Equipes, Lista em Campo e Despacho
│   └── historico.h      # Módulo 4: TAD Lista Duplamente Encadeada, Paginação e Consultas
├── src/
│   ├── entidades.c
│   ├── instalacoes.c
│   ├── chamados.c
│   ├── fila_equipes.c
│   ├── despacho.c
│   ├── historico.c
│   ├── main.c           # Menu interativo do operador e importador de arquivos de lote
│   └── gerador.c        # Gerador de dados fictícios para testes funcionais e de escala
├── Makefile             # Compilação automatizada com gcc -Wall -Wextra
└── README.md
```

---

## 2. Instruções de Compilação e Execução

### Compilação
Na pasta raiz do trabalho (`TRABALHO/`), execute:

```bash
make
```
*(Em Windows com MinGW puro fora do WSL, utilize `mingw32-make`.)*

Esse comando compila dois executáveis usando `gcc -Wall -Wextra -g -Iinclude` sem erros ou avisos:
- `./central` — Sistema principal da Central de Despacho;
- `./gerador` — Gerador de dados e operações fictícias para testes.

Para limpar os binários e arquivos temporários:
```bash
make clean
```

### Gerando Dados Fictícios para Teste
O gerador cria automaticamente instalações com UCs únicas embaralhadas, equipes e simulações de chamados (todos 100% sintéticos e fictícios):

```bash
# Uso padrão (10.000 instalações, 12 equipes e 60 chamados em dados_ficticios.txt):
./gerador

# Uso personalizado: ./gerador <qtd_instalacoes> <qtd_equipes> <qtd_chamados> <arquivo_saida>
# Exemplo de teste de escala com 1.000.000 (1 milhão) de instalações:
./gerador 1000000 30 500 dados_ficticios.txt
```

### Executando a Central de Despacho
1. **Iniciando direto no menu interativo:**
   ```bash
   ./central
   ```
   *(Dentro do menu principal, a opção `5` também permite carregar qualquer arquivo gerado pelo `./gerador` a qualquer momento.)*

2. **Iniciando já com carga prévia de um arquivo de dados fictícios:**
   ```bash
   ./central dados_ficticios.txt
   ```

3. **Verificação de memória com Valgrind:**
   ```bash
   valgrind --leak-check=full --show-leak-kinds=all ./central dados_ficticios.txt
   ```
   *(Para execução automatizada em lote sem abrir o menu interativo, adicione `--batch`: `valgrind --leak-check=full ./central dados_ficticios.txt --batch`.)*

---

## 3. Justificativa das Estruturas de Dados por Módulo

Foram implementadas **quatro estruturas de dados clássicas distintas do zero** (Árvore AVL, Min-Heap Dinâmico, Fila Encadeada FIFO e Lista Duplamente Encadeada), além de Lista Simplesmente Encadeada para o controle de equipes em campo:

### Módulo 1 — Registro de Instalações: **Árvore AVL**
- **Problema:** Manter o cadastro de milhões de unidades consumidoras (UCs) em hardware modesto, garantindo localização rápida da instalação pela UC a cada ligação recebida, além de inserções, atualizações e remoções sem degeneração.
- **Por que Árvore AVL?** Durante um temporal, o cadastro da distribuidora já está majoritariamente consolidado e a imensa maioria das operações sobre o Módulo 1 consiste em **buscas por chave (UC)** na abertura e no encerramento de chamados (*cenário de muita leitura e pouca escrita*). O balanceamento rígido da AVL ($|FB| \le 1$ em todos os nós) mantém a altura estritamente logarítmica — para $1.000.000$ de instalações, uma busca iterativa realiza no máximo $\approx 20$ comparações ($O(\log n)$ no pior caso), impedindo que inserções ordenadas degenerem a árvore em $O(n)$ como ocorreria em uma ABB comum.

### Módulo 2 — Central de Chamados: **Fila de Prioridade (Min-Heap Binário Dinâmico)**
- **Problema:** Receber milhares de chamados simultâneos, atender sempre o mais urgente primeiro (1: *Risco à vida / Fio caído*; 2: *Serviço essencial*; 3: *Demais casos*) e desempatar chamados de mesma urgência pela ordem de chegada.
- **Por que Min-Heap Dinâmico?** Representado em vetor redimensionável (`realloc`) de ponteiros `NodoChamado*`, o Min-Heap permite consultar o próximo chamado na raiz (`itens[0]`) em **$O(1)$** e inserir ou extrair o chamado prioritário em **$O(\log n)$**, superando listas ordenadas ($O(n)$ na inserção) e listas não ordenadas ($O(n)$ na remoção). A função de comparação combina `(urgencia, ordem_chegada)`: quando dois chamados empatam na faixa de urgência, vence o de menor `ordem_chegada` (contador monotônico atribuído na abertura), garantindo comportamento FIFO exato nos empates.

### Módulo 3 — Equipes e Despacho: **Filas Encadeadas (FIFO)** + **Lista Simplesmente Encadeada**
- **Problema:** Distribuir o trabalho de forma justa dando preferência à equipe disponível há mais tempo, respeitar o tipo de equipe exigido por cada chamado e saber a qualquer momento quais equipes estão trabalhando em campo e em qual chamado.
- **Por que Duas Filas FIFO + Lista Encadeada?**
  - **Equipes disponíveis (2 Filas FIFO — uma para `Linha viva` e outra para `Rede`):** A disciplina FIFO garante justiça em **$O(1)$**: a equipe que retornou há mais tempo está sempre no `inicio` da fila correspondente (`dequeue`), e a equipe que encerra um serviço entra sempre no `fim` (`enqueue`). Separar em duas filas evita percorrer equipes incompatíveis na hora do despacho.
  - **Equipes em atendimento (Lista Simplesmente Encadeada):** Diferente do descanso, os atendimentos em campo não terminam necessariamente na mesma ordem em que saíram (um reparo simples despachado depois pode terminar antes de um reparo complexo). A Lista Encadeada permite localizar e retirar qualquer equipe que conclua o serviço ajustando apenas ponteiros.

### Módulo 4 — Encerramento e Histórico: **Lista Duplamente Encadeada**
- **Problema:** Armazenar automaticamente todos os chamados concluídos ou cancelados, exibir o histórico paginado de **5 em 5 chamados** permitindo avançar e voltar páginas, e responder a consultas estratégicas.
- **Por que Lista Duplamente Encadeada?** Mantendo ponteiro para o `fim`, novos chamados encerrados entram no histórico em **$O(1)$** sem realocações. Na navegação paginada, os ponteiros bidirecionais (`prox` e `ant`) permitem avançar 5 nós para a próxima página e retroceder 5 nós para a página anterior diretamente em **$O(1)$ por passo**, sem precisar reiniciar a leitura desde o começo da lista a cada recuo de página.

---

## 4. Gerenciamento de Memória: Alocação Única e Reaproveitamento de Nós

Em conformidade estrita com as regras técnicas do trabalho:
1. **Zero cópias de entidades:** `Instalacao`, `Equipe` e `Chamado` são alocados com `malloc` **uma única vez** no momento de sua criação. Todas as estruturas manipulam exclusivamente ponteiros para eles.
2. **Reaproveitamento integral de nós nas transições:**
   - **`NodoEquipe`:** Criado uma única vez no cadastro da equipe. Ao despachar, `fila_dequeue_nodo` desengata o nó da Fila FIFO (sem `free`) e o engata na Lista `em_atendimento` (sem `malloc`). Ao encerrar o serviço, o mesmo nó é desengatado da Lista e devolvido ao fim da Fila FIFO com `fila_enqueue_nodo`.
   - **`NodoChamado`:** Criado uma única vez na abertura do chamado. Seu ponteiro entra no vetor do Min-Heap, acompanha a equipe durante o atendimento em campo e, ao ser concluído (ou cancelado ainda na fila), **o mesmo `NodoChamado*`** é encadeado diretamente no fim da Lista Duplamente Encadeada do Histórico (`historico_inserir_nodo`), alterando apenas os ponteiros `ant` e `prox`.
   - **Remoção na AVL:** Mesmo no caso de remoção de nó com dois filhos na Árvore AVL, apenas o ponteiro `Instalacao*` do sucessor em-ordem é promovido, sem copiar a `struct Instalacao`.

---

## 5. Decisões de Projeto e Tratamento de Casos em Aberto

Onde o enunciado deixou o comportamento em aberto para decisão de projeto, foram adotadas e padronizadas as seguintes regras:

1. **Compatibilidade entre Tipo de Chamado e Tipo de Equipe:**
   - Chamados de **`Fio caído`** e **`Transformador com defeito`** envolvem risco elétrico direto / equipamentos energizados e exigem equipe do tipo **`Linha viva`**.
   - Chamados de **`Poste danificado`** e **`Falta de energia`** são atendidos por equipe do tipo **`Rede`**.
2. **Comportamento na Falta de Equipe Adequada:**
   - Se o chamado mais urgente no topo do Min-Heap exigir um tipo de equipe sem unidades livres no momento (ex: falta `Linha viva`), a central **não trava**: emite um aviso explícito ao operador e verifica se há equipes disponíveis do outro tipo (`Rede`) para despachar o chamado mais urgente compatível na fila — evitando ociosidade de equipes durante a crise enquanto o chamado bloqueado permanece preservado no topo de sua prioridade aguardando liberação de equipe. Se não houver equipe compatível para nenhum chamado pendente, o sistema apenas informa o operador e continua operando normalmente.
3. **Detecção de Chamados Duplicados em $O(\log n)$:**
   - Como o status da instalação acompanha os chamados (`Sem energia` desde a abertura até a conclusão/cancelamento), ao receber uma ligação busca-se a UC na Árvore AVL em $O(\log n)$: se a instalação já estiver `Sem energia`, o sistema informa imediatamente que a solicitação já está aberta/em atendimento e bloqueia a duplicação sem precisar varrer o Heap.
4. **Integridade na Remoção de Instalações e no Cancelamento de Chamados:**
   - **Remoção de instalação:** Instalações que estejam `Sem energia` (com chamado pendente ou equipe trabalhando em campo) não podem ser excluídas do cadastro até que o respectivo chamado seja encerrado ou cancelado, evitando referências órfãs a UCs inexistentes.
   - **Cancelamento de chamado:** Aplicável aos chamados pendentes (`Aberto`) na Central de Chamados; ao cancelar pela UC, o chamado é removido do Min-Heap (restaurando a propriedade de heap), a instalação volta para `Com energia` e o mesmo nó vai ao Histórico com status `Cancelado`.
5. **Consultas Estratégicas:**
   - O enunciado solicita implementar pelo menos 3 das 4 consultas estratégicas do Módulo 4; optou-se por implementar **todas as 4** (por equipe, por instalação/UC, chamados cancelados e por tipo de chamado), além de todas as consultas sugeridas nos Módulos 1 e 3.
