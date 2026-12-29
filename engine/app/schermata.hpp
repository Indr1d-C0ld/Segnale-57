#pragma once
// Una schermata che, finché è aperta, prende tasti, mouse, passi e disegno al posto della campagna: un minigioco, un incontro.
// Gioco le tiene in fila e parla con la prima aperta. Chi ne aggiunge una scrive una classe e la mette in fila (schermate.cpp):
// comandi, disegno, salvataggio, annali e musica la trovano da soli.
#include <algorithm>
#include <cmath>
#include <optional>
#include <ostream>
#include <utility>

#include "app/annali.hpp"
#include "app/comandi.hpp"
#include "grafica/tela.hpp"

class Schermata {
 public:
  using InCorso = std::pair<Annali::Prova, const void*>;         // l'esito, e chi l'ha prodotto se è finita (altrimenti nullo)

  Schermata() = default;
  Schermata(const Schermata&) = delete;
  Schermata& operator=(const Schermata&) = delete;
  virtual ~Schermata() = default;

  virtual bool aperta() const = 0;
  virtual int numero() const = 0;                                // diverso per ogni schermata e per ogni sua fase
  virtual const char* brano() const = 0;                         // la musica che le va bene
  virtual void premi(Tasto k) = 0;
  virtual void clic(int, int) {}                                 // fuori dai bottoni
  virtual bool avanza() = 0;                                     // un passo; falso se intanto la campagna, sotto, continua a muoversi
  virtual void disegna(grafica::Tela& t, grafica::Tavolozza& p, float frazione) = 0;
  virtual void chiudi() = 0;                                     // via, senza conseguenze: è cominciata o arrivata un'altra partita
  virtual bool minigioco() const { return true; }                // c'è qualcosa da perdere a uscirne di colpo
  virtual bool a_orologio() const { return false; }              // si gioca contro il tempo vero
  virtual std::optional<InCorso> prova() const { return {}; }    // che cosa scriverne negli annali
  virtual void scrivi(std::ostream&) const {}                    // la sua riga nel salvataggio, se ne ha una

 protected:
  static InCorso voto(int gioco, int esito, double v, bool libera, const void* chi, bool finita) {             // da 0 a 100, solo a chi ce l'ha fatta
    return {Annali::Prova{gioco, esito, esito == 1 ? std::clamp(static_cast<int>(std::lround(v)), 1, 100) : 0, libera}, finita ? chi : nullptr};
  }
};
