#pragma once
// La stanza in fiamme, come schermata del gioco: la pietra di Biff, il filmato, la lotta col fuoco a turni o in tempo reale, il rapporto.
// La serie libera ha sei allarmi e non tocca la campagna; dal centralino del paese si entra negli incendi di quartiere.
#include <array>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "app/parentesi.hpp"
#include "nucleo/incendio.hpp"

class Gioco::Fuoco final : public Parentesi {
 public:
  using Parentesi::Parentesi;
  void entra(bool libero, int allarme = 0);
  void entra_sala();  // un incendio di quartiere, dal centralino
  const nucleo::Incendio* incendio() const { return fuoco_ ? &*fuoco_ : nullptr; }
  int capitolo() const { return capitolo_; }
  int sala() const { return sala_; }

  bool aperta() const override { return capitolo_ >= 0; }
  int numero() const override { return 500 + capitolo_; }
  const char* brano() const override { return "generic2"; }
  void premi(Tasto k) override;
  void clic(int px, int py) override;
  bool avanza() override {
    passo();
    return true;
  }
  void disegna(grafica::Tela& t, grafica::Tavolozza& p, float frazione) override;
  void chiudi() override;
  bool a_orologio() const override { return capitolo_ == 2 && tempo_reale_; }
  std::optional<InCorso> prova() const override;
  bool frecce() const override { return capitolo_ == 2 && mira_libera_ && !fuoco_->stato().esito; }
  void sospendi(bool ferma) override;
  const char* ambiente() const override;
  int dove() const override;
  void inquadra(Quadro& q) const override;
  void scrivi(std::ostream& f) const override;
  bool leggi(std::istream& f, int versione, const nucleo::Campagna& c, Ripresa& r) override;

 private:
  void accendi(std::uint32_t seme, int focolai, int pianta = 0, bool isolata = false);
  void lascia(int esito);  // 0: come se niente fosse
  void ordina(int tipo, int a = 0, int b = 0);
  void salta_filmato();
  void passo();
  const char* cosa_brucia(int zona) const;
  std::pair<std::string, grafica::Colore> avviso() const;
  std::vector<Voce> voci();

  std::optional<nucleo::Incendio> fuoco_;
  int capitolo_ = -1;       // -1 niente, 0 Biff con la pietra, 1 il filmato, 2 si combatte
  int sala_ = -1;           // quale stanza del paese, -1 se è casa del Doc o la serie libera
  std::vector<int> serie_;  // esiti della serie libera
  int film_q_ = 0, film_t_ = 0, allarme_ = 0, fine_ = 0;
  int burst_ = 0, scosse_viste_ = 0;  // burst: passi che mancano alla fine del turno
  bool quaderno_ = false, tempo_reale_ = false, mira_libera_ = false, iniziato_ = false;
  int gx_ = 160, gy_ = 180, gvx_ = 0, gvy_ = 0, mira_x_ = 0, mira_y_ = 0;  // la mano, in pixel originali, e l'ultimo posto del mouse
};
