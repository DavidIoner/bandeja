#include "HX711.h"

// --- CONFIGURAÇÃO DAS CÉLULAS (MESMA DA SUA APLICAÇÃO) ---
const int NUM_MUX_CELLS = 16;
const int MUX_S0_PIN = 19;
const int MUX_S1_PIN = 18;
const int MUX_S2_PIN = 17;
const int MUX_S3_PIN = 16;
const int MUX_DATA_PIN = 35;
const int MUX_SCK_PIN = 14;
HX711 mux_scale;

const int NUM_DIRECT_CELLS = 4;
const int DIRECT_DATA_PINS[NUM_DIRECT_CELLS] = {25, 26, 27, 33};
const int DIRECT_SCK_PIN = 13;
HX711 direct_scales[NUM_DIRECT_CELLS];

// --- VARIÁVEIS DO CALIBRADOR ---
enum State { 
  GET_BASE_WEIGHT, 
  PROMPT_FOR_TARE, 
  WAIT_FOR_TARE, 
  PROMPT_FOR_WEIGHT, 
  WAIT_FOR_WEIGHT, 
  PAUSED,
  GENERATE_REPORT,
  DONE 
};

State currentState = GET_BASE_WEIGHT;
float baseWeight = 0.0;
int currentCellIndex = 0; // De 0 a 19

// Arrays para armazenar os fatores calculados
float mux_factors[NUM_MUX_CELLS] = {0};
float direct_factors[NUM_DIRECT_CELLS] = {0};


/**
 * @brief Seleciona o canal do multiplexador.
 */
void selectMuxChannel(int channel) {
    digitalWrite(MUX_S0_PIN, channel & 0x01);
    digitalWrite(MUX_S1_PIN, (channel >> 1) & 0x01);
    digitalWrite(MUX_S2_PIN, (channel >> 2) & 0x01);
    digitalWrite(MUX_S3_PIN, (channel >> 3) & 0x01);
    delayMicroseconds(50);
}

/**
 * @brief Imprime o relatório final com todos os fatores de calibração.
 */
void printReport() {
    Serial.println("\n\n====================== RELATÓRIO DE CALIBRAÇÃO ======================");
    Serial.println("Copie e cole os arrays abaixo no seu código principal.");
    Serial.println("--- Fatores do MUX ---");
    Serial.print("float mux_calibration_factors[16] = {\n  ");
    for(int i = 0; i < NUM_MUX_CELLS; i++) {
        Serial.print(mux_factors[i], 4);
        Serial.print("f");
        if (i < NUM_MUX_CELLS - 1) Serial.print(", ");
        if ((i + 1) % 4 == 0 && i < NUM_MUX_CELLS -1) Serial.print("\n  ");
    }
    Serial.println("\n};");

    Serial.println("\n--- Fatores das Células Diretas ---");
    Serial.print("float direct_calibration_factors[4] = {\n  ");
    for(int i = 0; i < NUM_DIRECT_CELLS; i++) {
        Serial.print(direct_factors[i], 4);
        Serial.print("f");
        if (i < NUM_DIRECT_CELLS - 1) Serial.print(", ");
    }
    Serial.println("\n};");
    Serial.println("======================================================================");
}


void setup() {
    Serial.begin(115200);
    while (!Serial) { ; }

    // Inicializa hardware
    pinMode(MUX_S0_PIN, OUTPUT);
    pinMode(MUX_S1_PIN, OUTPUT);
    pinMode(MUX_S2_PIN, OUTPUT);
    pinMode(MUX_S3_PIN, OUTPUT);
    mux_scale.begin(MUX_DATA_PIN, MUX_SCK_PIN);

    pinMode(DIRECT_SCK_PIN, OUTPUT);
    for (int i = 0; i < NUM_DIRECT_CELLS; i++) {
        direct_scales[i].begin(DIRECT_DATA_PINS[i], DIRECT_SCK_PIN);
    }
    
    // Inicia o processo
    Serial.println("\n--- Calibrador Semiautomático Iniciado ---");
    Serial.println("Digite o peso de referência (em gramas) que será usado para a calibração (ex: 1000.0):");
}

