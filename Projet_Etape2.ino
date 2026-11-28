// Florian KERBRAT

#include "AudioTD.h"
#include <Arduino_LSM9DS1.h>
#include <math.h>

const int BUTTON_PIN = 11;
const int BUZZ_PIN = 12;
unsigned long periode = 20;
unsigned long last_time = 0;
unsigned long time_inc = 0;
float angle_ref = 0;
float angle_filtre = 0;
float alpha = 0.05;
bool first_press = true;
bool alarme_active = false;
int state = LOW;


// MICRO
const int LED_EXTERN = 7;
float SEUIL_HAUT = 200;
float SEUIL_BAS = 60;
int compteur = 0;
bool arme = false;
bool microPret = false;
unsigned long old_seuil_bas;
unsigned long time_led;

int sequence = 0;

void alarm_on(){
  digitalWrite(LED_BUILTIN, HIGH);
  if (!alarme_active) {
    tone(BUZZ_PIN, 2000);
    alarme_active = true;
  }  
}
void alarm_off(){
  digitalWrite(LED_BUILTIN, LOW);
  if (alarme_active) {
    noTone(BUZZ_PIN);
    alarme_active = false;
  }
}

void setup() {
  Serial.begin(9600);
  while (!Serial);
  
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(BUZZ_PIN, OUTPUT);


  if (!IMU.begin()) {
    Serial.println("Failed to initialize IMU!");
    while (1);
  }
  Serial.print("Accelerometer sample rate = ");
  Serial.print(IMU.accelerationSampleRate());
  Serial.println(" Hz");

  //MICRO
  old_seuil_bas = millis();
  microPret = demarrerMicro();
}

void loop() {
  unsigned long mtn = millis();
  float niveau;
  if (!microPret) {
    signalerErreurMicro();
    return;
  }

  if ((mtn-last_time) > periode) {
    int state_prec = state;
    state = digitalRead(BUTTON_PIN);

    last_time=mtn;
    float x, y, z, a;

    if (IMU.accelerationAvailable()) {
      IMU.readAcceleration(x, y, z);
      a = atan2(x,sqrt(y*y + z*z))*180/PI;
    }
    float angle_relatif = a - angle_ref;
    angle_filtre = angle_filtre + alpha*(angle_relatif - angle_filtre);

    if (state == LOW && first_press){
      //Serial.println("bouton appuye");
      //Serial.println(" ");
      angle_ref = a;
      angle_filtre = 0;
      first_press = false;
    }

    if (!first_press){

      if ((angle_filtre > 15) || (angle_filtre < -15)) {
        if (mtn-time_inc >500){
          alarm_on();
        }
      }
      else {
        time_inc = mtn;
      }
      if (state_prec == HIGH && state == LOW && alarme_active && angle_relatif <10 && angle_relatif>-10){
        alarm_off();
      }
    // MICROPHONE_______________________________________________________

      if (!lireNiveauSonore(niveau)) return;

      if (Serial) {
        /**
        Serial.print("niveau:");
        Serial.print(niveau, 1);
        Serial.print("\tcompteur:");
        Serial.print(compteur,1);
        Serial.print("\tSEUIL_HAUT:");
        Serial.print(SEUIL_HAUT,1);
        Serial.print("\tSEUIL_BAS:");
        Serial.print(SEUIL_BAS,1);

        Serial.print("\tangle relatif:");
        Serial.print(angle_relatif);
        Serial.print("\tangle filtre:");
        Serial.println(angle_filtre);
      }
      **/
        Serial.print("sequence:");
        Serial.print(sequence, 1);
        Serial.print("\tt_ms:");
        Serial.print(mtn, 1);
        Serial.print("\tangle_deg:");
        Serial.print(angle_filtre, 1);
        Serial.print("\tsound_rms:");
        Serial.print(niveau, 1);
        Serial.print("\tsound_count:");
        Serial.print(compteur, 1);
        Serial.print("\tstate:");
        Serial.println(alarme_active, 1);
        sequence+=1;
      }
      
      if (niveau >= SEUIL_HAUT && arme == true){
        digitalWrite(LED_EXTERN, HIGH);
        arme = false;
        compteur = compteur + 1;
        old_seuil_bas = mtn;
        time_led = millis();
      }

      else if (niveau <= SEUIL_BAS && (mtn-old_seuil_bas)>=100 ){
        arme = true;
        //old_seuil_bas = mtn;
      }
      else if (niveau >= SEUIL_BAS){
        old_seuil_bas = mtn;
      }

      if (mtn - time_led >= 200){
        digitalWrite(LED_EXTERN, LOW);
        time_led = 0; //Cette ligne est inutile mais je la laisse pour la comprehension
      }
    
    }
  }

}
