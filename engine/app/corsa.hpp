#pragma once
// Il rettilineo contro Ice, come schermata del gioco: partenza, sterzo, radio, telemetria. Dura dieci secondi: non si salva a metà.
// La serie libera non tocca la campagna.
#include <optional>
#include <string>
#include <vector>

#include "app/parentesi.hpp"
#include "app/strada.hpp"
#include "nucleo/sfida.hpp"

class Gioco::Rettilineo final : public Parentesi {
 public:
  explicit Rettilineo(Gioco& g) : Parentesi(g), strada_(g.a_) {}
  void entra(bool libera, int giro = 0);
  const nucleo::Sfida* sfida() const { return sfida_ ? &*sfida_ : nullptr; }

  bool aperta() const override { return sfida_.has_value(); }
  int numero() const override { return 300; }
  const char* brano() const override { return "ice"; }
  void premi(Tasto k) override;
  bool avanza() override {
    passo();
    return true;
  }
  void disegna(grafica::Tela& t, grafica::Tavolozza& p, float frazione) override;
  void chiudi() override { sfida_.reset(); }
  bool a_orologio() const override { return conto_ >= 0; }
  std::optional<InCorso> prova() const override;
  bool frecce() const override { return !sfida_->stato().esito && conto_ >= 0; }
  void rilascia() override { sterzo_ = 0; }
  void sospendi(bool ferma) override;
  int motore() const override;

 private:
  void lascia();
  void parti();
  void passo();
  std::vector<int> passate() const;  // com'è andata le altre volte
  std::string voce_ice() const;
  std::vector<Voce> voci();

  Strada strada_;
  std::optional<nucleo::Sfida> sfida_;
  std::vector<int> serie_;                   // esiti della serie libera
  int conto_ = -1, colpo_ = 0, sterzo_ = 0;  // -1 prima di accettare, poi il conto alla partenza; tocco breve; mouse tenuto
  bool freno_ = false;
};
