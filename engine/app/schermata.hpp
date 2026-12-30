#pragma once
// Una schermata che, finché è aperta, prende tasti, mouse, passi e disegno al posto della campagna: un minigioco, un incontro.
// Gioco le tiene in fila e parla con la prima aperta. Chi ne aggiunge una scrive una classe e la mette in fila (schermate.cpp):
// comandi, disegno, salvataggio, annali, suoni e musica la trovano da soli.
#include <algorithm>
#include <cmath>
#include <functional>
#include <istream>
#include <optional>
#include <ostream>
#include <utility>

#include "app/annali.hpp"
#include "app/comandi.hpp"
#include "grafica/tela.hpp"

struct Quadro;
namespace nucleo {
class Campagna;
}

class Schermata {
 public:
  using InCorso = std::pair<Annali::Prova, const void*>;  // l'esito, e chi l'ha prodotto se è finita (altrimenti nullo)
  using Ripresa = std::function<void()>;                  // rimette in scena quello che si è letto da un salvataggio

  Schermata() = default;
  Schermata(const Schermata&) = delete;
  Schermata& operator=(const Schermata&) = delete;
  virtual ~Schermata() = default;

  virtual bool aperta() const = 0;
  virtual int numero() const = 0;         // diverso per ogni schermata e per ogni sua fase
  virtual const char* brano() const = 0;  // la musica che le va bene
  virtual void premi(Tasto k) = 0;
  virtual void clic(int, int) {}  // fuori dai bottoni
  virtual bool avanza() = 0;      // un passo; falso se intanto la campagna, sotto, continua a muoversi
  virtual void disegna(grafica::Tela& t, grafica::Tavolozza& p, float frazione) = 0;
  virtual void chiudi() = 0;                                   // via, senza conseguenze: è cominciata o arrivata un'altra partita
  virtual bool minigioco() const { return true; }              // c'è qualcosa da perdere a uscirne di colpo
  virtual bool a_orologio() const { return false; }            // si gioca contro il tempo vero
  virtual std::optional<InCorso> prova() const { return {}; }  // che cosa scriverne negli annali

  // quello che si tiene premuto, e quando si smette
  virtual bool frecce() const { return false; }  // adesso contano le frecce tenute premute
  virtual void muovi(int, int) {}                // il mouse passa di qui
  virtual void rilascia() {}                     // il tasto del mouse si alza
  virtual void sospendi(bool) {}                 // le si aprono sopra le impostazioni, o (vero) la finestra va dietro: chi corre si ferma

  // quello che si sente, e quello che si vede dietro
  virtual int motore() const { return 0; }                  // la nota del motore in hertz, 0 silenzio
  virtual const char* ambiente() const { return nullptr; }  // il rumore di fondo
  virtual int dove() const { return 0; }                    // il luogo della valle in cui si svolge, 0 se è quello della campagna
  virtual void inquadra(Quadro&) const {}                   // chi c'è nella scena

  // quello che resta
  virtual void scrivi(std::ostream&) const {}  // la sua riga nel salvataggio, se ne ha una
  // La rilegge, in una partita già ricostruita. Falso se non sta in piedi; se era aperta, `r` la riapre. Finché non la si chiama non
  // cambia niente: un salvataggio rovinato più avanti non deve lasciare tracce
  virtual bool leggi(std::istream&, int /*versione*/, const nucleo::Campagna&, Ripresa& /*r*/) { return true; }
  virtual void ricorda() {}                       // all'avvio: rilegge il file che le dura fra una partita e l'altra, se ne ha uno
  virtual void raccolte(Annali::Conto&) const {}  // le sue collezioni: album, ruolini, firme

 protected:
  static InCorso voto(int gioco, int esito, double v, bool libera, const void* chi, bool finita) {  // da 0 a 100, solo a chi ce l'ha fatta
    return {Annali::Prova{gioco, esito, esito == 1 ? std::clamp(static_cast<int>(std::lround(v)), 1, 100) : 0, libera},
            finita ? chi : nullptr};
  }
};
