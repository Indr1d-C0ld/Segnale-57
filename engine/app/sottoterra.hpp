#pragma once
// La spedizione nel nido, come schermata del gioco: due livelli, la regina, il ritorno contro il tempo.
#include <optional>
#include <string>
#include <vector>

#include "app/formicaio.hpp"
#include "app/parentesi.hpp"
#include "nucleo/discesa.hpp"

class Gioco::Nido final : public Parentesi {
 public:
  explicit Nido(Gioco& g) : Parentesi(g), formicaio_(g.a_) {}
  void entra();
  const nucleo::Discesa* discesa() const { return discesa_ ? &*discesa_ : nullptr; }

  bool aperta() const override { return discesa_.has_value(); }
  int numero() const override { return 100; }
  const char* brano() const override { return "generic3"; }
  void premi(Tasto k) override;
  void clic(int px, int py) override;
  bool avanza() override {
    passo();
    return true;
  }
  void disegna(grafica::Tela& t, grafica::Tavolozza& p, float frazione) override;
  void chiudi() override {
    discesa_.reset();
    carta_ = false;
  }
  bool a_orologio() const override { return true; }
  std::optional<InCorso> prova() const override;
  bool frecce() const override { return true; }
  void sospendi(bool ferma) override;
  void scrivi(std::ostream& f) const override;
  bool leggi(std::istream& f, int versione, const nucleo::Campagna& c, Ripresa& r) override;

 private:
  nucleo::Discesa spedizione(const nucleo::Campagna& c) const;
  void mostra();
  void lascia();
  void spara();
  void usa();
  void passo();
  std::vector<Voce> voci();
  std::string avviso() const;
  void quadro(grafica::Tela& t);
  void carta(grafica::Tela& t);

  Formicaio formicaio_;
  std::optional<nucleo::Discesa> discesa_;
  bool carta_ = false;
  int passi_meta_ = 0;
};
