// Le schermate in fila. L'ospedale è una classe a sé (reparto.hpp); gli altri minigiochi stanno ancora dentro Gioco, e qui hanno
// un adattatore che li fa parlare come gli altri. Portarne uno fuori vuol dire scriverne la classe e cambiare una riga in fondo.
#include "app/gioco.hpp"
#include "app/reparto.hpp"

using namespace nucleo;
using namespace grafica;

struct Gioco::Adattatori {
  struct Base : Schermata {
    Gioco& g;
    explicit Base(Gioco& q) : g(q) {}
  };

  struct Nido final : Base {
    using Base::Base;
    bool aperta() const override { return g.nido_.has_value(); }
    int numero() const override { return 100; }
    const char* brano() const override { return "generic3"; }
    void premi(Tasto k) override { g.premi_nido(k); }
    void clic(int x, int y) override { g.clic_nido(x, y); }
    bool avanza() override {
      g.passo_nido();
      return true;
    }
    void disegna(Tela& t, Tavolozza& p, float f) override { g.disegna_nido(t, p, f); }
    void chiudi() override { g.nido_.reset(); }
    bool a_orologio() const override { return true; }
    std::optional<InCorso> prova() const override {
      const auto& s = g.nido_->stato();
      return voto(Annali::discesa, s.esito == 1, 100. * s.vita / std::max(1, 4 + s.bonus), g.libera_, &*g.nido_, s.esito);
    }
    void scrivi(std::ostream& f) const override {  // la spedizione si salva come elenco di mosse, e si rigioca al caricamento
      f << '\n' << aperta();
      if (!aperta()) return;
      f << ' ' << g.nido_->tempo() << ' ' << g.nido_->mosse().size();
      for (const auto& m : g.nido_->mosse()) f << ' ' << m.tempo << ' ' << m.tipo << ' ' << m.dato;
    }
  };

  struct Corsa final : Base {  // dura dieci secondi: non si salva a metà
    using Base::Base;
    bool aperta() const override { return g.sfida_.has_value(); }
    int numero() const override { return 300; }
    const char* brano() const override { return "ice"; }
    void premi(Tasto k) override { g.premi_sfida(k); }
    bool avanza() override {
      g.passo_sfida();
      return true;
    }
    void disegna(Tela& t, Tavolozza& p, float f) override { g.disegna_sfida(t, p, f); }
    void chiudi() override { g.sfida_.reset(); }
    bool a_orologio() const override { return g.conto_ >= 0; }
    std::optional<InCorso> prova() const override {
      const auto& s = g.sfida_->stato();
      return voto(Annali::sfida, s.esito == 1, 100. * g.sfida_->telemetria().in_fascia / std::max(1, s.tempo), g.libera_, &*g.sfida_,
                  s.esito);
    }
  };

  struct Duello final : Base {
    using Base::Base;
    bool aperta() const override { return g.duello_.has_value(); }
    int numero() const override { return 400; }
    const char* brano() const override { return "fight"; }
    void premi(Tasto k) override { g.premi_duello(k); }
    bool avanza() override {
      g.passo_duello();
      return true;
    }
    void disegna(Tela& t, Tavolozza& p, float) override { g.disegna_duello(t, p); }
    void chiudi() override {
      g.duello_.reset();
      g.azione_.reset();
    }
    bool a_orologio() const override { return g.ritmo_ > 0; }
    std::optional<InCorso> prova() const override {
      const auto& s = g.duello_->stato();
      return voto(Annali::duello, s.esito == 2 ? 2 : s.esito == 1, 100. * s.vita[0] / Lame::VITA, g.libera_, &*g.duello_, s.esito);
    }
    void scrivi(std::ostream& f) const override {
      const int chi = aperta() && !g.libera_ && g.ritmo_ >= 0 ? g.da_bob() ? 2 : 1 : 0;  // 2: con Billy Bob
      f << '\n' << chi;
      if (!chi) return;
      f << ' ' << g.ritmo_ << ' ' << g.resta_ << ' ' << g.duello_->registro().size();
      for (const int m : g.duello_->registro()) f << ' ' << m;
    }
  };

