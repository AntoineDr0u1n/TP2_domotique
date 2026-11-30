#include <Arduino.h>
#include <vector>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

ESP8266WebServer httpd(80);

const char PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html>

<html lang="fr-CA">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Yogourtière</title>
</head>
<body>
  <h1>Yogourtière</h1>
  <p>Température : <span id="temp">--</span> °C</p>
  <p>Min / max (2 min) : <span id="min2">--</span> / <span id="max2">--</span> °C</p>
  <p>Min / max (5 min) : <span id="min5">--</span> / <span id="max5">--</span> °C</p>
  <p>Entre 41 et 45 °C depuis : <span id="duree">--:--:--</span></p>
  <p>Chauffage : <span id="pourcentage">--</span> % (<span id="etat">--</span>)</p>
  <button id="bouton">Activer / désactiver le chauffage</button>

  <script>

  function rafraichir() {
    fetch("/donnees")
      .then(reponse => reponse.json())
      .then(d => {
        document.getElementById("temp").textContent = d.temp.toFixed(2);
        document.getElementById("min2").textContent = d.min2.toFixed(2);
        document.getElementById("max2").textContent = d.max2.toFixed(2);
        document.getElementById("min5").textContent = d.min5.toFixed(2);
        document.getElementById("max5").textContent= d.max5.toFixed(2);
        document.getElementById("duree").textContent = d.duree;
        document.getElementById("pourcentage").textContent = d.pourcentage;
        document.getElementById("etat").textContent = d.etat;
      });
  }

  document.getElementById("bouton").onclick = () => {
    fetch("/chauffage").then(rafraichir);
  };

  setInterval(rafraichir, 1000);
  rafraichir();

</script>

</body>
</html>
)rawliteral";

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
bool chauffageActif = true;
float min2 =0, max2= 0, min5 = 0, max5 = 0;
String duree = "00:00:00";

float ObtenirTemperature();
float moyenneTemperature();
void lectureTemperatures();
void afficherTemperature();

void faireChauffer();

double getAverage(const std::vector<float>& v);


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

  if (ecoule < dureeAllumee && temperature <= SEUIL && chauffageActif) {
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

void HandlePage(){
  httpd.send_P(200, "text/html", PAGE);
}

void HandleNOTFound(){
  httpd.send(404, "text/plain", "NOT FOUND");
}

void HandleChauffage(){
  chauffageActif = !chauffageActif;
  httpd.send(200, "text/html", "OK");
}

void handleDonnees(){
  String json = "{";
  json += "\"temp\":" + String(temperature, 2);
  json += ",\"min2\":" + String(min2, 2);
  json += ",\"max2\":" + String(max2, 2);
  json += ",\"min5\":" + String(min5, 2);
  json += ",\"max5\":" + String(max5, 2);
  json += ",\"duree\":\"" + duree  + "\"";
  json += ",\"pourcentage\":" + String(pourcentage);
  json += ",\"etat\":\"" + String(chauffageActif? "ON" : "OFF")  + "\"";
  json +="}";

  httpd.send(200, "application/json" , json);
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(PIN_RELAIS, OUTPUT);

  digitalWrite(PIN_RELAIS, LOW); 

  WiFi.softAP("yanis", "12345678");
  Serial.println(WiFi.softAPIP());

  //serveur web
  httpd.on("/", HandlePage);
  httpd.on("/donnees", handleDonnees);
  httpd.on("/chauffage", HandleChauffage);
  httpd.onNotFound(HandleNOTFound);
  httpd.begin();

}

void loop() {
  lectureTemperatures();
  afficherTemperature();
  faireChauffer();
  
  httpd.handleClient();
}

