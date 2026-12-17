/*
  ============================================================================
  CAÇA-PRÊMIOS (Sorteio Eletrônico) - Firmware Arduino  [versão ARDUINO FÍSICO]
  ============================================================================
  Grupo 9 - Projeto e Engenharia de Software - USJT
  Baseado no TAP v2.0 (RF01-RF10, RNF01-RNF07) e nas Histórias de Usuário
  US01-US08.

  Padrões de Projeto (RNF06):
    - STATE:    StateAguardando, StateSorteando, StateExibindoResultado
    - STRATEGY: RandomMessageStrategy (mensagens motivacionais)

  Novidades:
    - Pinos iguais aos da simulação no Tinkercad (ver abaixo)
    - Biblioteca do LCD: LiquidCrystal I2C (PCF8574), instalar pelo Gerenciador de Bibliotecas
    - Som de roleta (tom desce conforme desacelera), fanfarra de vitória
      e melodia descendente de derrota

  Hardware (conforme a montagem):
    LCD 16x2 I2C (PCF8574, endereço 0x27 ou 0x3F): SDA -> A4, SCL -> A5
    Botão "Girar"     -> pino 3 (INPUT_PULLUP, outro lado no GND)
    Botão "Reiniciar" -> pino 2 (INPUT_PULLUP, outro lado no GND)
    Buzzer PASSIVO     -> pino 6, outro lado no GND
    A0 desconectado   -> ruído para randomSeed()

  Se algum pino da sua montagem for diferente, altere só as constantes
  PIN_* da seção 1.
  ============================================================================
*/

#include <LiquidCrystal_I2C.h>

// ----------------------------------------------------------------------------
// 1. CONFIGURAÇÃO DE HARDWARE
// ----------------------------------------------------------------------------
const uint8_t LCD_COLUNAS = 16;
const uint8_t LCD_LINHAS  = 2;

const uint8_t PIN_BOTAO_GIRAR     = 3;
const uint8_t PIN_BOTAO_REINICIAR = 2;
const uint8_t PIN_BUZZER          = 6;
const uint8_t PIN_RUIDO_ANALOGICO = A0;

const uint8_t COL_SIMBOLOS = 5;   // "* * *" centralizado na linha 0

LiquidCrystal_I2C lcd(0x27, LCD_COLUNAS, LCD_LINHAS); // se não acender, tente 0x3F

// ----------------------------------------------------------------------------
// 2. CARACTERES CUSTOMIZADOS (RF05)
// ----------------------------------------------------------------------------
const uint8_t SYM_ESTRELA  = 0;
const uint8_t SYM_DIAMANTE = 1;
const uint8_t SYM_SETE     = 2;
const uint8_t QTD_SIMBOLOS = 3;

uint8_t bitmapEstrela[8]  = {0x00,0x04,0x0E,0x1F,0x0E,0x15,0x04,0x00};
uint8_t bitmapDiamante[8] = {0x00,0x04,0x0E,0x1F,0x0E,0x04,0x00,0x00};
uint8_t bitmapSete[8]     = {0x1F,0x02,0x04,0x04,0x08,0x08,0x08,0x00};

// Identificadores dos estados
const uint8_t ESTADO_AGUARDANDO = 0;
const uint8_t ESTADO_SORTEANDO  = 1;
const uint8_t ESTADO_RESULTADO  = 2;

// ----------------------------------------------------------------------------
// 3. FUNÇÕES AUXILIARES DE TELA E SOM
// ----------------------------------------------------------------------------
void imprimirCentralizado(uint8_t linha, const char* texto) {
  lcd.setCursor(0, linha);
  lcd.print("                "); // 16 espaços
  uint8_t tam = strlen(texto);
  uint8_t col = (tam >= LCD_COLUNAS) ? 0 : (LCD_COLUNAS - tam) / 2;
  lcd.setCursor(col, linha);
  lcd.print(texto);
}

void desenharSimbolos(const uint8_t* s) {
  lcd.setCursor(COL_SIMBOLOS, 0);
  lcd.write(s[0]);
  lcd.print(' ');
  lcd.write(s[1]);
  lcd.print(' ');
  lcd.write(s[2]);
}

// Tick da roleta: tom desce de ~1200 Hz até ~600 Hz conforme desacelera
void somTick(unsigned long decorrido, unsigned long duracao) {
  unsigned int freq = 1200 - (decorrido * 600UL) / duracao;
  tone(PIN_BUZZER, freq, 20);
}

// Vitória: fanfarra ascendente (Do - Mi - Sol - Do agudo)
void somVitoria() {
  int notas[]  = {523, 659, 784, 1047};
  int tempos[] = {120, 120, 120, 400};
  for (uint8_t i = 0; i < 4; i++) {
    tone(PIN_BUZZER, notas[i], tempos[i]);
    delay(tempos[i] + 30);
  }
  noTone(PIN_BUZZER);
}

