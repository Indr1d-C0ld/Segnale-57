#pragma once
// La figlia di Nettuno, come schermata del gioco: le tre scene dei giorni 5, 6 e 7, a pagine. Non è un minigioco: la scena dietro resta
// viva, e la campagna si muove appena si decide.
#include <string>
#include <vector>

#include "app/parentesi.hpp"

class Gioco::Societa final : public Parentesi {
 public:
  using Parentesi::Parentesi;
  void entra(int seguito = 0);
  void ripensaci();     // davanti a Billy Bob, un passo indietro: di nuovo all'ultima pagina
  void decidi(int id);  // la campagna si muove subito; le pagine che seguono raccontano soltanto
  int pagina() const { return seguito_ * 10 + g_.c_.stato().giorno * 100 + pagina_; }

  bool aperta() const override { return pagina_ >= 0; }
  int numero() const override { return 900; }
  const char* brano() const override { return dove() == 27 ? "ida" : "generic1"; }  // la sala di Nettuno, e quello che le gira intorno
  void premi(Tasto k) override;
  bool avanza() override { return false; }
  void disegna(grafica::Tela& t, grafica::Tavolozza& p, float frazione) override;
  void chiudi() override {
    pagina_ = -1;
    seguito_ = 0;
  }
  bool minigioco() const override { return false; }
  int dove() const override { return copione()[static_cast<std::size_t>(pagina_)].dove; }
  void inquadra(Quadro& q) const override;

 private:
  enum class Volto { jackie, tunica, giacca, sceriffo };  // Billy Bob ha due abiti: quello delle cerimonie e quello di tutti i giorni
  struct Foglietto {
    Volto chi;
    int dove;
    bool doc;
    std::string testo;
  };
  std::vector<Foglietto> copione() const;
  void lascia();
  std::vector<Voce> voci();

  int pagina_ = -1, seguito_ = 0;  // la pagina aperta, e la decisione di cui racconta il seguito
};
