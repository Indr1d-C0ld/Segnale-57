#pragma once
// La fuga dall'ospedale, come schermata del gioco: le corsie, le ronde, il kit da portare fuori. La notte libera non tocca la campagna.
#include <istream>
#include <optional>
#include <string>
#include <vector>

#include "app/corsia.hpp"
#include "app/parentesi.hpp"
#include "nucleo/fuga.hpp"

class Gioco::Ospedale final : public Parentesi {
 public:
  explicit Ospedale(Gioco& g) : Parentesi(g), corsia_(g.a_) {}
  void entra(bool libera);
  const nucleo::Fuga* fuga() const { return fuga_ ? &*fuga_ : nullptr; }

  bool aperta() const override { return fuga_.has_value(); }
  int numero() const override { return 200; }
  const char* brano() const override { return "hospital"; }
  void premi(Tasto k) override;
  void clic(int px, int py) override;
  bool avanza() override {
    corsia_.passo();
    return true;
  }
  void disegna(grafica::Tela& t, grafica::Tavolozza& p, float frazione) override;
  void chiudi() override { fuga_.reset(); }
  std::optional<InCorso> prova() const override;
  void scrivi(std::ostream& f) const override;
  bool leggi(std::istream& f, int versione, const nucleo::Campagna& c, Ripresa& r) override;

 private:
  static std::uint32_t seme(const nucleo::Campagna& c);
  void lascia();
  void vai(int j);
  std::vector<Voce> voci();
  std::string avviso() const;

  Corsia corsia_;
  std::optional<nucleo::Fuga> fuga_;
};