// Derrota: três notas descendentes
void somDerrota() {
  int notas[]  = {392, 330, 262};
  int tempos[] = {220, 220, 450};
  for (uint8_t i = 0; i < 3; i++) {
    tone(PIN_BUZZER, notas[i], tempos[i]);
    delay(tempos[i] + 40);
  }
  noTone(PIN_BUZZER);
}

// ----------------------------------------------------------------------------
// 4. BOTÃO COM DEBOUNCE (RNF01)
// ----------------------------------------------------------------------------
class Botao {
  public:
    void begin(uint8_t pino) {
      _pino = pino;
      pinMode(_pino, INPUT_PULLUP);
      // Se já estiver pressionado no boot, não conta como clique novo
      _estadoAnterior = (digitalRead(_pino) == LOW);
    }

    // Descarta qualquer pressão ocorrida durante um som bloqueante (delay)
    void sincronizar() {
      _estadoAnterior = (digitalRead(_pino) == LOW);
      _ultimoDebounce = millis();
    }

    // true apenas na borda de descida (clique novo), com debounce
    bool foiPressionado() {
      bool leituraAtual = (digitalRead(_pino) == LOW);
      bool clique = false;
      if (leituraAtual && !_estadoAnterior && (millis() - _ultimoDebounce > 50)) {
        clique = true;
        _ultimoDebounce = millis();
      }
      _estadoAnterior = leituraAtual;
      return clique;
    }

  private:
    uint8_t _pino = 0;
    bool _estadoAnterior = false;
    unsigned long _ultimoDebounce = 0;
};

Botao botaoGirar;
Botao botaoReiniciar;

// ----------------------------------------------------------------------------
// 5. STRATEGY - mensagens motivacionais (US05, US06, RF06, RF07)
// ----------------------------------------------------------------------------
class MessageStrategy {
  public:
    virtual const char* getMessage(bool vitoria) = 0;
};

class RandomMessageStrategy : public MessageStrategy {
  public:
    const char* getMessage(bool vitoria) {
      const char** lista = vitoria ? _mensagensVitoria : _mensagensDerrota;
      uint8_t* ultimoIndice = vitoria ? &_ultimoIndiceVitoria : &_ultimoIndiceDerrota;

      uint8_t novoIndice;
      do {
        novoIndice = random(0, 3);
      } while (novoIndice == *ultimoIndice); // US06-b: não repete 2x seguidas

      *ultimoIndice = novoIndice;
      return lista[novoIndice];
    }

  private:
    const char* _mensagensVitoria[3] = {
      "Voce ganhou!", "Show de bola!", "Sorte grande!"
    };
    const char* _mensagensDerrota[3] = {
      "Tente outra vez!", "Quase conseguiu!", "Foi por pouco!"
    };
    uint8_t _ultimoIndiceVitoria = 255;
    uint8_t _ultimoIndiceDerrota = 255;
};

RandomMessageStrategy estrategiaMensagens;

// ----------------------------------------------------------------------------
// 6. STATE - interface base
// ----------------------------------------------------------------------------
class GameState {
  public:
    virtual void enter() = 0;
    virtual void handleGirar() = 0;
    virtual void handleReiniciar() = 0;
    virtual void update() = 0;
    virtual const char* nome() = 0;
};

// ----------------------------------------------------------------------------
// 7. CONTEXTO DO JOGO
// ----------------------------------------------------------------------------
class GameContext {
  public:
    MessageStrategy* estrategiaMensagem = nullptr;
    GameState* estados[3] = {nullptr, nullptr, nullptr};

    uint8_t simbolosSorteados[3] = {0, 0, 0};
    unsigned long marcaTempo = 0;

    void begin() {
      botaoGirar.begin(PIN_BOTAO_GIRAR);
      botaoReiniciar.begin(PIN_BOTAO_REINICIAR);
      pinMode(PIN_BUZZER, OUTPUT);
    }

    // Troca de estado por identificador (ESTADO_AGUARDANDO, etc.)
    void irPara(uint8_t id) {
      _estadoAtual = estados[id];
      _estadoAtual->enter();
    }

    void atualizar() {
      // Lê os dois botões ANTES de agir
      bool girar     = botaoGirar.foiPressionado();
      bool reiniciar = botaoReiniciar.foiPressionado();

      GameState* estadoDoClique = _estadoAtual;
      if (girar) {
        estadoDoClique->handleGirar();
      }
      if (reiniciar && _estadoAtual == estadoDoClique) {
        _estadoAtual->handleReiniciar();
      }

      _estadoAtual->update();
    }

    const char* nomeEstadoAtual() { return _estadoAtual->nome(); }

  private:
    GameState* _estadoAtual = nullptr;
};

GameContext jogo;

// ----------------------------------------------------------------------------
// 8. ESTADO: AGUARDANDO
// ----------------------------------------------------------------------------
class StateAguardando : public GameState {
  public:
    void enter() {
      noTone(PIN_BUZZER);
      lcd.clear();
      imprimirCentralizado(0, "Aperte GIRAR");
      imprimirCentralizado(1, "para comecar!");
    }

