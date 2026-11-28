/* AudioTD.h
 * Support fourni du TD 02 : microphone PDM, blocs de 256 echantillons.
 * Nano 33 BLE Sense originale, coeur Arduino Mbed OS Nano Boards.
 * Frequence demandee : 16 kHz, mono. Niveau RMS en unites numeriques, pas en dB SPL.
 * Ce fichier reste dans le meme dossier que le sketch. Acquisition a tester sur carte.
 */
#pragma once
#include <Arduino.h>
#include <PDM.h>
#include <math.h>
#include <stdint.h>
#include <string.h>

namespace AudioTD {
const int FREQUENCE_HZ = 16000;
const int TAILLE_BLOC = 256;
int16_t capture[TAILLE_BLOC];
int16_t calcul[TAILLE_BLOC];
int16_t rejet[TAILLE_BLOC];
int remplissage = 0;
volatile bool blocPret = false;

// Reception courte : lire les octets, sans affichage ni calcul flottant.
// Un bloc en attente n'est jamais ecrase. Le surplus est abandonne.
void recevoir() {
  int disponibles = PDM.available();
  while (disponibles >= 2) {
    int16_t* destination = blocPret ? rejet : capture + remplissage;
    int capacite = blocPret ? TAILLE_BLOC : TAILLE_BLOC - remplissage;
    int octets = capacite * 2;
    if (octets > disponibles) octets = disponibles - disponibles % 2;
    int lus = PDM.read(destination, octets);
    if (lus <= 0) break;
    disponibles -= lus;
    if (!blocPret) {
      remplissage += lus / 2;
      if (remplissage == TAILLE_BLOC) {
        remplissage = 0;
        blocPret = true;
      }
    }
  }
}
}  // namespace AudioTD

bool demarrerMicro() {
  AudioTD::remplissage = 0;
  AudioTD::blocPret = false;
  PDM.setBufferSize(AudioTD::TAILLE_BLOC * sizeof(int16_t));
  PDM.onReceive(AudioTD::recevoir);
  return PDM.begin(1, AudioTD::FREQUENCE_HZ) != 0;
}

// Appel depuis loop() uniquement. false signifie : aucun nouveau bloc complet.
bool lireNiveauSonore(float& niveau) {
  noInterrupts();
  if (!AudioTD::blocPret) {
    interrupts();
    return false;
  }
  memcpy(AudioTD::calcul, AudioTD::capture, sizeof(AudioTD::calcul));
  AudioTD::blocPret = false;
  interrupts();

  // Centrage pour ne pas confondre un decalage constant et le signal variable.
  float moyenne = 0.0f;
  for (int i = 0; i < AudioTD::TAILLE_BLOC; ++i) moyenne += AudioTD::calcul[i];
  moyenne /= AudioTD::TAILLE_BLOC;

  float sommeCarres = 0.0f;
  for (int i = 0; i < AudioTD::TAILLE_BLOC; ++i) {
    float x = AudioTD::calcul[i] - moyenne;
    sommeCarres += x * x;  // Produit flottant : pas de debordement entier.
  }
  niveau = sqrtf(sommeCarres / AudioTD::TAILLE_BLOC);
  return true;
}

// Diagnostic unique, imprime lorsque le Moniteur serie est ouvert.
void signalerErreurMicro() {
  static bool affiche = false;
  if (Serial && !affiche) {
    Serial.println("ERREUR : microphone non initialise.");
    affiche = true;
  }
}
