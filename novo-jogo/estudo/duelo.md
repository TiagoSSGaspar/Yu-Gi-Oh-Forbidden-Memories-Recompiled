# Estudo do duelo

O que o duelo do original faz, em linguagem de regras, e o que entra na
nossa primeira versão. Fontes neste repositório: `notes/research/the-game.md`
(seções 3 e 5), `notes/duel-turn-action-eligibility.md`,
`notes/duel-card-record.md`, `notes/magic-effect-groups.md`,
`notes/swords-of-revealing-light.md`, `notes/gameplay-tables.md`,
`notes/research/fusion-and-drop-tables/` e o código em `src/game/duel_*.c`.

Legenda: **[v1]** entra na primeira versão jogável; **[depois]** fica para
versões seguintes.

## 1. Cartas

- 722 cartas, identificadas por número. 621 monstros, 33 magias, 34
  equipamentos, 24 rituais, 10 armadilhas.
- **Monstro:** ATK e DEF (0 a 5000, múltiplos de 10), nível (1 a 12), um de
  20 tipos, um de 6 atributos e **duas estrelas guardiãs**.
- **Tipos:** Dragão, Mago, Zumbi, Guerreiro, Fera-Guerreira, Fera, Fera
  Alada, Demônio, Fada, Inseto, Dinossauro, Réptil, Peixe, Serpente Marinha,
  Máquina, Trovão, Água, Fogo, Pedra, Planta.
- **Atributo** (Luz, Trevas, Terra, Água, Fogo, Vento): é só informação na
  carta. Nenhum cálculo do duelo usa.
- Cada carta tem senha de 8 dígitos e custo em starchips. **[depois]**

Dados prontos: `notes/card-catalog.csv`.

## 2. Preparação **[v1]**

- Cada lado começa com **8000** pontos de vida. A cura não passa do valor
  inicial.
- Deck de **40 cartas**, no máximo **3 cópias** de cada (1 de cada peça de
  Exodia).
- Os dois decks são embaralhados e cada lado compra 5.
- Contra a máquina, o jogador sempre começa.
- O terreno começa normal, salvo oponentes com terreno próprio.
- O deck do oponente não é fixo: é sorteado de uma tabela de pesos por
  duelista (`drops.csv`, coluna de deck). **[depois]**; na v1, deck fixo.

Campo de cada lado: **5 zonas de monstro** e **5 zonas de magia/armadilha**.
Mão de até 5 cartas.

## 3. O turno **[v1]**

1. **Compra:** completa a mão até 5, uma carta por vez. Se o deck acabou
   quando uma compra é devida, o lado **perde**.
   No começo da compra: o contador das Espadas do lado diminui e todos os
   monstros voltam a ficar disponíveis para agir.
2. **Mão:** joga **exatamente uma carta ou uma combinação**. É obrigatório,
   mesmo com o campo cheio (a carta cai sobre outra). "Passar" é baixar
   algo virado para baixo.
3. **Campo:** em qualquer ordem, até encerrar: atacar, mudar posição,
   ativar magias baixadas, tentar rituais.
4. **Fim:** passa a vez.

Não existe tributo nem exigência de nível. Não existe "enjoo de invocação":
o monstro baixado pode atacar no mesmo turno. A checagem de ataque não tem
restrição de primeiro turno.

Como a mão volta a 5 e joga-se uma carta por turno, o normal é comprar 1
por turno, e um deck de 40 dura no máximo 36 turnos do próprio lado.

## 4. Jogar da mão **[v1]**

Ao baixar um monstro, o jogador escolhe:

- a **zona** (vazia, ou em cima de uma carta sua, o que vira combinação);
- **virado para cima ou para baixo**;
- **ataque ou defesa**;
- **qual das duas estrelas guardiãs** vale enquanto ele ficar no campo.

Magia ou ritual virado para cima é **usado direto da mão**, sem ocupar zona.
Virado para baixo, vai para a fileira de magia/armadilha.

## 5. Combinação: fusão, equipamento e falha **[v1]**

Duas cartas se encontram quando são marcadas juntas na mão ou quando uma é
jogada sobre outra no campo. O jogo tenta, nesta ordem:

1. **Fusão.** Consulta a tabela de pares (`fusions.csv`: 25.131 receitas,
   204 resultados). A tabela é simétrica: a ordem das duas não importa. O
   resultado entra virado para cima, com os números dele, e **perde os
   bônus de equipamento** que o material tinha.
