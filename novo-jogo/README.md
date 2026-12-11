# Novo jogo

Projeto paralelo: um jogo de cartas próprio, escrito do zero, usando o
Forbidden Memories como guia para não se perder. Esta pasta guarda o estudo
do original e, mais tarde, o importador de conteúdo. O jogo em si (projeto
Godot) terá repositório próprio.

## Decisões fechadas (2026-12-11)

| Decisão | Escolha | Motivo |
|---|---|---|
| Motor | Godot 4 | Exportar para Android é rotina; tem renderizador de compatibilidade (OpenGL ES 3) para aparelho fraco |
| Linguagem | GDScript em tudo | O que importa é o jogo sair; iteração rápida, uma linguagem só, sem biblioteca nativa por plataforma |
| Regras | Módulo isolado e determinístico | Estado + ação → novo estado, RNG com seed, só inteiros. Dá replay, IA e online futuro sem reescrever |
| Alvo | Android primeiro; PC sai junto | Todo mundo tem celular |
| Memória | Rodar em aparelho de 4 GB | Orçamento do jogo abaixo de ~1 GB; carregar só o que o duelo usa |
| Visual | Campo 3D, monstros que atacam, tela deitada | Como o original |
| Conteúdo inicial | Importado do disco por ferramenta Python | Pontapé inicial; o jogo só lê a pasta de conteúdo, então trocar depois é substituir arquivos |
| Online | Depois | O núcleo determinístico já deixa pronto |

Rust foi considerado e descartado: desempenho não é gargalo num jogo de
cartas, e Rust dentro do Godot complica justamente o alvo principal (celular).

## Conteúdo

- [`estudo/duelo.md`](estudo/duelo.md): como o duelo do original funciona e
  o que a nossa primeira versão vai ter.