  struct Nettuno final : Base {  // pagine da leggere, non un minigioco: la scena sotto resta viva
    using Base::Base;
    bool aperta() const override { return g.foglietto_ >= 0; }
    int numero() const override { return 900; }
    const char* brano() const override {
      return g.luogo_corrente() == 27 ? "ida" : "generic1";
    }  // la sala di Nettuno, e quello che le gira intorno
    void premi(Tasto k) override { g.premi_nettuno(k); }
    bool avanza() override { return false; }
    void disegna(Tela& t, Tavolozza&, float) override { g.disegna_nettuno(t); }
    void chiudi() override {
      g.foglietto_ = -1;
      g.seguito_nettuno_ = 0;
    }
    bool minigioco() const override { return false; }
  };

  struct Fuoco final : Base {
    using Base::Base;
    bool aperta() const override { return g.capitolo_ >= 0; }
    int numero() const override { return 500 + g.capitolo_; }
    const char* brano() const override { return "generic2"; }
    void premi(Tasto k) override { g.premi_incendio(k); }
    void clic(int x, int y) override { g.clic_incendio(x, y); }
    bool avanza() override {
      g.passo_incendio();
      return true;
    }
    void disegna(Tela& t, Tavolozza& p, float) override { g.disegna_incendio(t, p); }
    void chiudi() override {
      g.fuoco_.reset();
      g.capitolo_ = g.sala_ = -1;
      g.stanza_.arreda(0, 28);
    }
    bool a_orologio() const override { return g.capitolo_ == 2 && g.tempo_reale_; }
    std::optional<InCorso> prova() const override {
      if (!g.fuoco_ || g.capitolo_ != 2) return {};
      const auto& s = g.fuoco_->stato();
      const auto& r = g.fuoco_->cronaca();
      return voto(Annali::incendio, s.esito == 1, 100. * r.a_segno / std::max(1, r.a_segno + r.a_vuoto), g.libera_, &*g.fuoco_, s.esito);
    }
    void scrivi(std::ostream& f) const override {
      const bool si = g.capitolo_ == 2 && !g.libera_;
      f << '\n' << (si ? g.sala_ + 2 : 0);  // 1 casa del Doc, da 2 le stanze del paese
      if (!si) return;
      f << ' ' << g.quaderno_ << ' ' << g.tempo_reale_ << ' ' << g.iniziato_ << ' ' << g.burst_ << ' ' << g.fuoco_->stato().tempo << ' '
        << g.fuoco_->registro().size();
      for (const Ordine& o : g.fuoco_->registro()) f << ' ' << o.tempo << ' ' << o.tipo << ' ' << o.a << ' ' << o.b;
    }
  };

  struct Ricognizione final : Base {
    using Base::Base;
    bool aperta() const override { return g.tappa_ >= 0; }
    int numero() const override { return 600 + g.tappa_; }
    const char* brano() const override { return "overhead2"; }
    void premi(Tasto k) override { g.premi_volo(k); }
    void clic(int x, int y) override { g.clic_volo(x, y); }
    bool avanza() override {
      g.passo_volo();
      return true;
    }
    void disegna(Tela& t, Tavolozza& p, float f) override { g.disegna_volo(t, p, f); }
    void chiudi() override {
      g.volo_.reset();
      g.tappa_ = -1;
      g.album_aperto_ = g.segue_ = false;
    }
    bool a_orologio() const override { return g.tappa_ == 1 && g.cloche_; }
    std::optional<InCorso> prova() const override {
      if (!g.volo_ || g.volo_->libero()) return {};
      const auto& s = g.volo_->stato();
      return voto(Annali::volo, s.esito == 1, 40 + 60. * s.serbatoio / std::max(1, s.capacita), g.libera_, &*g.volo_, s.esito);
    }
    void scrivi(std::ostream& f) const override {
      const bool si = g.tappa_ == 1 && !g.libera_;
      f << '\n' << si;
      if (!si) return;
      f << ' ' << g.cloche_ << ' ' << g.voto_foto_ << ' ' << g.volo_->registro().size();
      for (const int v : g.volo_->registro()) f << ' ' << v;
    }
  };

