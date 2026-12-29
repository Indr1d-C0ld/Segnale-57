#pragma once
// La fuga dall'ospedale, come schermata del gioco: tiene la partita e il suo disegno, e a Gioco chiede solo quello che è di tutti
// (testi, bottoni, suoni, la campagna). È il modello per gli altri minigiochi, che per ora stanno ancora in Gioco.
#include <istream>
#include <optional>
#include <string>
#include <vector>

#include "app/corsia.hpp"
#include "app/gioco.hpp"

class Gioco::Ospedale final : public Schermata {
 public:
  explicit Ospedale(Gioco& g) : g_(g), corsia_(g.a_) {}
  void entra(bool libera);
  void riprendi(std::optional<nucleo::Fuga> f);                                                      // da un salvataggio
  static bool leggi(std::istream& f, const nucleo::Campagna& c, std::optional<nucleo::Fuga>& fuga);  // falso se la riga non sta in piedi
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

 private:
  static std::uint32_t seme(const nucleo::Campagna& c);
  void lascia();
  void muovi(int j);
  void salva();
  void carica();
  std::vector<Voce> voci();
  std::string avviso() const;
  const char* T(const char* it, const char* en) const { return g_.T(it, en); }

  Gioco& g_;
  Corsia corsia_;
  std::optional<nucleo::Fuga> fuga_;
};
