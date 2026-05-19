#include "HX711.h"

// --- CONTROLE DE SAÍDA SERIAL ---
// Comente esta linha para desativar o log detalhado e ativar a saída em linha única.
//Caso esteja comentado a saída será somente nesse formato
//M1:0.00,M2:10.00,...,M16:6.19,E1:150.45,...,E4:24.80
#define LOG_SERIAL


// --- CONFIGURAÇÃO DAS CÉLULAS COM MULTIPLEXADOR (MUX) ---
const int NUM_MUX_CELLS = 16;

// Pinos de controle do MUX 
const int MUX_S0_PIN = 19;
const int MUX_S1_PIN = 18;
const int MUX_S2_PIN = 17;
const int MUX_S3_PIN = 16;

// Pinos do HX711 conectado ao MUX
const int MUX_DATA_PIN = 35; // Pino "sig"
const int MUX_SCK_PIN = 14;  // Pino "SCK M"

// Objeto HX711 para o MUX
HX711 mux_scale;

// Arrays para armazenar os dados das 16 células do MUX
long mux_offsets[NUM_MUX_CELLS];
float mux_calibration_factors[NUM_MUX_CELLS] = {
    -2119091.0, -2119760.0, -2062583.0, -2106220.0, // Células 0-3
    -2097320.0, -2110861.0, -2100000.0, -2100000.0, // Células 4-7
    -2100000.0, -2100000.0, -2100000.0, -2100000.0, // Células 8-11
    -2100000.0, -2100000.0, -2100000.0, -2100000.0  // Células 12-15
};


// --- CONFIGURAÇÃO DAS CÉLULAS DIRETAS 
const int NUM_DIRECT_CELLS = 4;

const int DIRECT_DATA_PINS[NUM_DIRECT_CELLS] = {25, 26, 27, 33}; // E1, E2, E3, E4
const int DIRECT_SCK_PIN = 13; // SCK E

// Array de objetos HX711 para as células diretas
HX711 direct_scales[NUM_DIRECT_CELLS];

float direct_calibration_factors[NUM_DIRECT_CELLS] = {
    -2100000.0, // Fator para célula em E1 (pino 25)
    -2100000.0, // Fator para célula em E2 (pino 26)
    -2100000.0, // Fator para célula em E3 (pino 27)
    -2100000.0  // Fator para célula em E4 (pino 33)
};

// --- FUNÇÕES ---

void selectMuxChannel(int channel) {
    digitalWrite(MUX_S0_PIN, channel & 0x01);       
    digitalWrite(MUX_S1_PIN, (channel >> 1) & 0x01);
    digitalWrite(MUX_S2_PIN, (channel >> 2) & 0x01);
    digitalWrite(MUX_S3_PIN, (channel >> 3) & 0x01); 
    delayMicroseconds(50);
}

void setup() {
    Serial.begin(115200);
    #if defined(LOG_SERIAL)
      Serial.println("Iniciando sistema de pesagem com 20 células de carga...");
    #endif

    // --- SETUP DO MUX ---
    pinMode(MUX_S0_PIN, OUTPUT);
    pinMode(MUX_S1_PIN, OUTPUT);
    pinMode(MUX_S2_PIN, OUTPUT);
    pinMode(MUX_S3_PIN, OUTPUT);

    #if defined(LOG_SERIAL)
      Serial.println("Configurando e zerando as 16 células do MUX...");
    #endif
    mux_scale.begin(MUX_DATA_PIN, MUX_SCK_PIN);

    for (int i = 0; i < NUM_MUX_CELLS; i++) {
        selectMuxChannel(i);
        mux_scale.set_scale(mux_calibration_factors[i]);
        mux_offsets[i] = mux_scale.read();
        #if defined(LOG_SERIAL)
          Serial.print("Offset MUX [");
          Serial.print(i);
          Serial.print("]: ");
          Serial.println(mux_offsets[i]);
        #endif
        delay(100);
    }
    #if defined(LOG_SERIAL)
      Serial.println("Células do MUX configuradas.");
      Serial.println("------------------------------------");
    #endif

    // --- SETUP DAS CÉLULAS DIRETAS ---
    pinMode(DIRECT_SCK_PIN, OUTPUT);
    
    #if defined(LOG_SERIAL)
      Serial.println("Configurando e tarando as 4 células diretas...");
    #endif
    for (int i = 0; i < NUM_DIRECT_CELLS; i++) {
        direct_scales[i].begin(DIRECT_DATA_PINS[i], DIRECT_SCK_PIN);
        direct_scales[i].set_scale(direct_calibration_factors[i]);
        direct_scales[i].tare();
        #if defined(LOG_SERIAL)
          Serial.print("Célula Direta [");
          Serial.print(i);
          Serial.print("] no pino ");
          Serial.print(DIRECT_DATA_PINS[i]);
          Serial.println(" tarada e pronta.");
        #endif
        delay(100);
    }
    #if defined(LOG_SERIAL)
      Serial.println("Células diretas configuradas.");
      Serial.println("------------------------------------");
      Serial.println("Setup completo. Iniciando leituras...");
    #endif
}