2. **Equipamento.** Se uma é equipamento e a outra monstro, consulta a
   tabela de pares aceitos (`equips.csv`: 4.041 pares). Se vale, o monstro
   ganha **+500 em ATK e DEF** de forma permanente (Megamorph dá +1000). O
   equipamento é consumido.
3. **Falha.** Se só uma das duas é monstro, o monstro fica e a outra é
   descartada. Se as duas são monstros (ou nenhuma), a **primeira** é
   descartada e a segunda fica.

Cadeias de 3 ou mais são resolvidas em pares, na ordem marcada: as duas
primeiras, depois o resultado com a terceira, e assim por diante. Cada
passo pode dar certo ou falhar. Quem sobra no fim é o que vai para o campo.

## 6. Números do monstro em campo **[v1]**

```
ATK efetivo = limita(ATK da carta + modificador + bônus de terreno, 0, 9999)
DEF efetiva = limita(DEF da carta + modificador + bônus de terreno, 0, 9999)
```

- O **modificador** é um número só, que vale para ATK e DEF: soma os
  equipamentos (+500 cada) e as penalidades (Círculo: −500; Feitiço das
  Sombras: −1000).
- O **bônus de terreno** é ±500 conforme o tipo do monstro (tabela na
  seção 5.6 de `the-game.md`). **[depois]**; na v1 o terreno é sempre normal.
- Tudo é somado antes de limitar.

## 7. Estrelas guardiãs **[v1]**

Dois ciclos que não se cruzam. "A → B" quer dizer A é forte contra B:

- Marte → Júpiter → Saturno → Urano → Plutão → Netuno → Marte
- Mercúrio → Sol → Lua → Vênus → Mercúrio

Na batalha, compara a estrela escolhida do atacante com a do defensor:
**+500** se a do atacante vence, **−500** se perde, 0 nos outros casos.

## 8. Batalha **[v1]**

Pode atacar o monstro que está no campo, em posição de ataque e que ainda
não agiu no turno. Cada monstro ataca uma vez por turno. Depois de atacar,
não pode mais mudar de posição no turno. Mudar de posição antes não gasta
o ataque.

**Ataque direto:** só se o oponente não tem nenhum monstro. Tira o ATK
efetivo inteiro dos pontos de vida, sem estrela guardiã.

**Contra um monstro:**

```
valor do atacante = min(ATK efetivo + ajuste da estrela, 9999)
valor do defensor = ATK efetivo (se em ataque) ou DEF efetiva (se em defesa)
margem            = valor do atacante − valor do defensor
```

O ajuste da estrela entra só no lado do atacante (como +500 ou −500), e
por isso afeta também o dano.

| Defensor em | margem > 0 | margem < 0 | margem = 0 |
|---|---|---|---|
| Ataque | defensor destruído; dono dele perde a margem | atacante destruído; dono dele perde a margem | os dois destruídos, sem dano |
| Defesa | defensor destruído, sem dano | ninguém destruído; dono do atacante perde a margem | nada acontece |

Defensor virado para baixo é revelado pelo ataque e resolvido igual.

## 9. Magias **[depois]**

O jogo não lê texto de carta: cada magia pertence a um de 14 grupos de
comportamento, com um parâmetro por carta.

| Grupo | Efeito | Cartas |
|---|---|---|
| Terreno | Troca o terreno dos dois lados | 6 |
| Cura | +200 / 500 / 1000 / 2000 / 5000 de vida, até o valor inicial | 5 |
| Dano direto | 50 / 100 / 200 / 500 / 1000 no oponente | 5 |
| Destruição geral | Buraco Negro (todos os monstros); Jarro (dragões do oponente) | 2 |
| Remoção por tipo | Destrói os monstros do oponente de um tipo; Crush Card: ATK ≥ 1500 | 7 |
| Stop Defense | Vira um defensor do oponente para ataque | 1 |
| Raigeki | Destrói todos os monstros do oponente | 1 |
| Luz Reveladora | Revela os monstros virados do oponente | 1 |
| Penalidade | −500 ou −1000 em todos os monstros do oponente | 2 |
| Espadas | Revela o campo do oponente e bloqueia os ataques dele por 3 turnos | 1 |
| Cursebreaker | Desfaz as penalidades nos seus monstros | 1 |
| Ritual | Ver seção 11 | 24 |
| Espanador | Destrói as magias/armadilhas do oponente | 1 |
| Sem efeito ao jogar | Equipamentos e armadilhas | 44 |

Magia sem alvo é simplesmente consumida.

## 10. Armadilhas **[depois]**

Ficam viradas para baixo e disparam sozinhas na ação do oponente.

