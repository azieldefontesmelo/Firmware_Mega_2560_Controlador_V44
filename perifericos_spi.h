#include <SPI.h>
#include <string.h>

// ==================================================
// ADS1240 - DOIS ADCs NO MESMO BARRAMENTO SPI
// Microcontrolador: ATmega2560
// ==================================================
/*
AIN0 - AINCOM	0x08
AIN1 - AINCOM	0x18
AIN2 - AINCOM	0x28
AIN3 - AINCOM	0x38
*/


// Comandos ADS1240
#define CMD_RDATA 0x01
#define CMD_WREG 0x50
#define CMD_RREG 0x10
#define CMD_RESET 0xFE

// Registradores
#define REG_SETUP 0x00
#define REG_MUX 0x01
#define REG_ACR 0x02

// Variáveis para dizer se o ADC está bem
bool adc1Ativo = false;
bool adc2Ativo = false;

// Parâmetros
const float VREF = 5.0;
const float PGA = 1.0;

// SPI Mode 1
SPISettings adsSPI(125000, MSBFIRST, SPI_MODE1);

// SPI exclusivo dos MCP41010
SPISettings mcpSPI(125000, MSBFIRST, SPI_MODE0);

// ==================================================
// CONTROLE DOS DOIS ADCs
// ==================================================

// ADC 1
#define CS1_LOW() (PORTA &= ~(1 << PA7))
#define CS1_HIGH() (PORTA |= (1 << PA7))
#define DRDY1() (!(PING & (1 << PG2)))

// ADC 2
#define CS2_LOW() (PORTC &= ~(1 << PC1))
#define CS2_HIGH() (PORTC |= (1 << PC1))
#define DRDY2() (!(PINC & (1 << PC2)))

// POTDIG PMT
#define CSPMT_LOW() (PORTG &= ~(1 << PG1))
#define CSPMT_HIGH() (PORTG |= (1 << PG1))

// POTDIG CURRENT
#define CSI_LOW() (PORTC &= ~(1 << PC0))
#define CSI_HIGH() (PORTC |= (1 << PC0))

// MCP41010
#define MCP41010_WRITE 0x11
#define MCP41010_SHUTDOWN   0x21

//#define MCP41010_desligado 0
#define MCP41010_desligado MCP41010_SHUTDOWN
#define MCP41010_ligado 174

// ==================================================
// CONTROLE DO POTI
// ==================================================

bool potIAtivo = false;
unsigned long tempoLigamentoPotI = 0;
const unsigned long DURACAO_POTI = 3000;

// Buffer para comando Serial
char bufferSerial[7];
byte indiceSerial = 0;

// ==================================================
// ESCREVER NO POTDIG DA PMT - MCP41010
// ==================================================

void configurarPotPMT(byte valor) {

  SPI.beginTransaction(mcpSPI);

  CSPMT_LOW();

  if (valor == MCP41010_SHUTDOWN) {
    SPI.transfer(MCP41010_SHUTDOWN);
    SPI.transfer(0x00);
  }
  else {
    SPI.transfer(MCP41010_WRITE);
    SPI.transfer(valor);
  }

  CSPMT_HIGH();

  SPI.endTransaction();
}

// ==================================================
// ESCREVER NO POTDIG DA CORRENTE
// ==================================================

void configurarPotI(byte valor) {

  SPI.beginTransaction(mcpSPI);

  CSI_LOW();

  if (valor == MCP41010_SHUTDOWN) {
    SPI.transfer(MCP41010_SHUTDOWN);
    SPI.transfer(0x00);
  }
  else {
    SPI.transfer(MCP41010_WRITE);
    SPI.transfer(valor);
  }

  CSI_HIGH();

  SPI.endTransaction();
}

// ==================================================
// CONFIGURACAO DOS PINOS
// ==================================================

void configurarPinos() {

  // ADC 1
  DDRG &= ~(1 << PG2);  // DRDY1 entrada
  DDRA |= (1 << PA7);   // CS1 saída
  CS1_HIGH();

  // ADC 2
  DDRC &= ~(1 << PC2);  // DRDY2 entrada
  DDRC |= (1 << PC1);   // CS2 saída
  CS2_HIGH();

  // PMT
  DDRG |= (1 << PG1);   // CS PMT saída
  CSPMT_HIGH();

  // Corrente
  DDRC |= (1 << PC0);   // CS corrente saída
  CSI_HIGH();

  // SS hardware do SPI
  DDRB |= (1 << PB0);
  PORTB |= (1 << PB0);
}

// ==================================================
// SELECIONAR ADC
// ==================================================

void selecionarADC(byte adc) {

  SPI.beginTransaction(adsSPI);

  if (adc == 1) {
    CS1_LOW();
  } else {
    CS2_LOW();
  }
}

// ==================================================
// LIBERAR ADC
// ==================================================

void liberarADC(byte adc) {

  if (adc == 1) {
    CS1_HIGH();
  } else {
    CS2_HIGH();
  }

  SPI.endTransaction();
}

// ==================================================
// ENVIAR COMANDO
// ==================================================

void enviarComando(byte adc, byte comando) {

  selecionarADC(adc);

  SPI.transfer(comando);

  liberarADC(adc);

  delayMicroseconds(20);
}