void loop() {
    // Arrays para armazenar os pesos lidos neste ciclo
    float mux_weights[NUM_MUX_CELLS];
    float direct_weights[NUM_DIRECT_CELLS];

    // --- FASE 1: COLETA DE DADOS ---

    #if defined(LOG_SERIAL)
      Serial.println("--- Leituras MUX ---");
    #endif
    for (int i = 0; i < NUM_MUX_CELLS; i++) {
        selectMuxChannel(i);
        delay(20);
        mux_scale.begin(MUX_DATA_PIN, MUX_SCK_PIN);
        mux_scale.set_scale(mux_calibration_factors[i]);
        
        long leitura = mux_scale.read();
        float peso = (float)(leitura - mux_offsets[i]) / mux_calibration_factors[i];
        mux_weights[i] = peso; // Armazena o peso

        #if defined(LOG_SERIAL)
          Serial.print("MUX [");
          Serial.print(i);
          Serial.print("] | Leitura Crua: ");
          Serial.print(leitura);
          Serial.print(" | Peso (kg): ");
          Serial.println(peso, 2);
        #endif
        delay(50);
    }

    #if defined(LOG_SERIAL)
      Serial.println("\n--- Leituras Diretas ---");
    #endif
    for (int i = 0; i < NUM_DIRECT_CELLS; i++) {
        float peso = direct_scales[i].get_units(2);
        direct_weights[i] = peso; // Armazena o peso

        #if defined(LOG_SERIAL)
          Serial.print("Direta [");
          Serial.print(i);
          Serial.print("] (Pino ");
          Serial.print(DIRECT_DATA_PINS[i]);
          Serial.print(") | Peso (kg): ");
          Serial.println(peso, 2);
        #endif
    }

    // --- FASE 2: SAÍDA SERIAL ---

    #if defined(LOG_SERIAL)
        // Se o log estiver ativo, imprime uma linha separadora
        Serial.println("============================================\n");
    #else
        // Se o log estiver desativado, imprime a linha única formatada
        for (int i = 0; i < NUM_MUX_CELLS; i++) {
            Serial.print("M");
            Serial.print(i + 1);
            Serial.print(":\"");
            Serial.print(mux_weights[i], 2);
            // Adiciona vírgula depois de todos, exceto o último MUX
            if (i < NUM_MUX_CELLS - 1) {
                Serial.print(",");
            }
        }
        
        Serial.print(","); // Vírgula para separar os grupos MUX e Direto

        for (int i = 0; i < NUM_DIRECT_CELLS; i++) {
            Serial.print("E");
            Serial.print(i + 1);
            Serial.print(":\"");
            Serial.print(direct_weights[i], 2);
            // Adiciona vírgula depois de todos, exceto o último Direto
            if (i < NUM_DIRECT_CELLS - 1) {
                Serial.print(",");
            }
        }
        Serial.println(); // Envia o caractere de nova linha para finalizar
    #endif

    delay(2000); // Delay de 2 segundos antes de repetir todo o ciclo
}