  struct Convoglio final : Base {
    using Base::Base;
    bool aperta() const override { return g.schiera_ >= 0; }
    int numero() const override { return 700 + g.schiera_; }
    const char* brano() const override { return "military"; }
    void premi(Tasto k) override { g.premi_fronte(k); }
    void clic(int x, int y) override { g.clic_fronte(x, y); }
    bool avanza() override {
      g.passo_fronte();
      return true;
    }
    void disegna(Tela& t, Tavolozza& p, float) override { g.disegna_fronte(t, p); }
    void chiudi() override {
      g.fronte_.reset();
      g.schiera_ = -1;
      g.album_aperto_ = false;
    }
    bool a_orologio() const override { return g.schiera_ == 1 && g.a_tempo_; }
    std::optional<InCorso> prova() const override {
      if (!g.fronte_ || g.schiera_ < 1) return {};
      const auto& s = g.fronte_->stato();
      return voto(Annali::convoglio,
                  s.esito == CONVOGLIO_SALVO    ? 1
                  : s.esito == CONVOGLIO_FERITO ? 2
                                                : 0,
                  100. * (s.corazza[0] + s.corazza[1] + s.corazza[2]) / (3 * Fronte::CORAZZA), g.libera_, &*g.fronte_, s.esito);
    }
    void scrivi(std::ostream& f) const override {
      const bool si = g.schiera_ == 1 && !g.libera_ && !g.fronte_->stato().esito;
      f << '\n' << si;
      if (!si) return;
      f << ' ' << g.a_tempo_ << ' ' << g.fronte_->registro().size();
      for (const int o : g.fronte_->registro()) f << ' ' << o;
    }
  };

  struct Ritorno final : Base {
    using Base::Base;
    bool aperta() const override { return g.rientro_ >= 0; }
    int numero() const override { return 800 + g.rientro_; }
    const char* brano() const override { return "overhead2"; }
    void premi(Tasto k) override { g.premi_ritorno(k); }
    void clic(int x, int y) override { g.clic_ritorno(x, y); }
    bool avanza() override {
      g.passo_ritorno();
      return true;
    }
    void disegna(Tela& t, Tavolozza& p, float f) override { g.disegna_ritorno(t, p, f); }
    void chiudi() override {
      g.soccorso_.reset();
      g.rientro_ = -1;
      g.album_aperto_ = false;
      g.via_.clear();
      g.meta_ritorno_.reset();
    }
    bool a_orologio() const override { return g.rientro_ == 1 && g.a_tempo_; }
    std::optional<InCorso> prova() const override {
      if (!g.soccorso_ || g.rientro_ < 1) return {};
      const auto& s = g.soccorso_->stato();
      return voto(Annali::soccorso, s.esito == SOCCORSO_RIUSCITO, 20. * s.salute + 40. * (Soccorso::PASSI - s.turno) / Soccorso::PASSI,
                  g.libera_, &*g.soccorso_, s.esito);
    }
    void scrivi(std::ostream& f) const override {
      const bool si = g.rientro_ == 1 && !g.libera_ && !g.soccorso_->stato().esito;
      f << '\n' << si;
      if (!si) return;
      f << ' ' << g.a_tempo_ << ' ' << g.soccorso_->registro().size();
      for (const int o : g.soccorso_->registro()) f << ' ' << o;
    }
  };
};

Gioco::~Gioco() = default;

// L'ordine è anche quello delle righe nel salvataggio: chi arriva dopo si mette in fondo
void Gioco::monta_schermate() {
  using A = Adattatori;
  const auto metti = [this]<class C>(std::unique_ptr<C> s) {
    C* q = s.get();
    schermate_.push_back(std::move(s));
    return q;
  };
  metti(std::make_unique<A::Nido>(*this));
  ospedale_ = metti(std::make_unique<Ospedale>(*this));
  metti(std::make_unique<A::Corsa>(*this));
  metti(std::make_unique<A::Duello>(*this));
  metti(std::make_unique<A::Nettuno>(*this));
  metti(std::make_unique<A::Fuoco>(*this));
  metti(std::make_unique<A::Ricognizione>(*this));
  metti(std::make_unique<A::Convoglio>(*this));
  metti(std::make_unique<A::Ritorno>(*this));
}

Schermata* Gioco::davanti() const {
  for (const auto& s : schermate_)
    if (s->aperta()) return s.get();
  return nullptr;
}

int Gioco::aperte() const {
  return static_cast<int>(std::count_if(schermate_.begin(), schermate_.end(), [](const auto& s) { return s->aperta(); }));
}
bool Gioco::in_minigioco() const {
  const auto* s = davanti();
  return s && s->minigioco();
}
bool Gioco::a_orologio() const {
  const auto* s = pausa_ ? nullptr : davanti();
  return s && s->a_orologio();
}
std::optional<Schermata::InCorso> Gioco::prova_in_corso() const {
  const auto* s = davanti();
  return s ? s->prova() : std::nullopt;
}
const Fuga* Gioco::fuga() const { return ospedale_->fuga(); }
