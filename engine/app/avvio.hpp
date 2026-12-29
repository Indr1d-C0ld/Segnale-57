#pragma once
// Quello che si può chiedere al programma dalla riga di comando. Un'opzione sbagliata si dice, non si ignora.
#include <array>
#include <stdexcept>
#include <string>
#include <vector>

struct Avvio {
  long seme = -1;               // -1: nessuna partita nuova
  long fotogrammi = -1;         // -1: finché non si chiude
  std::string scatto, importa;  // vuoti: non richiesti
  bool aiuto = false, versione = false;

  struct Sbagliato : std::runtime_error {
    explicit Sbagliato(std::array<std::string, 2> d) : std::runtime_error(d[0]), detto(std::move(d)) {}
    std::array<std::string, 2> detto;  // italiano, inglese
  };
  static Avvio leggi(const std::vector<std::string>& parole);  // senza il nome del programma; Sbagliato se qualcosa non torna
  static std::string istruzioni(bool italiano);
};
