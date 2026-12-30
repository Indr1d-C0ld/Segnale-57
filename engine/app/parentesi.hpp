#pragma once
// Una parentesi nella campagna: una schermata che tiene da sé la sua partita e il suo disegno, e a Gioco chiede solo quello che è di
// tutti — testi, bottoni, suoni, la campagna, la pausa, la voce scelta. Il menu della pausa è uguale per ognuna.
#include <string>
#include <vector>

#include "app/gioco.hpp"

class Gioco::Parentesi : public Schermata {
 public:
  explicit Parentesi(Gioco& g) : g_(g) {}

 protected:
  const char* T(const char* it, const char* en) const { return g_.T(it, en); }
  const std::string& x(const std::string& k) const { return g_.x(k); }
  // Le frecce girano, Invio sceglie, le cifre vanno dritte; `esci`: Esc è l'ultima voce, quella che lascia perdere
  void menu(const std::vector<Voce>& v, Tasto k, bool esci = false);
  void elenco(grafica::Tela& t, const std::vector<Voce>& v, int x, int y, int w, int h, int passo);
  // Le voci con cui comincia ogni pausa. Con un messaggio («Duello salvato»), nella campagna ci sono anche Salva e Carica
  std::vector<Voce> voci_di_pausa(const char* it = nullptr, const char* en = nullptr);
  Voce voce_lingua();
  void salva(const char* it, const char* en);
  void carica();

  Gioco& g_;
};
