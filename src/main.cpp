#include <Arduino.h>

const int PIN_TEMPERATURE = A0;


const float R_FIXE        = 10000.0;
const float R_NOMINALE    = 10000.0;
const float T_NOMINALE_K  = 298.15;
const float COEF_BETA     = 3977.0;

const unsigned long INTERVALLE = 2000;

unsigned long dernierTempEnregistrer = millis();

float lireTemperature();


void setup() {
  Serial.begin(115200);
}

void loop() {
  if(millis() - dernierTempEnregistrer >= INTERVALLE){
    float temperatureCelcius = lireTemperature();
    Serial.println(temperatureCelcius, 2);
    dernierTempEnregistrer = millis();
    
  }
}

float lireTemperature() {
  int valeur = analogRead(PIN_TEMPERATURE);
  valeur = constrain(valeur, 1, 1022);
  double voltage = valeur * 3.3 / 1023.0;
  double resistance = R_FIXE * voltage / (3.3 - voltage);
  double temperatureKelvin = 1 / (1 / T_NOMINALE_K + log(resistance / R_NOMINALE) / COEF_BETA);
  double temperatureCelcius = temperatureKelvin - 273.15;
  return temperatureCelcius;
}