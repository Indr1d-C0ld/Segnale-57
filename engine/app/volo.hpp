#pragma once
// Il biplano di Louie, come schermata del gioco: il volo a settori o alla cloche, le fotografie, l'album, il rapporto.
// Il volo libero apre tutta la valle, a ogni ora e con ogni vento, e non tocca la campagna.
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "app/parentesi.hpp"
#include "app/valle.hpp"
#include "nucleo/volo.hpp"

class Gioco::Biplano final : public Parentesi {
 public:
  using Parentesi::Parentesi;
  void entra(bool libero);
  const nucleo::Volo* volo() const { return volo_ ? &*volo_ : nullptr; }
  int tappa() const { return tappa_; }
  bool alla_cloche() const { return cloche_; }
  const Valle::Vista& aereo() const { return aereo_; }
  std::size_t album() const { return album_.size(); }

  bool aperta() const override { return tappa_ >= 0; }
  int numero() const override { return 600 + tappa_; }
  const char* brano() const override { return "overhead2"; }
  void premi(Tasto k) override;
  void clic(int px, int py) override;
  bool avanza() override {
    passo();
    return true;
  }
  void disegna(grafica::Tela& t, grafica::Tavolozza& p, float frazione) override;
  void chiudi() override {
    volo_.reset();
    tappa_ = -1;
    album_aperto_ = segue_ = carta_ = false;
  }
  bool a_orologio() const override { return tappa_ == 1 && cloche_; }
  std::optional<InCorso> prova() const override;
  bool frecce() const override { return tappa_ == 1 && cloche_ && !carta_ && !album_aperto_; }
  void rilascia() override { segue_ = false; }
  void sospendi(bool ferma) override;
  const char* ambiente() const override;
  int dove() const override { return g_.libera_ ? 0 : AEROPORTO; }
  void inquadra(Quadro& q) const override;
  void scrivi(std::ostream& f) const override;
  bool leggi(std::istream& f, int versione, const nucleo::Campagna& c, Ripresa& r) override;
  void ricorda() override;
  void raccolte(Annali::Conto& q) const override;

 private:
  static constexpr int AEROPORTO = 21;  // sulla carta: è di Louie
  void decolla(std::uint32_t seme, int atto);
  void lascia(int esito);  // 0: come se niente fosse
  void scrivi_album() const;
  std::string nome_foto(int id) const;
  void fotografa(bool missione);
  int meta() const;
  void comanda(int verso);
  void pilota_automatico(int p);
  void passo();
  std::vector<Voce> voci();
  std::pair<std::string, grafica::Colore> avviso() const;
  void stelle(grafica::Tela& t, int x, int y, int voto) const;
  void mostra_foto(grafica::Tela& t, int x, int y) const;
  void radar(grafica::Tela& t) const;
  void pagina_carta(grafica::Tela& t);
  void pagina_album(grafica::Tela& t);

  std::optional<nucleo::Volo> volo_;
  int tappa_ = -1;                                                          // -1 niente, 0 Louie, 1 in volo, 2 si atterra, 3 il rapporto
  Valle::Vista aereo_, aereo_prima_;                                        // adesso e un passo fa: in mezzo si interpola
  bool cloche_ = false, segue_ = false, rotta_ = false;                     // segue: il mouse tenuto guida l'aereo
  bool carta_ = false, album_aperto_ = false;                               // le due pagine che coprono il volo
  int quota_ = 1, ora_ = 1, vento_ = 0, coda_ = -1, tempo_ = 0, fine_ = 0;  // coda: il prossimo settore, chiesto prima di arrivare
  float velocita_ = 5;
  std::vector<grafica::Colore> polaroid_;  // l'ultima fotografia
  int foto_id_ = -1, polaroid_voto_ = 0, voto_foto_ = 0, foto_t_ = 999, attesa_foto_ = -1;
  std::map<int, int> album_;  // luogo -> voto migliore; resta fra una partita e l'altra
};
