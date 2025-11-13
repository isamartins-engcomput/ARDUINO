/* MONITOR DE PONTE DE WHEATSTONE
Unidade Curricular: Circuitos Elétricos
Professor: Ricardo de Moura Araújo 
Estudante: Isadora Martins
 
Objetivo: Acender LEDs com base na direção e magnitude
da corrente no resistor R5 de uma ponte de Wheatstone.

Lógica:
- LED Vermelho: Corrente R5 (Direita -> Esquerda) 
- LED Verde: Corrente R5 (Esquerda -> Direita)
- LED Azul: Corrente R5 entre +/- 70uA */

// >>> Definições dos Pinos:
// Pinos dos LEDs
constexpr int VERMELHO = 10;
constexpr int VERDE = 9;
constexpr int AZUL = 8;
// Pinos de Leitura Analógica
constexpr int noA = A0; // Junção R1, R3, R5
constexpr int noB = A1; // Junção R2, R4, R5

// Tensão de referência do Arduino (alimentando a ponte)
constexpr int Vref = 5;

// Cálculo do Limite de Tensão para o LED Azul (ponte equilibrada)
// Se iR5 < 70uA e R5 = 100 Ohms
// Usando a 1° lei de Ohm, temos que V=R*i, então:
// VminAzul = I * R = (70e-6 A) * (100 Ohms) = 0.007 V (7mV)
constexpr float VminAzul = 0.007;

void setup()
{
  // Configura os pinos dos LEDs como saída
  pinMode(VERMELHO,OUTPUT);
  pinMode(VERDE,OUTPUT);
  pinMode(AZUL,OUTPUT);
  Serial.begin(9600); // Dá início ao terminal identificando-o
}

void loop()
{
  // > 1. Lê e armazena os valores retornados pelo Conversor Analógico-Digital (ADC: 0-1023)
  int adcA = analogRead(noA);
  int adcB = analogRead(noB);

  // > 2. Converte e armazena os valores lidos pelo ADC para V (0-5V)
  // (Vref / 1023.0) é o fator de conversão
  float Va = adcA * (Vref / 1023.0);
  float Vb = adcB * (Vref / 1023.0);

  // > 3. Calcula a diferença de tensão entre os nós A e B (VR5)
  float VR5 = Va - Vb;

  // > 4. Implementação da lógica para acender os respectivos LEDs
  
  // >>> Estado 3 (Equilíbrio): |VR5| < 7mV
  // Corresponde à corrente |iR5| < 70uA
  // R4 ≈ 3087Ω a 3121Ω
  // Apenas nessa janela de ≈34Ω que a tensão Vb fica na faixa de 2.209V a 2.223V,
  // o que é "quase igual" a Va, mantendo a corrente abaixo do limite de 70μA.
  if (abs(VR5) < VminAzul)
  {
    digitalWrite(VERMELHO,LOW);
    digitalWrite(VERDE,LOW);
    digitalWrite(AZUL,HIGH);
  }
  
  // >>> Estado 2 (Positivo): Va > Vb
  // Corrente flui A -> B (Esquerda -> Direita)
  // R4 ≈ 0Ω a 3086Ω
  // Nessa faixa, a tensão Vb é menor que ≈2.209V, o que a torna
  // menor que Va (2.216V) causando uma corrente positiva.
  else if (VR5 > 0)
  {
    digitalWrite(VERMELHO,LOW);
    digitalWrite(VERDE,HIGH);
    digitalWrite(AZUL,LOW);
  }
  
  // >>> Estado 1 (Negativo): Vb > Va
  // Corrente flui B -> A (Direita -> Esquerda)
  // R4 ≈ 3122Ω e 10kΩ
  // Acima desse ponto, a tensão Vb é maior que ≈2.223V, o que a torna
  // maior que Va, causando uma corrente negativa.
  else // VR5 < 0
  {
    digitalWrite(VERMELHO,HIGH);
    digitalWrite(VERDE,LOW);
    digitalWrite(AZUL,LOW);
  }
}