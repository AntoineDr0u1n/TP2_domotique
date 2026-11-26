#include <Arduino.h>
#include <vector>

const int PIN_TEMPERATURE = A0;


const float R_FIXE        = 10000.0;
const float R_NOMINALE    = 10000.0;
const float T_NOMINALE_K  = 298.15;
const float COEF_BETA     = 3977.0;

const unsigned long INTERVALLE_AFFICHAGE = 1000;
const unsigned long INTERVALLE_LECTURE = 100;


unsigned long derLecture = millis();
unsigned long derAffichage = millis();

std::vector<float> temperaturesBrutes;


float lireTemperature();
void lectureTemperature();


double getAverage(const std::vector<float>& v);


void setup() {
  Serial.begin(115200);
}

void loop() {
  lectureTemperature();

  if(millis() - derAffichage >= INTERVALLE_AFFICHAGE){
    float temperature = getAverage(temperaturesBrutes);
    Serial.println(temperature, 2);
    derAffichage = millis();
    temperaturesBrutes.clear();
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

void lectureTemperature()
{
  if(millis() - derLecture >= INTERVALLE_LECTURE){
    float temperatureCelcius = lireTemperature();
    temperaturesBrutes.push_back(temperatureCelcius);
    derLecture = millis();
  }
}


















double getAverage(const std::vector<float>& v) {
    if (v.empty()) return 0.0;
    double sum = 0.0;
    for (const auto& val : v) {
        sum += val;
    }
    return sum / v.size();
}