// ==================================================
// ESCREVER REGISTRADOR
// ==================================================

void escreverRegistrador(byte adc,
                         byte endereco,
                         byte valor) {

  selecionarADC(adc);

  SPI.transfer(CMD_WREG | (endereco & 0x0F));
  SPI.transfer(0x00);
  SPI.transfer(valor);

  liberarADC(adc);

  delayMicroseconds(20);
}

// ==================================================
// LER REGISTRADOR
// ==================================================

byte lerRegistrador(byte adc, byte endereco) {

  selecionarADC(adc);

  SPI.transfer(CMD_RREG | (endereco & 0x0F));
  SPI.transfer(0x00);

  delayMicroseconds(20);

  byte valor = SPI.transfer(0xFF);

  liberarADC(adc);

  return valor;
}

// ==================================================
// INICIALIZAR UM ADS1240
// ==================================================

void inicializarADC(byte adc) {

  // Reset
  enviarComando(adc, CMD_RESET);

  delay(100);

  // SETUP
  escreverRegistrador(adc, REG_SETUP, 0x00);

  // Configurar entrada MUX
  if (adc == 1) {
    // ADC 1: AIN0 positivo / AINCOM negativo
    escreverRegistrador(adc, REG_MUX, 0x08);
  }
  else {
    // ADC 2: AIN3 positivo / AINCOM negativo
    escreverRegistrador(adc, REG_MUX, 0x38);
  }

  // ACR
  escreverRegistrador(adc, REG_ACR, 0x00);

  delay(100);
}

// ==================================================
// AGUARDAR DRDY DE UM ADC
// ==================================================

bool aguardarDRDY(byte adc, unsigned long timeoutMs) {

  unsigned long inicio = millis();

  while (true) {

    bool pronto;

    if (adc == 1) {
      pronto = DRDY1();
    } else {
      pronto = DRDY2();
    }

    if (pronto) {
      return true;
    }

    if (millis() - inicio >= timeoutMs) {
      return false;
    }
  }
}

// ==================================================
// LER CONVERSAO DE 24 BITS
// ==================================================

long lerADC(byte adc, byte canal) {

  byte b0, b1, b2;

  // Verificar se o canal é válido
  if (canal > 3 || (adc != 1 && adc != 2)) {
    return 0;
  }

  // Converter canal analógico para valor do MUX
  byte mux = (canal << 4) | 0x08;

  // Configurar canal do ADC
  escreverRegistrador(adc, REG_MUX, mux);

  // Aguardar conversão do novo canal
  if (!aguardarDRDY(adc, 1000)) {
    return 0;
  }

  selecionarADC(adc);

  SPI.transfer(CMD_RDATA);

  delayMicroseconds(20);

  b0 = SPI.transfer(0xFF);
  b1 = SPI.transfer(0xFF);
  b2 = SPI.transfer(0xFF);

  liberarADC(adc);

  unsigned long valor24 =
    ((unsigned long)b0 << 16) |
    ((unsigned long)b1 << 8) |
    (unsigned long)b2;

  // Complemento de dois
  long resultado;

  if (valor24 & 0x800000UL) {
    resultado = (long)(valor24 | 0xFF000000UL);
  } else {
    resultado = (long)valor24;
  }

  return resultado;
}

// ==================================================
// CONVERTER PARA TENSAO
// ==================================================

float converterTensao(long leitura) {

  return ((float)leitura * VREF) / (8388608.0 * PGA);
}

// ==================================================
// VERIFICAR CONFIGURACAO
// ==================================================

bool verificarADC(byte adc) {

  byte mux = lerRegistrador(adc, REG_MUX);

  if (adc == 1) {
    return (mux == 0x08);
  }
  else {
    return (mux == 0x38);
  }
}

// ==================================================
// RECEBER COMANDO START& PELA SERIAL
// ==================================================

void verificarSerial() {

  while (Serial.available() > 0) {

    char caractere = Serial.read();

    if (indiceSerial < sizeof(bufferSerial) - 1) {

      bufferSerial[indiceSerial++] = caractere;
    }
    else {

      // Buffer cheio: reiniciar
      indiceSerial = 0;
    }

    // O caractere '&' termina o comando
    if (caractere == '&') {

      bufferSerial[indiceSerial] = '\0';

      if (strcmp(bufferSerial, "start&") == 0) {

        if (!potIAtivo) {

          configurarPotI(MCP41010_ligado);

          potIAtivo = true;
          tempoLigamentoPotI = millis();

          Serial.println("POTI LIGADO - 3 segundos");
        }
        else {

          Serial.println("POTI JA ESTA ATIVO");
        }
      }

      // Reiniciar buffer
      indiceSerial = 0;
    }
  }
}

// ==================================================
// DESLIGAR POTI APOS 3 SEGUNDOS
// ==================================================

void controlarPotI() {

  if (potIAtivo &&
      millis() - tempoLigamentoPotI >= DURACAO_POTI) {

    configurarPotI(MCP41010_desligado);

    potIAtivo = false;

    Serial.println("POTI DESLIGADO");
  }
}