    void handleGirar() {
      jogo.irPara(ESTADO_SORTEANDO); // RF01
    }

    void handleReiniciar() {
      enter(); // US07-b: só redesenha a tela inicial
    }

    void update() {}

    const char* nome() { return "Aguardando"; }
};

// ----------------------------------------------------------------------------
// 9. ESTADO: SORTEANDO (RF02-RF04, RF08, US01-b, US02, US08)
// ----------------------------------------------------------------------------
class StateSorteando : public GameState {
  public:
    void enter() {
      lcd.clear();
      imprimirCentralizado(1, "Girando...");

      jogo.marcaTempo = millis();
      _ultimoTick = 0;
      _duracaoTotal = 2500; // entre 2 e 4 s (US02-c)
      _intervaloAtual = 60;
    }

    void handleGirar() {}      // US01-b: ignorado durante o giro
    void handleReiniciar() {}  // ignorado durante o giro (US07-b)

    void update() {
      unsigned long decorrido = millis() - jogo.marcaTempo;

      if (decorrido >= _duracaoTotal) {
        // RF03/US08-a: resultado final sorteado
        for (uint8_t i = 0; i < 3; i++) {
          jogo.simbolosSorteados[i] = random(0, QTD_SIMBOLOS);
        }
        desenharSimbolos(jogo.simbolosSorteados); // RF04
        jogo.irPara(ESTADO_RESULTADO);
        return;
      }

      // RF04: desaceleração gradual
      _intervaloAtual = 60 + (decorrido * 200UL) / _duracaoTotal;

      if (millis() - _ultimoTick >= _intervaloAtual) {
        _ultimoTick = millis();

        uint8_t temp[3];
        for (uint8_t i = 0; i < 3; i++) temp[i] = random(0, QTD_SIMBOLOS);
        desenharSimbolos(temp);          // RF02: animação

        somTick(decorrido, _duracaoTotal); // RF08: tick de roleta
      }
    }

    const char* nome() { return "Sorteando"; }

  private:
    unsigned long _ultimoTick = 0;
    unsigned long _duracaoTotal = 2500;
    unsigned int  _intervaloAtual = 60;
};

// ----------------------------------------------------------------------------
// 10. ESTADO: EXIBINDO RESULTADO (RF06, RF07, RF09, US04, US05)
// ----------------------------------------------------------------------------
class StateExibindoResultado : public GameState {
  public:
    void enter() {
      bool vitoria = (jogo.simbolosSorteados[0] == jogo.simbolosSorteados[1] &&
                      jogo.simbolosSorteados[1] == jogo.simbolosSorteados[2]);

      // RF06/RF07: mensagem aparece antes do som
      imprimirCentralizado(1, jogo.estrategiaMensagem->getMessage(vitoria));

      // RF08: som distinto para vitória e derrota
      if (vitoria) somVitoria();
      else         somDerrota();

      // Ignora cliques feitos enquanto o som tocava
      botaoGirar.sincronizar();
      botaoReiniciar.sincronizar();
    }

    void handleGirar() {
      jogo.irPara(ESTADO_SORTEANDO);   // nova jogada direta
    }

    void handleReiniciar() {
      jogo.irPara(ESTADO_AGUARDANDO);  // RF10
    }

    void update() {}

    const char* nome() { return "ExibindoResultado"; }
};

// ----------------------------------------------------------------------------
// 11. INSTÂNCIAS ÚNICAS DOS ESTADOS
// ----------------------------------------------------------------------------
StateAguardando        estadoAguardando;
StateSorteando         estadoSorteando;
StateExibindoResultado estadoExibindoResultado;

// ----------------------------------------------------------------------------
// 12. SETUP / LOOP
// ----------------------------------------------------------------------------
void setup() {
  lcd.init();
  lcd.backlight();

  lcd.createChar(SYM_ESTRELA,  bitmapEstrela);
  lcd.createChar(SYM_DIAMANTE, bitmapDiamante);
  lcd.createChar(SYM_SETE,     bitmapSete);

  // Liga o contexto aos estados e à estratégia
  jogo.estados[ESTADO_AGUARDANDO] = &estadoAguardando;
  jogo.estados[ESTADO_SORTEANDO]  = &estadoSorteando;
  jogo.estados[ESTADO_RESULTADO]  = &estadoExibindoResultado;
  jogo.estrategiaMensagem         = &estrategiaMensagens;

  jogo.begin();

  // RF03/US08-a: semente variada (leituras do pino flutuante + micros)
  unsigned long semente = 0;
  for (uint8_t i = 0; i < 16; i++) {
    semente = (semente << 1) ^ analogRead(PIN_RUIDO_ANALOGICO);
    delay(2);
  }
  randomSeed(semente ^ micros());

  jogo.irPara(ESTADO_AGUARDANDO); // estado inicial
}

void loop() {
  jogo.atualizar();
}
