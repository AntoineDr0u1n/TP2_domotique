#include <Arduino.h>
#include <vector>

const int PIN_TEMPERATURE = A0;
const int PIN_RELAIS = D1;


const float R_FIXE        = 10000.0;
const float R_NOMINALE    = 10000.0;
const float T_NOMINALE_K  = 298.15;
const float COEF_BETA     = 3977.0;

const unsigned long INTERVALLE_AFFICHAGE = 1000;
const unsigned long INTERVALLE_LECTURE = 100;
const unsigned long PERIODE_CHAUFFAGE = 1000;

const float SEUIL = 25.f;
const float TEMPERATURE_INVALIDE = SEUIL + 100.f;



unsigned long debutChauffage = 0;
unsigned long derLecture = millis();
unsigned long derAffichage = millis();



std::vector<float> temperaturesBrutes;
int pourcentage = 25;

float temperature = TEMPERATURE_INVALIDE;


float ObtenirTemperature();
float moyenneTemperature();
void lectureTemperatures();
void afficherTemperature();


void faireChauffer();



double getAverage(const std::vector<float>& v);


void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(PIN_RELAIS, OUTPUT);

    digitalWrite(PIN_RELAIS, LOW); 


}

void loop() {
  lectureTemperatures();
  afficherTemperature();
  faireChauffer();
  
  
}

float ObtenirTemperature() {
  int valeur = analogRead(PIN_TEMPERATURE);

  if(valeur > 1022 || valeur < 1){
      return TEMPERATURE_INVALIDE;
  }

  double voltage = valeur * 3.3 / 1023.0;
  double resistance = R_FIXE * voltage / (3.3 - voltage);
  double temperatureKelvin = 1 / (1 / T_NOMINALE_K + log(resistance / R_NOMINALE) / COEF_BETA);
  double temperatureCelcius = temperatureKelvin - 273.15;
  return temperatureCelcius;
}


void lectureTemperatures()
{
  if(millis() - derLecture >= INTERVALLE_LECTURE){
    float temperatureCelcius = ObtenirTemperature();
    temperaturesBrutes.push_back(temperatureCelcius);
    derLecture = millis();
  }
}

float moyenneTemperature()
{
  temperature = getAverage(temperaturesBrutes);
  return temperature;
}


void afficherTemperature()
{
  if(millis() - derAffichage >= INTERVALLE_AFFICHAGE){
    Serial.println(moyenneTemperature(), 2);
    derAffichage = millis();
    temperaturesBrutes.clear();
  }
}

void faireChauffer()
{
  unsigned long ecoule = millis() - debutChauffage;
  if (ecoule >= PERIODE_CHAUFFAGE) {
    debutChauffage = millis();
    ecoule = 0;
  }

  unsigned long dureeAllumee = PERIODE_CHAUFFAGE * pourcentage / 100;

  if (ecoule < dureeAllumee && temperature <= SEUIL) {
    digitalWrite(PIN_RELAIS, HIGH);   // allumé
    digitalWrite(LED_BUILTIN, LOW); // del allumé
  } 
  else {
    digitalWrite(PIN_RELAIS, LOW);  // éteinte
    digitalWrite(LED_BUILTIN, HIGH); // del éteinte
  }
}

double getAverage(const std::vector<float>& v) {
    if (v.empty()) return TEMPERATURE_INVALIDE;
    double sum = 0.0;
    for (const auto& val : v) {
        sum += val;
    }
    return sum / v.size();
}