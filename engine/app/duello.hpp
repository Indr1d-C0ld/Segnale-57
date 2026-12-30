#pragma once
// Il coltello, come schermata del gioco: al drive-in contro Ice, alla sede di Nettuno contro Billy Bob, o i quattro rivali della serie
// libera, che non tocca la campagna.
#include <optional>
#include <string>
#include <vector>

#include "app/arena.hpp"
#include "app/parentesi.hpp"
#include "nucleo/lame.hpp"

class Gioco::Coltelli final : public Parentesi {
 public:
  explicit Coltelli(Gioco& g) : Parentesi(g), arena_(g.a_) {}
  void entra(bool libero, int chi = 3);
  const nucleo::Lame* duello() const { return duello_ ? &*duello_ : nullptr; }
  bool da_bob() const { return duello_ && !g_.libera_ && rivale_ == 2; }  // il coltello, ma alla sede di Nettuno

  bool aperta() const override { return duello_.has_value(); }
  int numero() const override { return 400; }
  const char* brano() const override { return "fight"; }
  void premi(Tasto k) override;
  bool avanza() override {
    passo();
    return true;
  }
  void disegna(grafica::Tela& t, grafica::Tavolozza& p, float frazione) override;
  void chiudi() override {
    duello_.reset();
    azione_.reset();
  }
  bool a_orologio() const override { return ritmo_ > 0; }
  std::optional<InCorso> prova() const override;
  void sospendi(bool ferma) override;
  int dove() const override { return da_bob() ? 27 : 0; }
  void scrivi(std::ostream& f) const override;
  bool leggi(std::istream& f, int versione, const nucleo::Campagna& c, Ripresa& r) override;

 private:
  void lascia(bool ritirata);
  void mossa(int m);
  void passo();
  std::string nome_mossa(int m) const;
  std::string voce_rivale() const;
  std::vector<Voce> voci();

  Arena arena_;
  std::optional<nucleo::Lame> duello_;
  std::optional<Azione> azione_;  // lo scambio che si sta vedendo
  std::optional<nucleo::Scambio> ultimo_;
  std::vector<int> serie_;                              // esiti della serie libera
  int rivale_ = 3, ritmo_ = -1, resta_ = 0, fine_ = 0;  // ritmo: -1 da scegliere, 0 a turni, 1 a tempo, 2 a occhio
};
