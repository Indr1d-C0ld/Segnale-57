#pragma once
// Il fronte di sabbia, come schermata del gioco: si schierano i carri, si danno otto ordini, passa il convoglio, si legge il rapporto.
// Il convoglio libero non tocca la campagna, ma il ruolino dei nove carri sì: resta fra una partita e l'altra.
#include <algorithm>
#include <array>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "app/campo.hpp"
#include "app/parentesi.hpp"
#include "nucleo/fronte.hpp"

class Gioco::Convoglio final : public Parentesi {
 public:
  explicit Convoglio(Gioco& g) : Parentesi(g), campo_(g.a_, g.valle_) {}
  void entra(bool libero);
  const nucleo::Fronte* fronte() const { return fronte_ ? &*fronte_ : nullptr; }
  int schieramento() const { return schiera_; }
  bool a_tempo() const { return a_tempo_; }

  bool aperta() const override { return schiera_ >= 0; }
  int numero() const override { return 700 + schiera_; }
  const char* brano() const override { return "military"; }
  void premi(Tasto k) override;
  void clic(int px, int py) override;
  bool avanza() override {
    passo();
    return true;
  }
  void disegna(grafica::Tela& t, grafica::Tavolozza& p, float frazione) override;
  void chiudi() override {
    fronte_.reset();
    schiera_ = -1;
    ruolino_aperto_ = false;
  }
  bool a_orologio() const override { return schiera_ == 1 && a_tempo_; }
  std::optional<InCorso> prova() const override;
  void muovi(int px, int py) override;
  void sospendi(bool ferma) override;
  const char* ambiente() const override { return schiera_ == 1 && !g_.pausa_ && !ruolino_aperto_ ? "suono/tankidle" : nullptr; }
  int dove() const override;
  void scrivi(std::ostream& f) const override;
  bool leggi(std::istream& f, int versione, const nucleo::Campagna& c, Ripresa& r) override;
  void ricorda() override;
  void raccolte(Annali::Conto& q) const override;

 private:
  struct Ruolino {
    int battaglie = 0, uccise = 0, morsi = 0, perduti = 0, intatti = 0;
  };
  static nucleo::Fronte battaglia(const nucleo::Campagna& c);
  static int fila(int py) { return std::clamp((py - Campo::fila(0) + 69) / 138, 0, 2); }  // la linea a quell'altezza
  std::string nome_carro(int i, int prima = 0) const;  // prima: 1 per il nome che aveva quando è andato perduto
  void prepara();
  void schiera(bool a_tempo);
  void lascia(int esito);  // 0: come se niente fosse
  void segna_ruolino();
  void ordina(int o);
  void passo();
  std::vector<Voce> voci();
  std::pair<std::string, grafica::Colore> avviso() const;
  void pagina_ruolino(grafica::Tela& t);

  Campo campo_;
  std::optional<nucleo::Fronte> fronte_;
  int schiera_ = -1;  // -1 niente, 0 prima di partire, 1 si combatte, 2 passa il convoglio, 3 il rapporto
  bool a_tempo_ = false, dal_cielo_ = false, guida_ = false, ruolino_aperto_ = false;
  int fila_ = 1, mancano_ = 0, suggerito_ = -1, al_meglio_ = 3;
  std::array<int, 5> scelte_{};       // convoglio libero: zona, jet, tempesta, ora, pellicola
  std::array<Ruolino, 9> ruolino_{};  // tre carri per zona
};
