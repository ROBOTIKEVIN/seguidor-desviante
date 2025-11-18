// =======================
// PINOS DO ROBO
// =======================
#define in1 9     // Motor Esquerdo
#define in2 8     // Motor Esquerdo
#define in3 7     // Motor Direito
#define in4 6     // Motor Direito

#define L_S A0    // Sensor Linha Esquerdo
#define R_S A1    // Sensor Linha Direito

#define echo A2   // Ultrassom Echo
#define trigger A3// Ultrassom Trigger

#define servo A5  // Servo Motor

#include <Servo.h>
Servo myservo;

// =======================
// VARIÁVEIS DE CALIBRAGEM (AJUSTE FINO)
// =======================
const int TEMPO_GIRO_90 = 750;       // Giro padrão para desviar (aprox 90 graus)

// AUMENTADO: Faz ele virar MUITO para a linha na volta (quase perpendicular)
const int TEMPO_GIRO_RETORNO = 950;  

const int TEMPO_ALINHAMENTO = 300;   // Giro final para se ajeitar na pista
const int TEMPO_AVANCO_LATERAL = 650;
const int TEMPO_AVANCO_FRENTE = 700;

// =======================
// VARIÁVEIS GLOBAIS
// =======================
int distance_L, distance_F, distance_R;
int lastDirection = 0; // 0 = Esq, 1 = Dir

void setup() {
  Serial.begin(9600);
  pinMode(R_S, INPUT);
  pinMode(L_S, INPUT);
  pinMode(echo, INPUT);
  pinMode(trigger, OUTPUT);
  pinMode(in1, OUTPUT);
  pinMode(in2, OUTPUT);
  pinMode(in3, OUTPUT);
  pinMode(in4, OUTPUT);
  myservo.attach(servo);
  myservo.write(90); 
  delay(500);
}

int getDistance() {
  digitalWrite(trigger, LOW);
  delayMicroseconds(2);
  digitalWrite(trigger, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigger, LOW);
  long duration = pulseIn(echo, HIGH, 30000); 
  if (duration == 0) return 999;
  return duration * 0.034 / 2;
}

// =======================
// LOOP PRINCIPAL
// =======================
void loop() {
  distance_F = getDistance();

  // Detecta obstáculo
  if (distance_F > 2 && distance_F < 15) { 
    desviarObstaculo();
    return; 
  }

  int R = digitalRead(R_S);
  int L = digitalRead(L_S);

  // Seguidor de Linha com Memória
  if (L == 0 && R == 0) { 
    forword(); 
  }
  else if (L == 0 && R == 1) {
    turnRightBoost();
    lastDirection = 1;
  }
  else if (L == 1 && R == 0) {
    turnLeftBoost();
    lastDirection = 0;
  }
  else if (L == 1 && R == 1) {
    if (lastDirection == 1) turnRightBoost();
    else turnLeftBoost();
  }
  delay(10);
}

// =======================
// DESVIO DE OBSTÁCULO OTIMIZADO
// =======================
void desviarObstaculo() {
  Stop();
  delay(300);

  // 1. Escanear
  myservo.write(170); delay(400);
  distance_L = getDistance();
  myservo.write(10);  delay(400);
  distance_R = getDistance();
  myservo.write(90);  delay(300);

  int ladoDoDesvio = 0; 

  // 2. Executar manobra
  if (distance_L > distance_R) {
    // --- DESVIA PELA ESQUERDA ---
    ladoDoDesvio = 1;

    turnLeftBoost(); delay(TEMPO_GIRO_90);      // Sai
    forword();       delay(TEMPO_AVANCO_LATERAL);
    turnRightBoost(); delay(TEMPO_GIRO_90);     // Fica paralelo
    forword();       delay(TEMPO_AVANCO_FRENTE);
    
    // RETORNO AGRESSIVO: Vira forte para a direita (sentido linha)
    turnRightBoost(); delay(TEMPO_GIRO_RETORNO); 
    
  } else {
    // --- DESVIA PELA DIREITA ---
    ladoDoDesvio = 2;

    turnRightBoost(); delay(TEMPO_GIRO_90);     // Sai
    forword();        delay(TEMPO_AVANCO_LATERAL);
    turnLeftBoost();  delay(TEMPO_GIRO_90);     // Fica paralelo
    forword();        delay(TEMPO_AVANCO_FRENTE);
    
    // RETORNO AGRESSIVO: Vira forte para a esquerda (sentido linha)
    turnLeftBoost();  delay(TEMPO_GIRO_RETORNO);
  }

  // 3. Caçar a Linha
  Stop(); delay(100);
  
  // Avança até encontrar preto (altere == 0 para == 1 se seu sensor for invertido)
  while (digitalRead(R_S) == 0 && digitalRead(L_S) == 0) {
    forword();
    delay(5); 
  }

  // 4. Encontrou! Alinhar na pista
  Stop();
  delay(200); 

  if (ladoDoDesvio == 1) {
    // Se veio da esquerda e virou muito pra direita pra achar a linha,
    // agora vira um pouco pra esquerda pra ficar reto.
    turnLeftBoost(); 
    delay(TEMPO_ALINHAMENTO); 
  } else {
    turnRightBoost(); 
    delay(TEMPO_ALINHAMENTO);
  }

  Stop();
  delay(100);
  // Volta ao loop principal
}

// =======================
// MOVIMENTOS
// =======================
void turnRightBoost() {
  digitalWrite(in1, LOW); digitalWrite(in2, HIGH);
  digitalWrite(in3, LOW); digitalWrite(in4, LOW);
}

void turnLeftBoost() {
  digitalWrite(in1, LOW); digitalWrite(in2, LOW);
  digitalWrite(in3, HIGH); digitalWrite(in4, LOW);
}

void forword() {
  digitalWrite(in1, LOW); digitalWrite(in2, HIGH);
  digitalWrite(in3, HIGH); digitalWrite(in4, LOW);
}

void Stop() {
  digitalWrite(in1, LOW); digitalWrite(in2, LOW);
  digitalWrite(in3, LOW); digitalWrite(in4, LOW);
}