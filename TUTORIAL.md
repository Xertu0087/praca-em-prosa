# Praça & Prosa: Artigo Tutorial

**Como construir uma estação telefônica interativa que guarda histórias de Recife**

*Projetos 1 · Bacharelado em Design e Ciência da Computação, CESAR School (2026)*
Andressa Gabrielle Bastos Alves · Fabiana de Lima Araújo Oliveira · Gabriel de Araújo Ribeiro · Matheus Alexandre Mucarbel de Carvalho · Raul Santana Bezerra

---

## Sumário

1. [O que é o Praça & Prosa](#1-o-que-é-o-praça--prosa)
2. [Como funciona, em uma frase](#2-como-funciona-em-uma-frase)
3. [Lista de materiais](#3-lista-de-materiais)
4. [O circuito](#4-o-circuito)
5. [Preparando o cartão microSD com as histórias](#5-preparando-o-cartão-microsd-com-as-histórias)
6. [O código, explicado por partes](#6-o-código-explicado-por-partes)
7. [Calibrando o sensor do gancho](#7-calibrando-o-sensor-do-gancho)
8. [A estrutura física](#8-a-estrutura-física)
9. [Registro do processo: etapas e decisões](#9-registro-do-processo-etapas-e-decisões)
10. [Problemas comuns e como resolver](#10-problemas-comuns-e-como-resolver)
11. [Como adaptar para o seu contexto](#11-como-adaptar-para-o-seu-contexto)

---

## 1. O que é o Praça & Prosa

O Praça & Prosa é uma **estação telefônica interativa** pensada para espaços de convivência de pessoas idosas. Ela tem a forma de um orelhão: um fone vermelho no gancho, quatro retratos e quatro botões coloridos.

Ao tirar o fone do gancho e apertar um dos botões, a pessoa ouve, no fone, uma história de até quatro minutos gravada por uma pessoa idosa de Recife: um causo, uma lembrança, um pedaço de cidade que já não existe mais.

O objetivo não é o áudio em si. O objetivo é o que acontece **depois** do áudio: a história funciona como desculpa para começar uma conversa com quem está do lado. O conceito que guiou todas as decisões do projeto cabe em uma linha:

> **Um lugar como desculpa para se aproximar.**

Esse tutorial documenta como o protótipo funcional foi construído, por que cada escolha foi feita, e como reproduzi-lo.

![Protótipo funcional em uso](img/10-prototipo-funcional.jpg)
*O protótipo funcional em dezembro de 2026: caixa de MDF adesivada, fone de telefone ligado ao módulo de áudio e quatro botões arcade coloridos, um para cada narrador.*

---

## 2. Como funciona, em uma frase

**O áudio só toca se o botão for apertado depois que o fone já estiver fora do gancho.**

Essa regra é o coração da lógica, e ela não é um detalhe técnico, e sim uma decisão de design. Ela garante que a pessoa esteja com o fone no ouvido quando a história começar, em vez de perder os primeiros segundos. Também reproduz o gesto do orelhão, que boa parte do público-alvo conhece de memória.

Em termos de código, isso significa que o Arduino verifica **duas condições** antes de mandar tocar:

```
botão pressionado?  →  sim
fone fora do gancho?  →  sim
já tem alguma história tocando?  →  não
                                   ↓
                           toca a faixa correspondente
```

O estado do gancho é lido por uma **célula de carga** (sensor de peso) instalada sob a base do gancho. Quando o fone está apoiado, o sensor marca o peso dele. Quando a pessoa levanta o fone, a leitura cai, e o Arduino entende que o fone foi retirado.

---

## 3. Lista de materiais

### Eletrônica

| Qtd | Componente | Observação |
|---|---|---|
| 1 | Arduino Uno (R3 ou R4) | O código usa `SoftwareSerial`, que funciona nos dois |
| 1 | Módulo MP3 serial YX5300 | Placa azul com saída P2 e slot para microSD |
| 1 | Cartão microSD | Até 32 GB, formatado em **FAT32** |
| 1 | Módulo HX711 + célula de carga de 1 kg | O amplificador do sensor de peso |
| 4 | Botão arcade Ø 3,5 cm | Vermelho, verde, amarelo e azul, um por narrador |
| 1 | Potenciômetro 10 kΩ | Controle de volume (opcional, ver nota abaixo) |
| 1 | Protoboard de 830 pontos | |
| ~25 | Jumpers macho-macho e macho-fêmea | Para todas as ligações |
| 1 | Fone de telefone com fio | Pode ser um fone retrô USB/P2 ou um aparelho antigo reaproveitado |
| 1 | Fonte 5 V ou cabo USB longo | Para alimentar o Arduino |

> **Nota sobre o volume:** no protótipo final o volume ficou fixo em código (`mp3_command(CMD_SET_VOLUME, 30)`), porque em teste os usuários não mexiam no potenciômetro e ele só poluía a interface. O potenciômetro continua previsto no circuito para quem quiser deixar o ajuste acessível; a decisão está contada na seção 9.

### Estrutura

| Qtd | Material | Medida |
|---|---|---|
| 1 | Chapa de MDF 6 mm | Caixa de **44 × 70 × 28 cm** (largura × altura × profundidade) |
| 1 | Adesivo impresso da frente | 44 × 70 cm |
| 2 | Adesivo impresso das laterais | 28 × 70 cm cada |
| 4 | Retratos dos narradores impressos | 9 × 11 cm cada |
| 1 | Gancho telefônico | 22 cm de altura |
| 1 | Prateleira interna | 16 × 19 cm, impressa em 3D, para apoiar Arduino e protoboard |

---

## 4. O circuito

![Esquemático de ligações e lógica](img/13-esquematico-logico.png)
*Esquemático do protótipo: na parte de cima, os componentes e em que pino cada um é ligado; embaixo, a lógica que decide quando uma história pode tocar.*

![Montagem no Fritzing](img/11-esquematico.png)
*A mesma montagem desenhada no Fritzing, como referência de montagem física na protoboard.*

### Tabela de ligações

**Módulo MP3 YX5300**

| Pino do módulo | Vai para |
|---|---|
| VCC | 5 V do Arduino |
| GND | GND do Arduino |
| RX | **Pino 6** do Arduino |
| TX | **Pino 7** do Arduino |
| Saída P2 | Fone de telefone |

> Atenção à inversão: o **TX** do módulo vai no pino que o código chama de `ARDUINO_RX` (7), e o **RX** do módulo vai no `ARDUINO_TX` (6). Trocar os dois é o erro mais comum e faz o módulo simplesmente não responder.

**Módulo HX711 (sensor de peso)**

| Pino do módulo | Vai para |
|---|---|
| VCC | 5 V do Arduino |
| GND | GND do Arduino |
| DT (DOUT) | **Pino 8** do Arduino |
| SCK | **Pino 9** do Arduino |
| E+ / E− / A+ / A− | Fios da célula de carga, seguindo as cores do fabricante |

**Botões**

| Botão | Pino do Arduino | História |
|---|---|---|
| Vermelho | 2 | Faixa 001 |
| Verde | 3 | Faixa 002 |
| Amarelo | 4 | Faixa 003 |
| Azul | 5 | Faixa 004 |

Cada botão liga um terminal ao pino digital e o outro ao **GND**. Não é preciso resistor externo: o código usa `INPUT_PULLUP`, que ativa o resistor interno do Arduino. Com isso, o pino fica em nível alto quando solto e vai a nível baixo quando pressionado.

---

## 5. Preparando o cartão microSD com as histórias

O módulo YX5300 é exigente com a organização dos arquivos. Siga exatamente:

1. **Formate o cartão em FAT32.** Cartões vindos de fábrica em exFAT não são reconhecidos.
2. **Converta as gravações para MP3**, 128 kbps é suficiente para voz.
3. **Nomeie os arquivos com três dígitos**, na ordem dos botões:
   ```
   001.mp3   →  botão vermelho
   002.mp3   →  botão verde
   003.mp3   →  botão amarelo
   004.mp3   →  botão azul
   ```
4. **Copie os quatro arquivos na raiz do cartão**, um de cada vez e na ordem. O módulo toca por índice de gravação, não por nome: se você copiar os quatro de uma vez arrastando a pasta, o sistema operacional pode gravá-los fora de ordem e o botão vermelho vai tocar a história errada.
5. **Não deixe outros arquivos no cartão.** Pastas ocultas que alguns sistemas criam (`.Spotlight`, `System Volume Information`) costumam ser ignoradas, mas qualquer outro MP3 entra na contagem.

> **Dica de produção:** padronize o começo das gravações. No Praça & Prosa, cada áudio abre com a pessoa dizendo o primeiro nome e se é natural do Recife, e só depois conta a história. Isso dá ao ouvinte um instante para ajustar o fone e entender quem está falando.

---

## 6. O código, explicado por partes

O código completo está em [`CodigoPraça/CodigoPraça.ino`](CodigoPraça/CodigoPraça.ino). Aqui vai o passo a passo do que cada parte faz.

### 6.1 Bibliotecas e comunicação

```cpp
#include <SoftwareSerial.h>
#include "HX711.h"

#define ARDUINO_RX 7  // liga ao TX do módulo MP3
#define ARDUINO_TX 6  // liga ao RX do módulo MP3

SoftwareSerial mp3(ARDUINO_RX, ARDUINO_TX);
```

`SoftwareSerial` cria uma porta serial "de mentira" nos pinos 6 e 7. Isso deixa a porta serial de verdade (pinos 0 e 1) livre para o monitor serial, que é essencial para depurar. A biblioteca `HX711` pode ser instalada pelo Gerenciador de Bibliotecas da IDE Arduino, procurando por "HX711" de Bogdan Necula.

### 6.2 Falando com o módulo MP3

O YX5300 não tem biblioteca própria no projeto: a comunicação é feita montando os quadros de bytes na mão.

```cpp
void mp3_command(uint8_t command, uint16_t dat) {
  uint8_t frame[8];
  frame[0] = 0x7E;        // início do quadro
  frame[1] = 0xFF;        // versão
  frame[2] = 0x06;        // tamanho
  frame[3] = command;     // o comando em si
  frame[4] = 0x00;        // sem pedido de confirmação
  frame[5] = dat >> 8;    // parâmetro, byte alto
  frame[6] = dat & 0xFF;  // parâmetro, byte baixo
  frame[7] = 0xEF;        // fim do quadro
  for (uint8_t i = 0; i < 8; i++) mp3.write(frame[i]);
}
```

Todo comando é um pacote de 8 bytes que começa em `0x7E` e termina em `0xEF`. Os três que o projeto usa:

| Comando | Código | O que faz |
|---|---|---|
| `CMD_SEL_DEV` | `0x09` | Diz ao módulo para usar o cartão microSD |
| `CMD_SET_VOLUME` | `0x06` | Ajusta o volume, de 0 a 30 |
| `CMD_PLAY_W_INDEX` | `0x03` | Toca a faixa de número N |

### 6.3 Sabendo quando a história acabou

O módulo também **responde**. Quando uma faixa termina, ele envia de volta um quadro com o código `0x3D`. O código escuta esse retorno para liberar o sistema para a próxima história:

```cpp
if (cmd == RESP_TF_FINISHED && playing) {
  playing = false;   // libera para ouvir outra história
}
```

Sem isso, o sistema não teria como saber se ainda há áudio tocando, e ou cortaria histórias no meio, ou travaria para sempre depois da primeira.

A variável `playing` resolve um problema real observado em teste: as pessoas apertavam vários botões em sequência por curiosidade, e as histórias se atropelavam. Com ela, **um botão apertado durante uma história é simplesmente ignorado**, e a narrativa chega ao fim.

### 6.4 Lendo os botões sem repetição

```cpp
const unsigned long DEBOUNCE_MS = 40;
```

Um botão mecânico não fecha o contato de uma vez: ele "treme" por alguns milésimos de segundo e o Arduino leria dezenas de apertos num só toque. O *debounce* só aceita a mudança de estado depois que ela se manteve estável por 40 ms. A função `buttonPressed()` devolve `true` **uma única vez** por aperto.

### 6.5 A trava do gancho

```cpp
bool foneRetirado() {
  if (!balanca.wait_ready_timeout(1000)) return false;  // na dúvida, não toca
  float atual = balanca.get_units(3);
  return fabs(atual - pesoReferencia) > QUEDA_MINIMA;
}
```

Três coisas valem o comentário:

- **`pesoReferencia` é medido no boot**, não é um número fixo. Quando o Arduino liga, ele faz a média de 10 leituras com o fone apoiado e guarda esse valor. Assim, o protótipo se adapta a fones de pesos diferentes e à variação do sensor com a temperatura.
- **A comparação é por diferença, não por valor absoluto.** `fabs(atual - pesoReferencia) > QUEDA_MINIMA` pergunta "mudou o bastante?" em vez de "está em zero?". Isso tolera a deriva natural do sensor ao longo do dia.
- **Na dúvida, não toca.** Se o HX711 não responde, a função devolve `false`. É melhor o visitante apertar de novo do que a história tocar com o fone no gancho, onde ninguém ouviria.

> **Importante:** por isso, o protótipo precisa ser **ligado com o fone no gancho**. Se ele ligar com o fone na mão de alguém, a referência será medida errada e a trava não funcionará. Se isso acontecer, basta recolocar o fone e reiniciar.

### 6.6 Ampliando para os quatro botões

A versão do código que está no repositório foi fechada em sala com **um botão ligado** para teste:

```cpp
const uint8_t NUM_BUTTONS = 1;
const uint8_t buttonPins[NUM_BUTTONS] = {2};
```

Para a versão final de quatro histórias, troque por:

```cpp
const uint8_t NUM_BUTTONS = 4;
const uint8_t buttonPins[NUM_BUTTONS] = {2, 3, 4, 5};
```

Nada mais precisa mudar: o resto do código já trabalha com o vetor e a relação "botão `i` → faixa `i+1`" vale para os quatro.

---

## 7. Calibrando o sensor do gancho

Essa é a etapa que mais consome tempo e a que mais compensa fazer com calma.

1. **Monte a célula de carga primeiro.** Ela precisa estar parafusada com um lado fixo na estrutura e o outro livre, apoiando a base do gancho. Uma célula apoiada nos dois lados não deforma e não mede nada.
2. **Abra o monitor serial em 9600 baud** e ligue o Arduino com o fone no gancho. O código imprime a leitura a cada 500 ms:
   ```
   Raw: 843210 | Unidades: 182.47
   ```
3. **Anote o valor de `Unidades` com o fone apoiado.** Depois tire o fone e anote de novo.
4. **Defina o limiar.** `QUEDA_MINIMA` precisa ser menor que a diferença entre os dois valores, com folga. Se o fone apoiado marca 182 e retirado marca 20, a diferença é 162, então um `QUEDA_MINIMA` de 100 (o valor padrão do código) funciona bem.
   ```cpp
   const float QUEDA_MINIMA = 100.0;
   ```
5. **Se as leituras estiverem absurdas ou invertidas**, ajuste `fatorEscala`. O valor não precisa ser exato: o projeto não pesa nada, só detecta mudança. Qualquer escala estável serve.

> **Sintoma clássico:** leituras que pulam milhares de unidades sem ninguém tocar no gancho quase sempre são fio solto na célula de carga ou alimentação instável, não erro de código.

---

## 8. A estrutura física

### Medidas finais

```
Caixa de MDF ......... 44 cm (largura) × 70 cm (altura) × 28 cm (profundidade)
Retratos ............. 9 × 11 cm, dois em cima, dois embaixo
Botões ............... Ø 3,5 cm visível, um logo abaixo de cada retrato
Gancho telefônico .... 22 cm de altura, ao lado dos retratos
Adesivo da frente .... 44 × 70 cm
```

![Arte da frente](img/12-frente-arte.png)
*A frente final. Cada botão fica diretamente abaixo do retrato do narrador correspondente, e o painel "Como usar?" no rodapé mostra os quatro passos em sequência.*

### Decisões de layout que valem copiar

- **Botão embaixo da foto, nunca ao lado.** Em teste, com os botões ao lado, as pessoas erravam a associação. Embaixo, a leitura é imediata.
- **A caixa é maior do que o necessário por dentro, de propósito.** Os 44 × 70 cm não são exigência da eletrônica, e sim de presença. Um objeto pequeno numa praça não é notado.
- **O gancho ficou na frente, não na lateral.** Com a caixa alta, o gancho lateral ficava escondido de quem se aproximava de frente, e a primeira instrução ("retire o telefone do gancho") deixava de ser óbvia.
- **O painel "Como usar?" tem quatro quadrinhos ilustrados, não texto corrido.** O público é idoso e muitas vezes vai interagir sem ninguém explicando.

### Montagem interna

Dentro da caixa ficam o Arduino, a protoboard e o módulo MP3, apoiados numa prateleira de 16 × 19 cm impressa em 3D e fixada na parede interna. Os fios dos botões e do fone descem até ela. Deixe folga nos fios: você vai precisar abrir a caixa para trocar o cartão SD.

---

## 9. Registro do processo: etapas e decisões

O protótipo funcional não apareceu pronto. Ele passou por três versões, e cada uma existiu para responder uma pergunta diferente.

### Etapa 1: Protótipo não funcional em papelão (13 de outubro)

A primeira versão foi feita em papelão, à mão, sem nenhuma eletrônica. A pergunta era: **as pessoas entendem o que é esse objeto sem que ninguém explique?**

![Título escrito à mão no papelão](img/01-titulo-papelao.jpg)
*O nome ainda era "Prosa de Praça", escrito à mão. O nome e a tagline mudaram depois para "Praça & Prosa", com a tagline "Histórias que aproximam".*

![Frente do protótipo de papelão](img/02-frente-papelao.jpg)
*A frente do protótipo não funcional: quatro molduras desenhadas a lápis para as fotos, quatro botões furados no papelão e um controle de volume desenhado no rodapé. Nessa versão os botões ficavam abaixo e à esquerda de cada moldura.*

![Lateral com o gancho](img/03-lateral-gancho.jpg)
*Vista lateral. O gancho foi colocado na lateral direita, a 40 cm de altura. Essa posição foi abandonada depois: com a caixa alta, quem chegava de frente não via o fone.*

![Detalhe do gancho](img/04-gancho-detalhe.jpg)
*O gancho improvisado com palitos de sorvete e cola quente. Uma peça feia resolve uma pergunta cara: descobrimos aqui que 40 cm de gancho era demais, e a medida caiu para 22 cm.*

![Interior do protótipo de papelão](img/05-interior-barbante.jpg)
*Por dentro, barbantes ligavam cada furo de botão a um ponto central desenhado no fundo. Não era fiação, era um ensaio de onde a eletrônica precisaria passar e quanto espaço ela ocuparia.*

**O que aprendemos:** o gesto do orelhão foi reconhecido na hora por quem testou. Mas a relação entre foto e botão não era clara, e o controle de volume chamava mais atenção do que merecia.

### Etapa 2: Teste do Mágico de Oz (14 de outubro)

Na segunda versão, a frente ganhou cores, título pintado e quatro fotografias reais de praças do Recife, numeradas de 1 a 4. As instruções foram escritas em tarjas amarelas.

![Protótipo do teste Mágico de Oz](img/06-mago-de-oz.jpg)
*Versão usada no teste: título pintado, instruções em três linhas e quatro fotos numeradas. O áudio era reproduzido por uma pessoa escondida, que apertava play no celular quando o participante apertava o botão.*

Essa é a técnica do **Mágico de Oz**: o usuário acredita estar interagindo com um sistema automático, mas um humano opera a resposta por trás. Ela permite testar a experiência inteira antes de escrever uma linha de código.

**O que aprendemos:**

- As três linhas de instrução não eram lidas. Viraram os quatro quadrinhos ilustrados do painel "Como usar?".
- Ninguém mexeu no volume. Ele saiu da interface e virou valor fixo no código.
- A ordem importava: quem apertava o botão antes de pegar o fone perdia o começo da história. **Essa frustração virou a regra principal do código**: o áudio só toca com o fone já fora do gancho.
- Fotos de praças funcionavam menos que rostos. As quatro fotos viraram retratos dos narradores, e cada botão ganhou a cor de um deles.

### Etapa 3: Projeto técnico e corte do MDF (novembro)

Com a interação validada, o projeto virou desenho técnico cotado.

![Desenho técnico das vistas](img/07-desenho-tecnico.jpg)
*Vista frontal e lateral com todas as cotas. Esse desenho intermediário ainda tinha a caixa em 56 × 69 × 18 cm e o gancho na lateral. Os botões já haviam caído de 7 cm para Ø 3,5 cm, depois de confirmarmos a especificação real do botão arcade comprado.*

![Planificado do adesivo](img/08-planificado.png)
*O adesivo planificado, com todas as faces da caixa em uma só arte: topo e base, as duas laterais, a frente e o verso. Enviar planificado evita erro de escala na gráfica e garante que as cores batam entre as faces.*

![Caixa de MDF adesivada](img/09-mdf-adesivado.jpg)
*A caixa de MDF já cortada e adesivada, embalada para transporte. Nessa altura as medidas finais estavam fechadas em 44 × 70 × 28 cm.*

**Decisões desta etapa:**

- A profundidade foi corrigida de 18 para 28 cm quando medimos o espaço real do Arduino, da protoboard e da folga dos fios.
- A ideia de acender os botões foi abandonada: o modelo de botão arcade escolhido não tem LED. O retorno de que "o sistema entendeu" passou a ser o próprio áudio começando.
- O powerbank saiu do projeto. Alimentação por cabo é menos elegante, mas em um objeto que fica instalado num espaço de convivência, uma bateria que acaba é uma instalação que morre sem avisar.

### Etapa 4: Protótipo funcional (dezembro)

A eletrônica foi montada e o código escrito em sala. A célula de carga foi instalada sob o gancho, os quatro botões arcade foram parafusados na frente e o fone foi ligado à saída P2 do módulo MP3.

![Protótipo funcional em uso](img/10-prototipo-funcional.jpg)
*O protótipo funcional em teste: o fone fora do gancho, a história tocando. Os quatro botões coloridos correspondem aos quatro narradores.*

As histórias foram gravadas com pessoas idosas da família dos integrantes do grupo, com um roteiro simples: primeiro nome (podia ser fictício), se é natural do Recife, e uma história vivida na cidade. Cada gravação tem no máximo quatro minutos.

**O que aprendemos nesta etapa:** a última parte do roteiro, "conte uma história vivida no Recife", é a mais difícil para quem está sendo entrevistado. Perguntas abertas travam. Perguntas concretas ("qual era o caminho que a senhora fazia para ir ao trabalho?") destravam.

---

## 10. Problemas comuns e como resolver

| Sintoma | Causa provável | Solução |
|---|---|---|
| Nenhum áudio, nenhuma mensagem de erro | RX e TX do módulo MP3 trocados | Inverta os fios dos pinos 6 e 7 |
| "HX711 nao esta pronto" no monitor serial | DT e SCK trocados, ou fio solto na célula | Confira pinos 8 e 9 e os quatro fios da célula |
| Botão ignorado, "retire o fone do gancho primeiro" | O Arduino ligou com o fone fora do gancho | Recoloque o fone e reinicie o Arduino |
| O botão errado toca a história errada | Arquivos copiados fora de ordem no cartão | Formate o cartão e copie os MP3 um por um, em ordem |
| Primeira história toca, depois nada | O módulo não enviou o retorno de fim de faixa | Verifique o fio do TX do módulo (pino 7), que é por onde o retorno chega |
| Áudio picotado ou com chiado | Alimentação insuficiente | Use fonte externa de 5 V em vez de alimentar pela USB do computador |
| Leituras do sensor pulando sozinhas | Fio solto na célula ou alimentação instável | Refaça as soldas da célula; alimente por fonte externa |

---

## 11. Como adaptar para o seu contexto

O Praça & Prosa é feito de histórias locais, então copiá-lo sem trocar o conteúdo não faz sentido. Algumas adaptações diretas:

- **Mais ou menos histórias.** Ajuste `NUM_BUTTONS` e o vetor `buttonPins`, e nomeie os MP3 na mesma ordem. O módulo YX5300 aguenta bem mais que quatro faixas.
- **Outro gatilho no lugar do peso.** Uma chave de fim de curso (*micro switch*) sob o gancho é mais barata e mais simples de calibrar que a célula de carga. Troque a função `foneRetirado()` por um `digitalRead()`. Perdemos a tolerância a fones de pesos diferentes, mas ganhamos confiabilidade.
- **Áudio compartilhado.** Trocar o fone por um alto-falante muda o projeto: a história deixa de ser íntima e vira ambiente. Testamos as duas hipóteses e ficamos com o fone, porque o gesto de levar o fone ao ouvido é o que cria a expectativa. Mas em um espaço onde o objetivo seja reunir um grupo, o alto-falante pode ser a escolha certa.
- **Troca de histórias.** Como tudo vive no cartão microSD, atualizar o acervo é trocar os arquivos. Isso foi deliberado: o projeto precisa poder receber as histórias de quem chega.

---

## Licença e créditos

Projeto desenvolvido na disciplina **Projetos 1**, do Bacharelado em Design e do Bacharelado em Ciência da Computação da CESAR School, em 2026.
Código publicado sob a licença do repositório. As gravações pertencem às pessoas que as narraram.

**Repositório:** <https://github.com/Xertu0087/praca-em-prosa>
**Site do projeto:** <https://sites.google.com/cesar.school/projeto1-grupo1ccdgn/home>