- **Seis de ataque:** destroem o atacante se o ATK dele for menor ou igual
  ao limite: 500, 1000, 1500, 2000, 3000, e sem limite. Uma por ataque.
  Com várias no campo, dispara a de menor limite que ainda cobre o ataque.
- **Fake Trap:** dispara se nenhuma das seis serviu; é isca.
- **Goblin Fan:** devolve dano direto de magia.
- **Bad Reaction to Simochi:** transforma cura do oponente em dano.
- **Reverse Trap:** transforma aumento em redução.

## 11. Rituais **[depois]**

24 receitas: carta de ritual + 3 monstros específicos no seu campo → monstro
resultado. Os tributos valem virados para baixo ou em defesa. Sem os três,
o ritual é consumido à toa.

## 12. Fim do duelo

- Pontos de vida de um lado chegam a 0. **[v1]**
- Um lado não consegue comprar. **[v1]**
- As 5 peças de Exodia na mão depois da compra. **[depois]**

## 13. Oponente

No original, cada duelista tem um roteiro próprio, interpretado por uma
pequena máquina virtual com 67 comandos (`src/game/ai_script_*.c`):
"mais forte", "melhor combinação", "achar quem mata", sorteios e desvios.
Comportamentos conhecidos: funde bastante, funde mais quando o jogador abre
virado para baixo, volta o terreno para o dele, e o Pegasus enxerga as
cartas viradas do jogador.

**[v1]** IA simples, com as mesmas regras do jogador:

1. Achar a melhor jogada da mão pelo maior ATK final (carta sozinha ou
   combinação).
2. Baixar em ataque se vence ou empata com o mais forte do jogador; senão
   em defesa, virado para baixo.
3. Atacar todo alvo em que a margem é positiva, do mais vantajoso ao menos;
   atacar direto se o campo do jogador está vazio.

**[depois]** Estudar os roteiros do original e dar personalidade por
duelista.

## 14. Módulo de regras: esboço

**Estado do duelo**

- semente e posição do gerador aleatório
- lado da vez, número do turno, fase (compra, mão, campo, fim)
- terreno
- por lado: pontos de vida, deck (lista ordenada), mão, 5 zonas de monstro,
  5 zonas de magia, turnos de Espadas restantes
- por monstro em campo: carta, posição, virado ou não, estrela escolhida,
  modificador, já agiu no turno

**Ações**

- `jogar(cartas da mão em ordem, zona, virado, posição, estrela)`
- `atacar(zona do atacante, zona do alvo ou direto)`
- `mudar_posição(zona)`
- `ativar(zona de magia)` **[depois]**
- `encerrar_turno()`

**Contrato**

- `ações_válidas(estado)` devolve tudo o que o lado da vez pode fazer.
- `aplicar(estado, ação)` devolve o novo estado e uma lista de **eventos**
  (comprou, fundiu, atacou, destruiu, perdeu vida, venceu).
- A tela só toca animações a partir dos eventos. Nunca muda o estado.
- Replay = semente + decks + lista de ações.

## 15. Escolhas de design em aberto

Comportamentos do original que podemos manter ou mudar. Recomendação entre
parênteses.

1. **Jogar uma carta é obrigatório**, mesmo com o campo cheio. (Manter na
   v1; é o que dá o ritmo do original.)
2. **Fusão que falha descarta a primeira carta.** (Manter, e mostrar o
   resultado antes de confirmar, como o ajudante de fusão do port.)
3. **Carta jogada sobre um monstro seu que não combina o substitui.**
   (Manter com aviso de confirmação.)
4. **Estrela guardiã ajusta só o lado do atacante.** (Manter; o resultado
   prático é o conhecido ±500.)
5. **Embaralhamento:** o original faz 160 trocas aleatórias. (Trocar por
   Fisher–Yates com a nossa semente; não temos motivo para copiar.)
6. **Mão que volta a 5 todo turno**, em vez de comprar 1. (Manter; é a
   base das fusões de mão.)
7. **Atributo sem efeito.** (Manter sem efeito na v1.)

## 16. Ainda por estudar

- O trecho que trata as ações da mão (`DuelScene_UpdateHandActions`) ainda
  está em assembly no port. As regras de falha da seção 5 vêm da descrição
  em `the-game.md`; vale conferir casos de borda com um teste no port.
- Roteiros de IA por duelista.
- Formato dos modelos 3D e das animações de ataque, para o conversor.
- Pontuação, rank e prêmio do duelo (seção 6 de `the-game.md`).
