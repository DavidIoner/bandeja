#include "HX711.h"

#define DT_PIN  19
#define SCK_PIN 18

HX711 balanca;

const float fator_calibracao = 45000.0; 

void setup() {
  Serial.begin(115200);
  balanca.begin(DT_PIN, SCK_PIN);

  // Configura o fator de escala e faz a tara
  balanca.set_scale(fator_calibracao); 
  balanca.tare(10); // Tara com 10 leituras de média

  Serial.println("Pronto. Leitura sem peso:");
}

void loop() {
  // Pega a média de 20 leituras 
  float peso = balanca.get_units(20);

  Serial.println(peso, 3); 

  delay(200); 
}