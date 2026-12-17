# Campo minado com IA (C++)

Projeto desenvolvido para a disciplina de Inteligência Artificial para Jogos I.

Um jogo de campo minado em terminal desenvolvido em **C++** com suporte a jogador humano e um agente de inteligência artificial capaz de jogar passo a passo ou em simulações em lote com relatório de estatísticas.

---

## Funcionalidades

* **Modos de jogo:**
  * **Jogador humano:** controle total via comandos no terminal.
  * **IA passo a passo:** acompanhe cada jogada de uma partida da IA com o tabuleiro atualizado e a justificativa da decisão tomada.
  * **IA (múltiplas simulações):** execute múltiplas partidas consecutivas e receba o resumo final com vitórias, derrotas e taxa de vitória.
* **Dificuldades disponíveis:**
  * **Fácil:** `9x9` com `10` minas
  * **Intermediário:** `16x16` com `40` minas
  * **Difícil:** `16x30` com `99` minas

---

## Arquitetura do projeto

```text
.
├── include/
│   ├── ai.hpp          # Declaração da IA e estruturas de decisão
│   ├── cell.hpp        # Representação de cada célula do tabuleiro
│   ├── engine.hpp      # Controlador principal (loop process_event, update, render)
│   ├── field.hpp       # Lógica do tabuleiro, sorteio de minas
│   └── interface.hpp   # Impressão de telas, prompts e renderização do campo
└── src/
    ├── ai.cpp
    ├── cell.cpp
    ├── engine.cpp
    ├── field.cpp
    ├── interface.cpp
    └── main.cpp
```

---

## Como compilar e executar

### No Windows

No terminal, entre na pasta `src/` e execute:

```bash
g++ -std=c++17 -Wall -Wextra -I../include *.cpp -o main.exe
```

Em seguida, execute o programa:

```bash
./main.exe
```

### No Linux/macOS

No terminal, entre na pasta `src/` e execute:

```bash
g++ -std=c++17 -Wall -Wextra -I../include *.cpp -o main
```

Em seguida, execute o programa:

```bash
./main
```

---

## Comandos

### Modo jogador humano
* `-r <linha> <coluna>` ou `--reveal <linha> <coluna>` — revela uma célula.
* `-f <linha> <coluna>` ou `--flag <linha> <coluna>` — coloca ou remove uma bandeira.
* `-q` ou `--quit` — encerra o jogo.

### Modo IA (passo a passo)
* `-n` ou `--next` — avança e executa a próxima jogada da IA.
* `-q` ou `--quit` — encerra o jogo.

### Legenda do tabuleiro
* `#` — célula oculta
* `🚩` — bandeira
* `·` — célula revelada sem minas adjacentes (`0`)
* `1` a `8` — quantidade de minas adjacentes
* `💣` — mina revelada em caso de derrota

---

## Como a IA funciona

A IA joga apenas com as informações visíveis no tabuleiro (sem acessar diretamente a posição das minas) e decide cada movimento seguindo uma hierarquia de prioridades:

1. **Movimento inicial:** abre uma posição padrão no centro do tabuleiro (`linhas / 2`, `colunas / 2`).
2. **Regras locais diretas:** analisa cada célula numérica revelada.
   * Se o total de vizinhos ocultos for igual às minas restantes ao redor, marca bandeira.
   * Se todas as minas ao redor já estiverem marcadas com bandeira, revela um vizinho oculto seguro.
3. **Dedução por sobreposição de restrições:** compara pares de células numéricas cujas vizinhanças ocultas se cruzam para deduzir minas ou casas seguras indiretas.
4. **Estimativa de menor risco:** quando não há nenhuma jogada 100% certa, calcula uma probabilidade estimada de mina (usando restrições locais ou a densidade global restante) e revela a célula de menor risco.

### Desempenho observado (várias séries de 500 partidas)
* **Fácil:** ~94% a 97% de vitórias
* **Intermediário:** ~82% a 85% de vitórias
* **Difícil:** ~35% a 41% (esperado devido à alta densidade de minas e maior frequência de escolhas sem dedução certa)