void loop() {
    // Processa a entrada do usuário apenas se houver
    if (Serial.available() > 0) {
        String input = Serial.readStringUntil('\n');
        input.trim();

        // Comandos globais de PAUSA e SAÍDA
        if (input == "1") {
            currentState = PAUSED;
            Serial.println("\n>>> PROCESSO PAUSADO. Digite 'c' para continuar ou '2' para sair e gerar o relatório.");
            return;
        }
        if (input == "2") {
            currentState = GENERATE_REPORT;
        }

        switch (currentState) {
            case GET_BASE_WEIGHT:
                baseWeight = input.toFloat();
                if (baseWeight > 0) {
                    Serial.print("Peso base definido para: ");
                    Serial.print(baseWeight);
                    Serial.println("g\n");
                    currentState = PROMPT_FOR_TARE;
                } else {
                    Serial.println("Peso inválido. Digite um número maior que zero:");
                }
                break;

            case WAIT_FOR_TARE:
                if (input.length() == 0) { // Usuário pressionou Enter
                    // Realiza a tara
                    if (currentCellIndex < NUM_MUX_CELLS) {
                        mux_scale.tare(20);
                    } else {
                        direct_scales[currentCellIndex - NUM_MUX_CELLS].tare(20);
                    }
                    Serial.println("Tara concluída.");
                    currentState = PROMPT_FOR_WEIGHT;
                }
                break;

            case WAIT_FOR_WEIGHT:
                if (input.length() == 0) { // Usuário pressionou Enter
                    Serial.println("Lendo o peso...");
                    delay(1000); // Delay para estabilizar

                    long reading;
                    if (currentCellIndex < NUM_MUX_CELLS) {
                        reading = mux_scale.get_value(10);
                        mux_factors[currentCellIndex] = (float)reading / baseWeight;
                        Serial.print("Fator calculado: ");
                        Serial.println(mux_factors[currentCellIndex], 4);
                    } else {
                        int directIndex = currentCellIndex - NUM_MUX_CELLS;
                        reading = direct_scales[directIndex].get_value(10);
                        direct_factors[directIndex] = (float)reading / baseWeight;
                        Serial.print("Fator calculado: ");
                        Serial.println(direct_factors[directIndex], 4);
                    }
                    
                    currentCellIndex++; // Avança para a próxima célula
                    if (currentCellIndex >= (NUM_MUX_CELLS + NUM_DIRECT_CELLS)) {
                        currentState = GENERATE_REPORT; // Todas as células foram calibradas
                    } else {
                        currentState = PROMPT_FOR_TARE; // Prepara para a próxima célula
                    }
                }
                break;
            
            case PAUSED:
                if(input == "c" || input == "C") {
                    Serial.println("\n>>> Retomando o processo...");
                    currentState = PROMPT_FOR_TARE; // Volta ao passo de pedir a tara da célula atual
                }
                break;
        }
    }


    // Lógica de "ação" do estado atual (o que fazer quando não há input)
    switch(currentState) {
        case PROMPT_FOR_TARE:
            Serial.println("\n-----------------------------------------------------");
            Serial.print("--> Calibrando Célula #");
            Serial.print(currentCellIndex + 1);
            Serial.print("/");
            Serial.println(NUM_MUX_CELLS + NUM_DIRECT_CELLS);

            // Identifica qual é a célula
            if (currentCellIndex < NUM_MUX_CELLS) {
                Serial.print("    (MUX[");
                Serial.print(currentCellIndex);
                Serial.println("])");
                selectMuxChannel(currentCellIndex);
            } else {
                Serial.print("    (Direta[");
                Serial.print(currentCellIndex - NUM_MUX_CELLS);
                Serial.println("])");
            }
            
            Serial.println("1. Certifique-se que a balança está VAZIA.");
            Serial.println("2. Pressione ENTER para zerar (tarar).");
            Serial.println("   (Digite '1' para pausar, '2' para sair)");
            currentState = WAIT_FOR_TARE;
            break;
        
        case PROMPT_FOR_WEIGHT:
            Serial.println("\n1. Coloque o peso de referência na balança.");
            Serial.println("2. Pressione ENTER para ler o peso.");
            currentState = WAIT_FOR_WEIGHT;
            break;
        
        case GENERATE_REPORT:
            printReport();
            Serial.println("\nProcesso finalizado.");
            currentState = DONE;
            break;
    }
}
