#include <SPI.h>
#include <MFRC522.h>

// =====================================================
// RFID RC522
// =====================================================
#define SS_PIN 5
#define RST_PIN 22

MFRC522 rfid(SS_PIN, RST_PIN);

// =====================================================
// PINOS
// =====================================================
const int pinoLDR = 35;
const int pinoGas = 34;
const int pinoFogo = 33;

const int pinoPIR = 27;

const int releLampada = 26; // Canal 2 do relé
const int rele = 21;        // Canal 1 do relé (fechadura)

const int buzzer = 25;

// =====================================================
// LIMITES
// =====================================================
//int limiteEscuro = 50;
int limiteGas = 800;

// =====================================================
// RFID
// =====================================================
String cartaoPermitido = "23B79E0F";

// =====================================================
// CONTROLE DA LÂMPADA
// =====================================================
unsigned long ultimoMovimento = 0;
const unsigned long tempoLampada = 30000; // 30 segundos

// =====================================================

void setup() {

  Serial.begin(115200);

  delay(2000);

  // SPI RFID
  SPI.begin(18, 19, 23, 5);

  rfid.PCD_Init();

  // Pinos
  pinMode(pinoLDR, INPUT);

  pinMode(pinoPIR, INPUT);

  pinMode(pinoFogo, INPUT);

  pinMode(releLampada, OUTPUT);

  pinMode(rele, OUTPUT);

  pinMode(buzzer, OUTPUT);

  // Relés desligados (ativo em LOW)
  digitalWrite(releLampada, HIGH);

  digitalWrite(rele, HIGH);

  noTone(buzzer);

  Serial.println("==================================");
  Serial.println(" SISTEMA INICIADO ");
  Serial.println("==================================");
}

void loop() {

  // =====================================================
  // LEITURA DOS SENSORES
  // =====================================================
  int valorLDR = digitalRead(pinoLDR);

  int valorGas = analogRead(pinoGas);

  int valorFogo = digitalRead(pinoFogo);

  int movimento = digitalRead(pinoPIR);

  // =====================================================
  // ESCURIDÃO
  // =====================================================
  bool escuro = (valorLDR == HIGH);

  // =====================================================
  // CONTROLE DA LÂMPADA
  // =====================================================
if (escuro && movimento) {
    digitalWrite(releLampada, LOW);
    delay(5000);
} else {
    digitalWrite(releLampada, HIGH);
}

  // =====================================================
  // GÁS
  // =====================================================
  bool gasDetectado = valorGas > limiteGas;

  // =====================================================
  // FOGO
  // =====================================================
  bool fogoDetectado = valorFogo == LOW;

  // =====================================================
  // BUZZER
  // =====================================================
  if (gasDetectado || fogoDetectado) {

    tone(buzzer, 1000);

  } else {

    noTone(buzzer);
  }

  // =====================================================
  // ALERTAS
  // =====================================================
  if (gasDetectado) {

    Serial.println("!!! GAS DETECTADO !!!");
  }

  if (fogoDetectado) {

    Serial.println("!!! FOGO DETECTADO !!!");
  }

  // =====================================================
  // MONITOR SERIAL
  // =====================================================
  Serial.print("LDR: ");
  Serial.print(valorLDR);

  Serial.print(" | Movimento: ");
  Serial.print(movimento);

  Serial.print(" | Gas: ");
  Serial.print(valorGas);

  Serial.print(" | Fogo: ");
  Serial.println(valorFogo);

  // =====================================================
  // RFID
  // =====================================================
  if (rfid.PICC_IsNewCardPresent() &&
      rfid.PICC_ReadCardSerial()) {

    String uid = "";

    for (byte i = 0; i < rfid.uid.size; i++) {

      if (rfid.uid.uidByte[i] < 0x10) {

        uid += "0";
      }

      uid += String(rfid.uid.uidByte[i], HEX);
    }

    uid.toUpperCase();

    Serial.print("UID LIDO: ");
    Serial.println(uid);

    // =====================================================
    // ACESSO LIBERADO
    // =====================================================
    if (uid == cartaoPermitido) {

      Serial.println("ACESSO LIBERADO");

      rfid.PICC_HaltA();
      rfid.PCD_StopCrypto1();

      // Abre fechadura
      digitalWrite(releLampada, LOW);
      tone(buzzer, 3000);
      delay(500);
      noTone(buzzer);
      delay(500);
      digitalWrite(rele, LOW);
      delay(7000);
      

      // Fecha fechadura
      digitalWrite(rele, HIGH);

      noTone(buzzer);
      rfid.PCD_Reset();
      delay(100);
      rfid.PCD_Init();

      // Reinicia RC522
      rfid.PCD_Init();

      delay(300);

    } else {

      Serial.println("ACESSO NEGADO");

      tone(buzzer, 128);

      delay(500);

      noTone(buzzer);

      rfid.PICC_HaltA();
      rfid.PCD_StopCrypto1();
    }
  }

  delay(200);
}