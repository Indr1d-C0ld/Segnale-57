#pragma once
// La strada del ritorno, come schermata del gioco: si parte dal furgone, si raggiunge il contatto rimasto fuori, lo si riporta indietro.
// Il soccorso libero non tocca la campagna, ma le firme sul sedile sì: restano fra una partita e l'altra.
#include <array>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "app/parentesi.hpp"
#include "app/pista.hpp"
#include "nucleo/soccorso.hpp"

class Gioco::Ritorno final : public Parentesi {
 public:
  explicit Ritorno(Gioco& g) : Parentesi(g), pista_(g.a_, g.valle_) {}
  void entra(bool libero);
  const nucleo::Soccorso* soccorso() const { return soccorso_ ? &*soccorso_ : nullptr; }
  int rientro() const { return rientro_; }
  bool a_tempo() const { return a_tempo_; }

  bool aperta() const override { return rientro_ >= 0; }
  int numero() const override { return 800 + rientro_; }
  const char* brano() const override { return "overhead2"; }
  void premi(Tasto k) override;
  void clic(int px, int py) override;
  bool avanza() override {
    passo();
    return true;
  }
  void disegna(grafica::Tela& t, grafica::Tavolozza& p, float frazione) override;
  void chiudi() override {
    soccorso_.reset();
    rientro_ = -1;
    firme_aperte_ = false;
    via_.clear();
    meta_.reset();
  }
  bool a_orologio() const override { return rientro_ == 1 && a_tempo_; }
  std::optional<InCorso> prova() const override;
  bool frecce() const override { return rientro_ == 1 && !firme_aperte_; }
  void sospendi(bool ferma) override;
  int dove() const override;
  void scrivi(std::ostream& f) const override;
  bool leggi(std::istream& f, int versione, const nucleo::Campagna& c, Ripresa& r) override;
  void ricorda() override;
  void raccolte(Annali::Conto& q) const override;

 private:
  struct Firma {
    int uscite = 0, salvi = 0, illesi = 0, record = 0, razzi = 0, ferite = 0;
  };
  static nucleo::Soccorso chiamata(const nucleo::Campagna& c);
  void prepara();
  void parti(bool a_tempo);
  void lascia(int esito);  // 0: come se niente fosse
  void segna_firme();
  bool ordina(int o);
  int verso() const;  // il passo verso il posto cliccato, -1 se non conviene
  void passo();
  std::vector<Voce> voci();
  std::pair<std::string, grafica::Colore> avviso() const;
  void pagina_firme(grafica::Tela& t);

  Pista pista_;
  std::optional<nucleo::Soccorso> soccorso_;
  int rientro_ = -1;  // -1 niente, 0 prima di partire, 1 si corre, 2 il furgone riparte, 3 il rapporto
  bool a_tempo_ = false, guida_ = false, firme_aperte_ = false;
  int mancano_ = 0;                    // passi di gioco al prossimo passo del Doc, in tempo reale
  std::vector<int> via_;               // la via consigliata, dal prossimo passo
  std::optional<nucleo::Posto> meta_;  // il posto cliccato
  int tenuto_t_ = 0;                   // da quanto è premuta una freccia, a passi
  int tempo_ = 0;                      // passi mostrati, per le figure che si muovono da sole
  int detto_t_ = 0;                    // quanto resta la battuta di chi si è appena raggiunto
  std::array<int, 6> scelte_{};        // soccorso libero: zona, contatto, formiche, ora, tempesta, pellicola
  std::array<Firma, 5> firme_{};       // una per contatto
};
