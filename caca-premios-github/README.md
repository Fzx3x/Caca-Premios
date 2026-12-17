# 🎰 Caça-Prêmios

Aperte o botão, gire os símbolos e tente a sorte.

![Arduino](https://img.shields.io/badge/Arduino-Uno-008000?logo=arduino&logoColor=white)
![C++](https://img.shields.io/badge/C%2B%2B-Arduino-FFA500)
![Simulação](https://img.shields.io/badge/simula%C3%A7%C3%A3o-Tinkercad-FF0000)

![Demonstração do Caça-Prêmios](media/gifs/Arduíno-funcionando.gif)

## 🎲 Sobre o projeto

O Caça-Prêmios é um brinquedo estilo caça-níquel feito com Arduino. O jogador aperta o botão **Girar** e três símbolos (estrela, diamante e sete) giram em um display LCD 16x2, com som de roleta e desaceleração gradual.

Se os três símbolos forem iguais, o jogador vence e ouve uma fanfarra. Caso contrário, perde e ouve uma melodia descendente. Em ambos os casos aparece uma mensagem motivacional aleatória, que nunca repete a anterior.

Não há entrega de prêmio físico: toda a experiência é resolvida por software, com o fluxo sorteio, resultado e mensagem motivacional exibidos no LCD. Essa decisão foi tomada porque o brinquedo é apresentado em uma feira de exposição. Os três rolos de papel higiênico na frente da estrutura são decorativos e giram à mão, sem sensor.

É um projeto em equipe (Grupo 9, código CPR-2026-001) da disciplina Projeto e Engenharia de Software, da Universidade São Judas Tadeu (USJT). Será apresentado na Expo USJT (03/12/26) e em um pitch de slides.

## ⭐ Funcionalidades

- Três símbolos (estrela, diamante e sete) girando em um LCD 16x2 I2C, desenhados com caracteres customizados.
- Giro de 2,5 segundos, com desaceleração gradual.
- Som de roleta durante o giro: o tom desce de cerca de 1200 Hz para 600 Hz conforme o giro desacelera.
- Fanfarra ascendente na vitória e três notas descendentes na derrota.
- Seis mensagens motivacionais (três de vitória e três de derrota), sem repetir a anterior da mesma categoria.
- Botão **Reiniciar**, que volta à tela inicial.
- Botões com debounce e proteção contra cliques durante o giro e durante os sons.
- Probabilidade de vitória de 3 em 27 combinações, cerca de 11,1%.
- Arquitetura com os padrões de projeto State e Strategy.

## 🔧 Hardware necessário

| Componente | Quantidade | Observação |
| --- | --- | --- |
| Arduino Uno R3 | 1 | Executa a máquina de estados |
| Display LCD 16x2 com módulo I2C | 1 | PCF8574, endereço 0x27 ou 0x3F. Contraste e resistor do backlight já ficam no módulo |
| Botão (push button) | 2 | Girar e Reiniciar |
| Buzzer **passivo** | 1 | O código usa `tone()` para tocar notas, então o buzzer ativo não serve |
| Protoboard | 1 | |
| Jumpers macho-macho e macho-fêmea | cerca de 10 | |
| Bateria de 9 V com conector | 1 | Alimentação principal na feira, ligada ao Vin. Recomenda-se um power bank 5 V via USB como reserva |
| Estrutura de suporte (papelão ou MDF) | 1 conjunto | Fixa o LCD e os rolos. Meta de pelo menos 70% de material reciclado |
| Rolos de papel higiênico | 3 | Decoração, giro manual |

### Ligações

| Peça | Pino do Arduino | Observação |
| --- | --- | --- |
| LCD (SDA) | A4 | |
| LCD (SCL) | A5 | |
| LCD (VCC e GND) | 5V e GND | |
| Botão Girar | 3 | `INPUT_PULLUP`, outro lado no GND |
| Botão Reiniciar | 2 | `INPUT_PULLUP`, outro lado no GND |
| Buzzer passivo | 6 | Outro lado no GND |
| A0 | Desconectado | Fica solto para gerar ruído no `randomSeed()` |

Se algum pino da sua montagem for diferente, altere só as constantes `PIN_*` da seção 1 do código.

### Simulação

A mesma ligação de pinos funciona na simulação do Tinkercad: [Caça-Prêmios no Tinkercad](https://www.tinkercad.com/things/1FVys00NFy2-caca-premiosv1?sharecode=TeIbOckwENHP7DTKc8SXu5gbb0eMGpvwKBYROZdpCRo).

## 💻 Instalação e como carregar o código

1. Instale a [Arduino IDE](https://www.arduino.cc/en/software).
2. Abra **Ferramentas > Gerenciar Bibliotecas** e instale a **LiquidCrystal I2C** (PCF8574). 
3. Monte o circuito conforme a tabela de ligações.
4. Abra o arquivo do projeto: [caca_premios_arduino.ino](firmware/caca_premios_arduino.ino).
5. Em **Ferramentas > Placa**, selecione **Arduino Uno** e, em **Porta**, a porta do seu Arduino.
6. Se o LCD não acender, troque o endereço I2C na linha `LiquidCrystal_I2C lcd(0x27, ...)` (seção 1 do código) para `0x3F`.
7. Clique em **Verificar** e depois em **Carregar**.

## 🃏 Como jogar

1. Ao ligar, o LCD mostra "Aperte GIRAR / para comecar!".
2. Aperte o botão **Girar** (pino 3). O LCD mostra "Girando..." e os símbolos giram por cerca de 2,5 segundos.
3. Durante o giro, os botões são ignorados.
4. Quando os símbolos param, três iguais são vitória. Qualquer outra combinação é derrota. Um som toca e uma mensagem motivacional aparece na segunda linha.
5. O resultado fica na tela até a próxima ação. Aperte **Girar** para jogar de novo ou **Reiniciar** (pino 2) para voltar à tela inicial.

## 🧩 Arquitetura

O firmware é uma máquina de estados com três estados:

```
                          Girar
          ┌────────────────────────────────────────┐
          │                                        ▼
 ┌─────────────────┐                      ┌─────────────────┐
 │ StateAguardando │                      │ StateSorteando  │
 └─────────────────┘                      └─────────────────┘
          ▲                                        │
          │ Reiniciar                              │ giro termina (2,5 s)
          │                                        ▼
          │                           ┌────────────────────────┐
          └───────────────────────────│ StateExibindoResultado │
                                      └────────────────────────┘
                                                   │  ▲
                                                   └──┘ Girar (nova jogada)

 StateAguardando: Reiniciar apenas redesenha a tela inicial.
 StateSorteando: Girar e Reiniciar são ignorados.
```

### Padrão State

Cada fase do jogo é uma classe que implementa a interface `GameState` (`enter`, `handleGirar`, `handleReiniciar`, `update` e `nome`). O `GameContext` guarda o estado atual, lê os botões e repassa os eventos ao estado ativo.

- **StateAguardando**: mostra a tela inicial e espera o botão Girar.
- **StateSorteando**: anima os símbolos, toca o tick de roleta e desacelera até sortear o resultado final.
- **StateExibindoResultado**: mostra a mensagem, toca a fanfarra ou a melodia de derrota e ignora cliques feitos durante o som.

### Padrão Strategy

A escolha da mensagem motivacional é separada do resto do jogo:

- **MessageStrategy**: interface com o método `getMessage(bool vitoria)`.
- **RandomMessageStrategy**: sorteia uma entre três mensagens da categoria (vitória ou derrota), sem repetir a anterior.

Para mudar a regra de escolha das mensagens, basta criar outra classe que implemente `MessageStrategy`, sem mexer nos estados.

## 📁 Organização do código

O código está dividido em seções numeradas, na ordem em que aparecem no arquivo:

| Seção | Conteúdo |
| --- | --- |
| 1. Configuração de hardware | Dimensões do LCD, constantes `PIN_*` e objeto `lcd` |
| 2. Caracteres customizados | Bitmaps de estrela, diamante e sete (`createChar`) e identificadores dos estados |
| 3. Funções auxiliares de tela e som | `imprimirCentralizado`, `desenharSimbolos`, `somTick`, `somVitoria`, `somDerrota` |
| 4. Botão com debounce | Classe `Botao` (`begin`, `sincronizar`, `foiPressionado`) |
| 5. Strategy | `MessageStrategy` e `RandomMessageStrategy` |
| 6. State, interface base | Classe `GameState` |
| 7. Contexto do jogo | Classe `GameContext` (troca de estado e leitura dos botões) |
| 8. Estado Aguardando | `StateAguardando` |
| 9. Estado Sorteando | `StateSorteando` |
| 10. Estado Exibindo Resultado | `StateExibindoResultado` |
| 11. Instâncias únicas | Um objeto de cada estado |
| 12. Setup e loop | Inicialização, `randomSeed()` e `jogo.atualizar()` |

## 📋 Backlog e entregas

Todos os itens previstos foram entregues. A estimativa está em pontos.

### Sprint 1: Hardware

| Item | Descrição | Prioridade | Estim. | Status |
| --- | --- | --- | --- | --- |
| PBI02 | Construir base e gabinete de suporte | Alta | 3 | Concluído |
| PBI03 | Montar circuito do display LCD 16x2 | Alta | 3 | Concluído |
| PBI04 | Instalar botões Girar e Reiniciar | Alta | 1 | Concluído |
| PBI05 | Instalar o buzzer | Média | 1 | Concluído |
| PBI06 | Configurar alimentação com bateria 9V | Alta | 2 | Concluído |
| PBI07 | Testar hardware isolado com sketches | Alta | 3 | Concluído |

### Sprint 2: Software

| Item | Descrição | Prioridade | Estim. | Status |
| --- | --- | --- | --- | --- |
| PBI08 | Implementar máquina de estados | Alta | 1 | Concluído |
| PBI09 | Iniciar sorteio pelo botão Girar | Alta | 2 | Concluído |
| PBI10 | Gerar resultado aleatório | Alta | 2 | Concluído |
| PBI11 | Animar símbolos no LCD | Alta | 3 | Concluído |
| PBI12 | Desacelerar o giro até fixar o resultado | Alta | 2 | Concluído |
| PBI13 | Exibir mensagem motivacional | Alta | 1 | Concluído |
| PBI14 | Variar mensagens sem repetição consecutiva | Média | 1 | Concluído |
| PBI15 | Emitir sinais sonoros | Média | 2 | Concluído |
| PBI16 | Reiniciar o sistema | Alta | 1 | Concluído |
| PBI17 | Testes unitários por estado | Alta | 2 | Concluído |
| PBI18 | Testes integrados hardware + software | Alta | 3 | Concluído |
| PBI19 | Ajustes finais e calibração | Média | 3 | Concluído |
| PBI20 | Simulação de uso contínuo | Média | 2 | Concluído |
| PBI21 | Documentação final e manual do usuário | Média | 3 | Concluído |
| PBI22 | Roteiro da apresentação | Média | 1 | Concluído |
| PBI23 | Material visual (slides) | Média | 3 | Concluído |
| PBI24 | Ensaio da demonstração ao vivo | Alta | 1 | Concluído |

## 🔗 Rastreabilidade requisitos × código

Requisitos conforme a documentação da Fase 2 (v4). As referências do código são as seções numeradas da tabela anterior.

| Requisito | Resumo | Onde no código | PBI |
| --- | --- | --- | --- |
| RF01 | Iniciar o sorteio pelo botão Girar | `StateAguardando::handleGirar` e `Botao::foiPressionado` (seções 4 e 8) | PBI09 |
| RF02 | Animar símbolos na linha 1 do LCD | `StateSorteando::update` e `desenharSimbolos` (seções 3 e 9) | PBI11 |
| RF03 | Resultado aleatório a cada rodada | `random()` em `StateSorteando::update` e `randomSeed()` no `setup` (seções 9 e 12) | PBI10 |
| RF04 | Desaceleração gradual até fixar o resultado | `_intervaloAtual` em `StateSorteando::update` (seção 9) | PBI12 |
| RF05 | Caracteres customizados para os símbolos | Bitmaps e `createChar` (seções 2 e 12) | PBI11 |
| RF06 | Mensagem motivacional condizente com o resultado | `StateExibindoResultado::enter` e `getMessage(vitoria)` (seções 5 e 10) | PBI13 |
| RF07 | Mensagens variadas, sem repetição consecutiva | `RandomMessageStrategy::getMessage` (seção 5) | PBI14 |
| RF08 | Sons distintos na animação e no resultado | `somTick`, `somVitoria` e `somDerrota` (seção 3) | PBI15 |
| RF09 | Manter símbolos e mensagem até o reinício | `StateExibindoResultado::update` vazio (seção 10) | PBI13 |
| RF10 | Reiniciar pelo botão dedicado | `StateExibindoResultado::handleReiniciar` (seção 10) | PBI16 |
| RNF01 | Resposta dos botões em até 200 ms | Debounce de 50 ms na classe `Botao` e `loop` sem bloqueio durante o giro (seções 4 e 9) | PBI04, PBI09, PBI16 |
| RNF02 | Interação intuitiva, sem instruções escritas | Tela inicial "Aperte GIRAR" (seção 8) | PBI09 |
| RNF03 | Distribuição uniforme no sorteio | `random(0, QTD_SIMBOLOS)` e semente por ruído de A0 (seções 9 e 12) | PBI10, PBI17 |
| RNF04 | Operar com bateria de 9 V | Hardware (ligação no Vin) | PBI06, PBI20 |
| RNF05 | Mínimo de 70% de material reciclado | Estrutura física | PBI02 |
| RNF06 | Padrões State e Strategy | Seções 5 a 10 | PBI08, PBI14 |
| RNF07 | Alimentação até 9 V, sem partes cortantes ou fios expostos | Hardware e estrutura física | PBI03, PBI06 |

## 🛠️ Solução de problemas

| Problema | O que verificar |
| --- | --- |
| LCD sem acender | Confira 5V e GND, as ligações SDA (A4) e SCL (A5) e troque o endereço entre 0x27 e 0x3F. Se o texto estiver invisível, ajuste o contraste no módulo I2C. |
| Buzzer sem melodia ou só com um tom fixo | O buzzer precisa ser **passivo**. O ativo emite sempre o mesmo som e não toca notas. Confira também o pino 6 e o outro terminal no GND. |
| Botão sem resposta | Girar fica no pino 3 e Reiniciar no pino 2. Um lado do botão vai no pino e o outro no GND, pois o código usa `INPUT_PULLUP`. Durante o giro, os botões são ignorados de propósito. |
| Resultados repetidos | Deixe o pino A0 desconectado, pois o ruído dele alimenta o `randomSeed()`. As mensagens nunca repetem a anterior, mas os símbolos podem repetir por acaso. |
| Brinquedo desliga na feira | A bateria de 9 V tem autonomia limitada. Leve um power bank 5 V ou o cabo USB como reserva. |

## 👥 Equipe e contexto acadêmico

- **Grupo:** 9 (código do projeto CPR-2026-001)
- **Disciplina:** Projeto e Engenharia de Software
- **Instituição:** Universidade São Judas Tadeu (USJT)
- **Metodologia:** híbrida, com PMI na documentação e abertura formal e Scrum na execução em sprints
- **Orientador:** Prof. Nelson Aguiar
- **Apresentação:** Expo USJT (03/12/2026) e pitch de slides

| Integrante | Papel |
| --- | --- |
| Guilherme Segatto de Souza Silva | Scrum Master e gerente do projeto |
| Anna Clara da Silva | Product Owner |
| Amanda Araújo de Almeida | Desenvolvedora |
| Arthur Soares Teixeira | Desenvolvedor |
| Felipe Alves Felix Santos | Desenvolvedor |
| João Pedro Melo de Souza | Desenvolvedor |
| Matheus Menegazzi Garofalo | Desenvolvedor |
| Vinicius Brandão Ambrósio | Desenvolvedor |
