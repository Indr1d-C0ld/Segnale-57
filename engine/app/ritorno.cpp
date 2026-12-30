// La strada del ritorno: si parte dal furgone, si raggiunge il contatto rimasto fuori, lo si riporta indietro.
// Ognuno dei cinque ha il suo guaio, il suo modo di aiutare e la sua firma sul sedile, che resta fra una partita e l'altra.
#include <algorithm>
#include <cmath>
#include <sstream>

#include "app/ritorno.hpp"
#include "nucleo/utile.hpp"

using namespace nucleo;
using namespace grafica;

namespace {
constexpr int BATTITO = 8;  // passi di gioco per ogni passo del Doc, in tempo reale
struct Rimasto {
  const char *nome, *guaio_it, *guaio_en, *dono_it, *dono_en, *vista_it, *vista_en, *bene_it, *bene_en, *male_it, *male_en;
};
constexpr std::array<Rimasto, 5> RIMASTI{{
    {"Dusty", "Il furgone di KBUG ha l’antenna tranciata. Dusty trasmette ancora, a bassa voce, dal sedile di dietro.",
     "The KBUG van lost its antenna. Dusty is still on the air, whispering from the back seat.",
     "Quando la raggiungi, la portante della radio stordisce le formiche per cinque passi.",
     "Once you reach Dusty, the radio carrier stuns the ants for five steps.", "«Alzo la portante. Non sentiranno altro. Corri!»",
     "“Carrier’s up. They can’t hear a thing. Run!”", "«Siamo di nuovo in onda. Titolo di stasera: il Doc guida malissimo.»",
     "“We’re back on the air. Tonight’s headline: Doc is a terrible driver.”",
     "Sulla frequenza di KBUG resta solo un fruscio. Poi qualcuno, lontano, riprende a parlare.",
     "Only static on the KBUG frequency. Then, far away, someone starts talking again."},
    {"Louie", "Il biplano ha una ruota nella sabbia. Louie ha giurato di non lasciarlo alle formiche.",
     "The biplane has a wheel in the sand. Louie swore not to leave it to the ants.",
     "Quando lo raggiungi, ti passa un razzo in più dal cruscotto dell’aereo.",
     "Once you reach Louie, you get an extra flare from the plane’s dashboard.",
     "«Nel cruscotto c’era un razzo del ’44. Se funziona, bene. Se no, corri.»",
     "“There was a ’44 flare in the dash. If it works, great. If not, run.”", "«Domani torno a prendere l’aereo. Tu porta il caffè.»",
     "“Tomorrow I’m coming back for the plane. You bring coffee.”",
     "All’alba la ruota è ancora nella sabbia. Louie arriva a piedi, con l’elica sottobraccio.",
     "At dawn the wheel is still in the sand. Louie walks in, propeller under one arm."},
    {"Ken", "La volante è ferma di traverso, coi lampeggianti accesi. Ken tiene indietro lo sciame con una sedia pieghevole.",
     "The patrol car sits sideways, lights flashing. Ken is holding the swarm back with a folding chair.",
     "Quando lo raggiungi, ti copre le spalle: il primo morso non conta.",
     "Once you reach Ken, your back is covered: the first bite doesn’t count.", "«Stai davanti, Doc. La prima che si avvicina è mia.»",
     "“You take point, Doc. The first one that gets close is mine.”", "«Verbale: due persone, un furgone, nessuna multa. Per stavolta.»",
     "“For the record: two people, one truck, no ticket. This time.”",
     "I lampeggianti girano ancora sulla strada vuota. Ken rientra a mezzanotte, senza cappello.",
     "The lights still turn on the empty road. Ken gets back at midnight, without the hat."},
    {"Biff", "Biff è tornato per il generatore. Adesso ci è salito sopra e fa segnali con una torcia.",
     "Biff went back for the generator. Now he’s standing on it, signaling with a flashlight.",
     "Quando lo raggiungi, accende i fari: le formiche perdono la pista e vedono la metà.",
     "Once you reach Biff, the lights come on: the ants lose your trail and see half as far.",
     "«Chiudi gli occhi, Doc. Tre, due, uno, luce!»", "“Shut your eyes, Doc. Three, two, one, light!”",
     "«Il generatore pesa troppo. Però ho preso la torcia buona.»", "“The generator was too heavy. But I got the good flashlight.”",
     "Il generatore continua a girare da solo fino a notte fonda. Biff segue la sua luce e torna a casa.",
     "The generator runs on alone deep into the night. Biff follows its light home."},
    {"Wells", "Le casse dei campioni non entravano in macchina. Wells è rimasto a fare la guardia al barattolo che pulsa.",
     "The sample crates didn’t fit in the car. Wells stayed behind to guard the jar that beats.",
     "Quando lo raggiungi, rompe una fiala di feromone che le attira per dieci passi. I razzi durano di più.",
     "Once you reach Wells, a pheromone vial breaks open and draws them for ten steps. Your flares last longer too.",
     "«Feromone d’allarme. Non respirare e non fare domande.»", "“Alarm pheromone. Don’t breathe and don’t ask.”",
     "«Il campione è rimasto calmo per tutto il viaggio. Il mio polso, no.»", "“The specimen stayed calm the whole way. My pulse didn’t.”",
     "Le casse sono vuote, il barattolo no. Wells rientra a piedi e non vuole parlarne.",
     "The crates are empty, the jar is not. Wells walks back and won’t talk about it."},
}};
}  // namespace

// ---- Entrata e uscita ----------------------------------------------------------------------------------------------

Soccorso Gioco::Ritorno::chiamata(const Campagna& c) {  // seme e contatto vengono dalla pellicola e dal giorno
  const Stato& s = c.stato();
  const Breccia& b = *c.incursione();
  return Soccorso((s.seme + static_cast<std::uint32_t>(s.giorno) * 7919u) % 1000000u, b.zona, b.chi);
}

void Gioco::Ritorno::entra(bool libero) {
  if (!libero && !g_.c_.soccorso()) return;
  g_.libera_ = libero;
  g_.pausa_ = firme_aperte_ = false;
  g_.vista_ = Vista::scena;
  g_.scelta_ = 0;
  rientro_ = 0;
  a_tempo_ = false;
  via_.clear();
  meta_.reset();
  g_.tenuti_.clear();
  if (!libero) {
    g_.suoni_.push_back("suono/elbell");
    return;
  }
  ++g_.libere_;
  const int s = static_cast<int>((g_.c_.stato().seme * 1664525u + static_cast<std::uint32_t>(g_.libere_) * 977u) % 1000000u);
  scelte_ = {s % 3, s % 5, 4, Valle::giorno, 0, s};
  prepara();
}

void Gioco::Ritorno::prepara() {
  const auto& q = scelte_;
  soccorso_.emplace(static_cast<std::uint32_t>(q[5]), q[0], q[1], q[2]);
  pista_.riparti(*soccorso_);
}

void Gioco::Ritorno::parti(bool a_tempo) {
  if (!g_.libera_) {
    soccorso_.emplace(chiamata(g_.c_));
    pista_.riparti(*soccorso_);
  }
  a_tempo_ = a_tempo;
  rientro_ = 1;
  mancano_ = BATTITO * 3;
  g_.scelta_ = 0;
  guida_ = false;
  via_.clear();
  meta_.reset();
  detto_t_ = 0;
  g_.tenuti_.clear();
  g_.suoni_.push_back("suono/click");
}

void Gioco::Ritorno::lascia(int esito) {
  if (esito && soccorso_ && rientro_ == 1) segna_firme();  // anche chi rinuncia finisce nel registro
  soccorso_.reset();
  rientro_ = -1;
  g_.pausa_ = firme_aperte_ = false;
  g_.scelta_ = 0;
  via_.clear();
  meta_.reset();
  g_.tenuti_.clear();
  if (!std::exchange(g_.libera_, false) && esito) g_.scegli(esito);
}

// ---- Le firme sul sedile -------------------------------------------------------------------------------------------

void Gioco::Ritorno::segna_firme() {
  const Stato_soccorso& s = soccorso_->stato();
  Firma& f = firme_[u(soccorso_->chi())];
  ++f.uscite;
  f.razzi += static_cast<int>(soccorso_->cronaca().lanci.size());
  f.ferite += static_cast<int>(soccorso_->cronaca().ferite.size());
  if (s.esito == SOCCORSO_RIUSCITO) {
    ++f.salvi;
    f.illesi += s.salute == 3;
    if (!f.record || s.turno < f.record) f.record = s.turno;
  }
  if (g_.file_.empty()) return;
  std::ostringstream o;
  o << "firme57 1\n";
  for (const Firma& q : firme_)
    o << q.uscite << ' ' << q.salvi << ' ' << q.illesi << ' ' << q.record << ' ' << q.razzi << ' ' << q.ferite << '\n';
  g_.scrivi_resto(g_.file_ + ".firme", o.str());
}

void Gioco::Ritorno::raccolte(Annali::Conto& q) const {
  for (const Firma& f : firme_) q["firme"] += f.salvi > 0;
}

void Gioco::Ritorno::ricorda() {
  if (!g_.file_.empty())
    g_.leggi_resto(g_.file_ + ".firme", {"firme sul sedile", "seat signatures"}, [this](const std::string& s) {
      std::istringstream f(s);
      std::string firma;
      int versione = 0;
      if (!(f >> firma >> versione) || firma != "firme57" || versione != 1) return false;
      std::array<Firma, 5> lette;
      for (Firma& q : lette)
        for (int* v : {&q.uscite, &q.salvi, &q.illesi, &q.record, &q.razzi, &q.ferite})
          if (!(f >> *v) || *v < 0 || *v > 100000000) return false;
      firme_ = lette;
      return true;
    });
}

// ---- Annali e salvataggio ------------------------------------------------------------------------------------------

std::optional<Schermata::InCorso> Gioco::Ritorno::prova() const {
  if (!soccorso_ || rientro_ < 1) return {};
  const auto& s = soccorso_->stato();
  return voto(Annali::soccorso, s.esito == SOCCORSO_RIUSCITO, 20. * s.salute + 40. * (Soccorso::PASSI - s.turno) / Soccorso::PASSI,
              g_.libera_, &*soccorso_, s.esito);
}

void Gioco::Ritorno::scrivi(std::ostream& f) const {
  const bool si = rientro_ == 1 && !g_.libera_ && !soccorso_->stato().esito;
  f << '\n' << si;
  if (!si) return;
  f << ' ' << a_tempo_ << ' ' << soccorso_->registro().size();
  for (const int o : soccorso_->registro()) f << ' ' << o;
}

bool Gioco::Ritorno::leggi(std::istream& f, int versione, const Campagna& c, Ripresa& r) {
  int si = 0, a_tempo = 0;
  std::size_t quanti = 0;
  if (versione < 8) return true;
  if (!(f >> si)) return false;
  if (!si) return true;
  if (!c.soccorso() || !(f >> a_tempo >> quanti) || quanti > static_cast<std::size_t>(Soccorso::PASSI)) return false;
  std::vector<int> passi(quanti);
  for (int& o : passi)
    if (!(f >> o)) return false;
  Soccorso q = chiamata(c);
  if (!q.ripeti(passi) || q.stato().esito) return false;
  r = [this, q, a_tempo] {
    parti(a_tempo);
    soccorso_ = q;
    pista_.riparti(*soccorso_);
    g_.pausa_ = true;
  };
  return true;
}

// ---- La corsa ------------------------------------------------------------------------------------------------------

int Gioco::Ritorno::dove() const { return !g_.libera_ && g_.c_.incursione() ? LUOGO_DISTRETTO[u(g_.c_.incursione()->zona)] : 0; }

void Gioco::Ritorno::sospendi(bool ferma) {
  if (!ferma || rientro_ != 1 || !a_tempo_ || soccorso_->stato().esito) return;
  g_.pausa_ = true;
  g_.scelta_ = 0;
}

bool Gioco::Ritorno::ordina(int o) {
  if (rientro_ != 1 || g_.pausa_ || soccorso_->stato().esito) return false;
  pista_.affretta();
  if (!soccorso_->posso(o)) {
    g_.suoni_.push_back("suono/tick");
    return false;
  }
  const Stato_soccorso prima = soccorso_->stato();
  soccorso_->ordina(o);
  const Stato_soccorso& s = soccorso_->stato();
  pista_.ordine(prima, *soccorso_, a_tempo_ ? BATTITO : Pista::DURATA);
  mancano_ = BATTITO;
  if (!via_.empty() && via_.front() == o) via_.erase(via_.begin());
  else via_.clear();
  if (o == Soccorso::RAZZO) g_.suoni_.push_back("suono/wooosh");
  if (s.insieme && !prima.insieme) {
    detto_t_ = 110;
    g_.suoni_.push_back("suono/elbell");
    meta_.reset();
  }
  if (s.salute < prima.salute || (prima.copertura && !s.copertura)) {
    g_.suoni_.push_back(s.salute < prima.salute ? "suono/hurt1" : "suono/met");
    meta_.reset();
  }
  for (int i = 0; i < s.quante; ++i)
    if (s.formiche[u(i)].aggancio && !prima.formiche[u(i)].aggancio) {
      g_.suoni_.push_back("suono/ants");
      break;
    }
  return true;
}

// Chi clicca indica un posto: il Doc ci va da solo, un passo alla volta, e si ferma se il prossimo fa male
int Gioco::Ritorno::verso() const {
  if (!meta_) return -1;
  const Posto p = soccorso_->stato().doc;
  const int x = meta_->x - p.x, y = meta_->y - p.y;
  const int a = std::abs(x) >= 6 ? (x > 0 ? 1 : 3) : -1, b = std::abs(y) >= 6 ? (y > 0 ? 2 : 0) : -1;
  const int primo = std::abs(x) >= std::abs(y) ? a : b, secondo = primo == a ? b : a;
  for (const int o : {primo, secondo})
    if (o >= 0 && soccorso_->posso(o) && !soccorso_->rischio(o)) return o;
  return -1;
}

void Gioco::Ritorno::passo() {
  if (rientro_ == 0 && !g_.libera_) {
    g_.scena_.passo(g_.quadro());
    return;
  }
  if (g_.pausa_ || firme_aperte_) return;
  if (detto_t_) --detto_t_;
  pista_.passo(g_.suoni_);
  ++tempo_;
  if (rientro_ == 1 && !pista_.occupato()) {
    if (const int e = soccorso_->stato().esito) {
      segna_firme();
      rientro_ = 2;
      pista_.chiudi(e == SOCCORSO_RIUSCITO);
      g_.suoni_.push_back(e == SOCCORSO_RIUSCITO ? "suono/elbell" : "suono/ants");
      return;
    }
    if (guida_ && via_.empty() && (!a_tempo_ || soccorso_->stato().turno % 3 == 0)) via_ = soccorso_->piano();
    if (a_tempo_) {  // in tempo reale chi non cammina resta fermo, e loro no
      if (--mancano_ > 0) return;
      const int v = !g_.tenuti_.empty() ? g_.tenuti_.back() : verso();
      if (v < 0) meta_.reset();
      ordina(v >= 0 && soccorso_->posso(v) ? v : int{Soccorso::FERMO});
    } else if (!g_.tenuti_.empty() && ++tenuto_t_ > 9) {  // il tasto tenuto continua a camminare, ma non addosso a una formica
      if (const int v = g_.tenuti_.back(); soccorso_->posso(v) && !soccorso_->rischio(v)) ordina(v);
    } else if (meta_) {
      if (const int v = verso(); v >= 0) ordina(v);
      else meta_.reset();
    }
  } else if (rientro_ == 1 && a_tempo_) mancano_ = 1;
  else if (rientro_ == 2 && pista_.chiuso()) {
    rientro_ = 3;
    g_.scelta_ = 0;
  }
}

std::vector<Gioco::Voce> Gioco::Ritorno::voci() {
  std::vector<Voce> v;
  const auto metti = [&](std::string s, std::function<void()> f, Colore c = CREMA) { v.push_back({std::move(s), "", std::move(f), c}); };
  const auto altra = [this] {
    scelte_[5] = static_cast<int>((static_cast<std::uint32_t>(scelte_[5]) * 1664525u + 1013u) % 1000000u);
    prepara();
  };
  if (rientro_ == 0) {
    if (g_.libera_) {
      auto& q = scelte_;
      const auto gira = [this](std::size_t k, int modulo, int da = 0) {
        return [this, k, modulo, da] {
          scelte_[k] = da + (scelte_[k] - da + 1) % modulo;
          prepara();
          g_.suoni_.push_back("suono/click");
        };
      };
      metti(T("Zona: ", "Area: ") + g_.area(q[0]), gira(0, 3));
      metti(std::string(T("Da salvare: ", "To rescue: ")) + RIMASTI[u(q[1])].nome, gira(1, 5));
      metti(T("Formiche: ", "Ants: ") + n(q[2]), gira(2, 5, 2));
      metti(std::string(T("Ora: ", "Time: ")) + std::array{T("alba", "dawn"), T("giorno", "day"), T("tramonto", "sunset"),
                                                           T("notte, con la torcia", "night, with a flashlight")}[u(q[3])],
            gira(3, 4));
      metti(std::string(T("Tempo: ", "Weather: ")) + (q[4] ? T("tempesta di sabbia", "sandstorm") : T("sereno", "clear")), gira(4, 2));
      metti(T("Altra pellicola: ", "Another reel: ") + n(q[5]), [this, altra] {
        altra();
        g_.suoni_.push_back("suono/click");
      });
    }
    metti(
        T("Parti · a passi: loro si muovono quando ti muovi tu", "Go · step by step: they move when you do"), [this] { parti(false); },
        AMBRA);
    metti(T("Parti · in tempo reale: tieni premute le frecce", "Go · real time: hold the arrow keys"), [this] { parti(true); }, AMBRA);
    metti(g_.libera_ ? T("Indietro", "Back") : T("Torna al distretto", "Back to the district"), [this] { lascia(0); });
    return v;
  }
  if (rientro_ == 3) {
    if (g_.libera_) {
      metti(T("Rifai la stessa strada", "Retry the same road"), [this] {
        prepara();
        parti(a_tempo_);
      });
      metti(T("Altro soccorso", "Another rescue"), [this, altra] {
        rientro_ = 0;
        g_.scelta_ = 0;
        altra();
      });
      metti(T("Torna al gioco", "Return to the game"), [this] { lascia(0); });
    } else metti(T("Torna alla campagna", "Return to campaign"), [this] { lascia(soccorso_->stato().esito); });
    return v;
  }
  v = voci_di_pausa("Soccorso salvato", "Rescue saved");
  metti(T("Le firme sul sedile", "Signatures on the seat"), [this] {
    firme_aperte_ = true;
    g_.pausa_ = false;
  });
  v.push_back(voce_lingua());
  if (g_.libera_) metti(T("Lascia il soccorso", "Leave the rescue"), [this] { lascia(0); });
  else if (soccorso_->registro().empty()) metti(T("Torna al distretto", "Back to the district"), [this] { lascia(0); });
  else
    metti(T("Rinuncia: stasera il distretto perde 1", "Give up: the district loses 1 tonight"), [this] { lascia(SOCCORSO_PERSO); }, ROSSO);
  return v;
}

void Gioco::Ritorno::premi(Tasto k) {
  if (firme_aperte_) {
    if (k == Tasto::esc || k == Tasto::pausa || k == Tasto::invio || k == Tasto::spazio || k == Tasto::taccuino) firme_aperte_ = false;
    return;
  }
  if (rientro_ == 0 || rientro_ == 3 || g_.pausa_) {
    if (g_.pausa_ && (k == Tasto::esc || k == Tasto::pausa)) {
      g_.pausa_ = false;
      return;
    }
    if (k == Tasto::taccuino) {
      firme_aperte_ = true;
      return;
    }
    menu(voci(), k, rientro_ == 0);
    return;
  }
  if (rientro_ == 2) {
    if (k == Tasto::invio || k == Tasto::spazio || k == Tasto::esc) {
      rientro_ = 3;
      g_.scelta_ = 0;
    }
    return;
  }
  const int v = k == Tasto::su ? 0 : k == Tasto::destra ? 1 : k == Tasto::giu ? 2 : k == Tasto::sinistra ? 3 : -1;
  // in tempo reale contano i tasti tenuti
  if (v >= 0) {
    meta_.reset();
    tenuto_t_ = 0;
    if (!a_tempo_) ordina(v);
    return;
  }
  switch (k) {
    case Tasto::spazio:
    case Tasto::invio:
    case Tasto::getto: ordina(Soccorso::RAZZO); break;
    case Tasto::usa:
      if (!a_tempo_) ordina(Soccorso::FERMO);
      break;
    case Tasto::guida:
      guida_ = !guida_;
      via_.clear();
      break;
    case Tasto::segnale:
      a_tempo_ = !a_tempo_;
      mancano_ = BATTITO * 2;
      meta_.reset();
      g_.tenuti_.clear();
      break;
    case Tasto::taccuino: firme_aperte_ = true; break;
    case Tasto::esc:
    case Tasto::pausa:
      g_.pausa_ = true;
      g_.scelta_ = 0;
      g_.tenuti_.clear();
      break;
    case Tasto::salva:
      if (!g_.libera_) salva("Soccorso salvato", "Rescue saved");
      break;
    case Tasto::carica: carica(); break;
    default: break;
  }
}

void Gioco::Ritorno::clic(int px, int py) {
  if (firme_aperte_) {
    firme_aperte_ = false;
    return;
  }
  if (rientro_ == 2) {
    rientro_ = 3;
    g_.scelta_ = 0;
    return;
  }
  if (rientro_ != 1 || g_.pausa_ || py < Pista::Y0 || py >= Pista::Y1) return;
  const Posto q = pista_.punto(px, py);
  const auto maglia = [](int v, int da, int a) { return std::clamp(da + (v - da + 6) / 12 * 12, da, a); };
  meta_ = Posto{maglia(q.x, Soccorso::X0, Soccorso::X1), maglia(q.y, Soccorso::Y0, Soccorso::Y1)};
}

// ---- Disegno -------------------------------------------------------------------------------------------------------

void Gioco::Ritorno::pagina_firme(Tela& t) {
  t.rettangolo(0, 0, LARGO, ALTO, NOTTE);
  g_.grande_.scrivi(t, 24, 12, T("Le firme sul sedile", "Signatures on the seat"), AMBRA);
  Firma tot;
  for (const Firma& f : firme_) {
    tot.uscite += f.uscite;
    tot.salvi += f.salvi;
    tot.illesi += f.illesi;
  }
  g_.medio_.a_destra(t, LARGO - 24, 18,
                     T("Uscite ", "Runs ") + n(tot.uscite) + T(" · ritorni a casa ", " · brought home ") + n(tot.salvi) +
                         T(" · senza un graffio ", " · unscathed ") + n(tot.illesi),
                     CREMA);
  for (int i = 0; i < 5; ++i) {
    const int y = 52 + i * 88;
    const Firma& f = firme_[u(i)];
    const Rimasto& r = RIMASTI[u(i)];
    t.rettangolo(24, y, 912, 82, TASTO);
    t.cornice(24, y, 912, 82, f.illesi ? AMBRA : BORDO);
    g_.scena_.ritratto(t, 32, y + 6, i);
    g_.grande_.scrivi(t, 124, y + 5, r.nome, f.salvi ? AMBRA : SPENTO);
    g_.piccolo_.paragrafo(t, 124, y + 33, 420, T(r.dono_it, r.dono_en), f.salvi ? CREMA : SPENTO, 3);
    const std::array<std::pair<const char*, std::string>, 6> dati{
        {{T("Uscite", "Runs"), n(f.uscite)},
         {T("Ritorni a casa", "Brought home"), n(f.salvi)},
         {T("Senza un graffio", "Unscathed"), n(f.illesi)},
         {T("Via più corta", "Shortest trip"), f.record ? n(f.record) + T(" passi", " steps") : "–"},
         {T("Razzi sparati", "Flares fired"), n(f.razzi)},
         {T("Morsi presi", "Bites taken"), n(f.ferite)}}};
    for (std::size_t k = 0; k < dati.size(); ++k) {
      const int x = 566 + static_cast<int>(k % 2) * 186, ry = y + 9 + static_cast<int>(k / 2) * 23;
      g_.piccolo_.scrivi(t, x, ry, dati[k].first, SPENTO);
      g_.piccolo_.a_destra(t, x + 172, ry, dati[k].second, f.uscite ? CREMA : SPENTO);
    }
  }
  g_.medio_.scrivi(t, 24, 502,
                   T("Contano anche i soccorsi liberi. {J} o {Esc} per chiudere.", "Free rescues count too. {J} or {Esc} to close."),
                   SPENTO);
}

std::pair<std::string, Colore> Gioco::Ritorno::avviso() const {
  const Stato_soccorso& s = soccorso_->stato();
  const Rimasto& r = RIMASTI[u(soccorso_->chi())];
  if (rientro_ >= 2)
    return s.esito == SOCCORSO_RIUSCITO ? std::pair{std::string(T(r.bene_it, r.bene_en)), Colore{VERDE}}
                                        : std::pair{std::string(T(r.male_it, r.male_en)), Colore{ROSSO}};
  if (detto_t_) return {std::string(r.nome) + ": " + T(r.vista_it, r.vista_en), ACQUA};
  const int resta = Soccorso::PASSI - s.turno, casa = (std::abs(s.doc.x - s.base.x) + std::abs(s.doc.y - s.base.y)) / 12,
            la = (std::abs(s.doc.x - s.amico.x) + std::abs(s.doc.y - s.amico.y)) / 12,
            serve = s.insieme ? casa : la + (std::abs(s.amico.x - s.base.x) + std::abs(s.amico.y - s.base.y)) / 12;
  const auto passi = [&](int v) { return n(v) + (v == 1 ? T(" passo", " step") : T(" passi", " steps")); };
  if (resta < serve + 8)
    return {T("Il buio arriva fra ", "Dark falls in ") + passi(resta) +
                (resta < serve ? T(", e ormai non bastano.", ", and that’s no longer enough.")
                               : T(". Te ne servono almeno ", ". You need at least ") + n(serve) + "."),
            ROSSO};
  const auto dietro = std::count_if(s.formiche.begin(), s.formiche.begin() + s.quante, [](const Inseguitrice& a) { return a.aggancio; });
  const std::string dove = s.insieme ? T("Il furgone è a ", "The truck is ") + passi(casa) + T(". ", " away. ")
                                     : std::string(r.nome) + T(" è a ", " is ") + passi(la) + T(". ", " away. ");
  if (s.storditi) return {dove + T("Sono stordite: muoviti.", "They’re stunned: move."), VERDE};
  if (s.dura) return {dove + T("Seguono il razzo ancora per ", "They’ll follow the flare for another ") + passi(s.dura) + ".", VERDE};
  if (!dietro) return {dove + T("Nessuna ti ha ancora visto.", "None of them has seen you yet."), CREMA};
  return {dove +
              (dietro == 1 ? std::string(T("Una formica ti segue.", "One ant is after you."))
                           : n(dietro) + T(" formiche ti seguono.", " ants are after you.")) +
              (s.scudo ? T(" Ancora un attimo di respiro.", " A moment’s breathing space.") : ""),
          AMBRA};
}

void Gioco::Ritorno::disegna(Tela& t, Tavolozza& p, float frazione) {
  if (firme_aperte_) {
    pagina_firme(t);
    return;
  }
  const auto scelte = voci();
  if (rientro_ == 0 && !g_.libera_) {
    const Breccia& b = *g_.c_.incursione();
    const Rimasto& r = RIMASTI[u(b.chi)];
    g_.scena_.disegna(t, g_.quadro());
    g_.scena_.velo(t, 0, 28);
    t.rettangolo(0, 27, LARGO, 1, AMBRA);
    g_.medio_.scrivi(t, 12, 5, T("La strada del ritorno", "The Road Back"), AMBRA);
    g_.medio_.a_destra(t, LARGO - 12, 5, g_.area(b.zona), SPENTO);
    g_.scena_.velo(t, 330, ALTO - 330);
    t.rettangolo(0, 330, LARGO, 1, AMBRA);
    g_.scena_.ritratto(t, 16, 340, b.chi);
    int y = g_.medio_.paragrafo(t, 108, 338, LARGO - 124,
                                T("Uno sciame ha superato la prima linea. ", "A swarm broke through the first line. ") +
                                    std::string(T(r.guaio_it, r.guaio_en)),
                                CREMA, 2) +
            3;
    y = g_.medio_.paragrafo(t, 108, y, LARGO - 124, T(r.dono_it, r.dono_en), ACQUA, 2) + 3;
    g_.medio_.paragrafo(t, 108, y, LARGO - 124,
                        T("Riesci: fiducia +1 e il distretto è salvo. Fallisci: stasera −1. Non costa turni.",
                          "Succeed: trust +1 and the district is safe. Fail: −1 tonight. Takes no time."),
                        SPENTO, 1);
    elenco(t, scelte, 16, 432, LARGO - 32, 30, 35);
    return;
  }
  const Stato_soccorso& s = soccorso_->stato();
  const int ora = g_.libera_ ? scelte_[3] : Valle::giorno;
  g_.valle_.colori(p, ora);
  const bool fermo = rientro_ == 1 && !g_.pausa_;
  pista_.disegna(t, *soccorso_, fermo && guida_ ? via_ : std::vector<int>{}, fermo && !a_tempo_,
                 {ora, g_.libera_ ? ora == Valle::tramonto : g_.c_.stato().ora == 15,
                  g_.libera_ ? scelte_[4] != 0 : g_.c_.stato().turno().tempesta != 0},
                 g_.pausa_ ? 0 : frazione);

  t.rettangolo(0, 0, LARGO, 28, NOTTE);
  t.rettangolo(0, 27, LARGO, 1, AMBRA);
  t.rettangolo(0, Pista::Y1, LARGO, ALTO - Pista::Y1, NOTTE);
  t.rettangolo(0, Pista::Y1, LARGO, 1, AMBRA);
  int px = g_.medio_.scrivi(t, 12, 5, T("La strada del ritorno", "The Road Back"), AMBRA) + 16;
  px = g_.medio_.scrivi(t, px, 5, g_.area(s.zona), CREMA) + 16;
  constexpr std::array<int, 9> CUORE{0x0c6, 0x1ef, 0x1ff, 0x1ff, 0x1ff, 0x0fe, 0x07c, 0x038, 0x010};
  for (int k = 0; k < 3; ++k)
    for (int j = 0; j < 9; ++j)
      for (int i = 0; i < 9; ++i)
        if (CUORE[u(j)] >> (8 - i) & 1) t.pixel(px + k * 13 + i, 9 + j, k < s.salute ? ROSSO : BORDO);
  if (s.copertura) t.cornice(px - 3, 5, 44, 17, ACQUA);
  px += 56;
  for (int k = 0; k < std::max(2, s.razzi); ++k) {
    const Colore c = k < s.razzi ? AMBRA : BORDO;
    t.rettangolo(px + k * 11, 9, 5, 3, k < s.razzi ? static_cast<Colore>(BIANCO) : c);
    t.rettangolo(px + k * 11, 12, 5, 8, c);
  }
  px += std::max(2, s.razzi) * 11 + 14;
  const int resta = Soccorso::PASSI - s.turno;
  px = g_.medio_.scrivi(t, px, 5, T("Passi ", "Steps ") + n(resta), resta < 20 ? ROSSO : CREMA) + 10;
  t.rettangolo(px, 10, 162, 8, TASTO);
  t.rettangolo(px + 1, 11, resta * 2, 6, resta < 20 ? ROSSO : VERDE);
  g_.medio_.a_destra(t, LARGO - 12, 5,
                     g_.avviso_t_ ? g_.avviso_
                     : g_.libera_
                         ? T("Soccorso libero", "Free rescue")
                         : T("Giorno ", "Day ") + n(g_.c_.stato().giorno + 1) + "  " + (g_.c_.stato().ora == 9 ? "09:00" : "15:00"),
                     SPENTO);

  const std::array<std::string, 6> ordini{
      T("{↑} Nord", "{↑} North"),           T("{→} Est", "{→} East"),    T("{↓} Sud", "{↓} South"), T("{←} Ovest", "{←} West"),
      T("{Spazio} Razzo", "{Space} Flare"), T("{E} Aspetta", "{E} Wait")};
  for (int o = 0, bx = 8; o < 6; ++o) {
    const int w = o < 4 ? 112 : 168;
    const bool si = fermo && soccorso_->posso(o), male = si && !a_tempo_ && o < 4 && soccorso_->rischio(o);
    t.rettangolo(bx, 462, w - 4, 26, si && o == g_.provato_ ? TASTO_VIVO : TASTO);
    t.cornice(bx, 462, w - 4, 26, si && guida_ && !via_.empty() && via_.front() == o ? ACQUA : male ? ROSSO : BORDO);
    g_.medio_.scrivi(t, bx + 8, 467, ordini[u(o)], !si ? SPENTO : male ? ROSSO : o == 4 ? AMBRA : CREMA);
    if (o == 4) g_.medio_.a_destra(t, bx + w - 12, 467, "×" + n(s.razzi), SPENTO);
    if (rientro_ == 1)
      g_.zone_.push_back({bx, 462, w - 4, 26,
                          [this, o] {
                            meta_.reset();
                            ordina(o);
                          },
                          100 + o});
    bx += w;
  }
  const auto tasto = [&](int i, std::string nome, Tasto k, Colore c) {
    g_.bottone(t, 8 + i * 196, 491, 192, 24, {std::move(nome), "", [this, k] { premi(k); }, c}, -1, false);
  };
  tasto(0, std::string("{G} ") + T("Via sicura", "Safe path"), Tasto::guida, guida_ ? ACQUA : CREMA);
  tasto(1, std::string("{R} ") + (a_tempo_ ? T("Tempo reale", "Real time") : T("A passi", "Step by step")), Tasto::segnale,
        a_tempo_ ? ACQUA : CREMA);
  tasto(2, std::string("{J} ") + T("Firme", "Signatures"), Tasto::taccuino, CREMA);
  tasto(3, std::string("{P} ") + T("Pausa", "Pause"), Tasto::pausa, CREMA);
  pista_.radar(t, *soccorso_, 820, 459);
  const auto [detto, tinta] = avviso();
  g_.medio_.paragrafo(t, 12, 519, 800, detto, tinta, 1);

  if (rientro_ == 0) {
    g_.zone_.clear();
    const int W = 540, X = 350, H = 58 + static_cast<int>(scelte.size()) * 34, Y = Pista::Y0 + (Pista::Y1 - Pista::Y0 - H) / 2;
    t.rettangolo(X, Y, W, H, NOTTE);
    t.cornice(X, Y, W, H, AMBRA);
    g_.grande_.scrivi(t, X + 18, Y + 10, T("Soccorso libero", "Free rescue"), AMBRA);
    elenco(t, scelte, X + 18, Y + 46, W - 36, 29, 34);
    const Rimasto& r = RIMASTI[u(scelte_[1])];
    const int BY = 118;  // a sinistra chi si va a prendere
    t.rettangolo(24, BY, 308, 236, NOTTE);
    t.cornice(24, BY, 308, 236, BORDO);
    // i ritratti hanno i colori delle scene: qui si vede com'è da lassù
    t.rettangolo(36, BY + 12, 78, 72, TASTO);
    t.cornice(36, BY + 12, 78, 72, BORDO);
    pista_.persona(t, 75, static_cast<float>(BY + 48), static_cast<float>(tempo_) * .03f, static_cast<float>(tempo_) * .25f, scelte_[1], 3);
    g_.grande_.scrivi(t, 128, BY + 16, r.nome, AMBRA);
    g_.medio_.scrivi(t, 128, BY + 48, T("Ritorni a casa: ", "Brought home: ") + n(firme_[u(scelte_[1])].salvi), SPENTO);
    const int y = g_.piccolo_.paragrafo(t, 36, BY + 94, 284, T(r.guaio_it, r.guaio_en), CREMA, 4) + 6;
    g_.piccolo_.paragrafo(t, 36, y, 284, T(r.dono_it, r.dono_en), ACQUA, 4);
    return;
  }
  if (!g_.pausa_ && rientro_ != 3) return;
  g_.zone_.clear();
  const int W = 720, X = (LARGO - W) / 2, H = (rientro_ == 3 ? 294 : 92) + static_cast<int>(scelte.size()) * 34,
            Y = Pista::Y0 + (Pista::Y1 - Pista::Y0 - H) / 2;
  t.rettangolo(X, Y, W, H, NOTTE);
  t.cornice(X, Y, W, H, AMBRA);
  int y = Y + 44;
  if (rientro_ == 3) {
    const Cronaca_soccorso& q = soccorso_->cronaca();
    const Rimasto& r = RIMASTI[u(soccorso_->chi())];
    const bool bene = s.esito == SOCCORSO_RIUSCITO;
    g_.grande_.scrivi(t, X + 20, Y + 10,
                      bene       ? r.nome + std::string(s.salute == 3 ? T(" è a casa, senza un graffio", " is home without a scratch")
                                                                      : T(" è a casa", " is home"))
                      : s.salute ? T("È calato il buio", "Darkness fell")
                                 : T("Lo sciame passa", "The swarm gets through"),
                      bene ? VERDE : ROSSO);
    pista_.mappa(t, *soccorso_, X + W - 341, y + 2);
    g_.piccolo_.scrivi(t, X + W - 341, y + 206, T("Andata in ambra, ritorno in verde", "Outward in amber, return in green"), SPENTO);
    const int largo = W - 382;
    int ry = g_.medio_.paragrafo(t, X + 20, y, largo,
                                 g_.libera_ ? (bene ? T("Un’altra firma sul sedile.", "One more signature on the seat.")
                                                    : T("Il sedile resta vuoto.", "The seat stays empty."))
                                 : bene     ? T("Fiducia +1. Lo sciame non passa.", "Trust +1. The swarm is stopped.")
                                            : T("Stasera il distretto perde 1.", "The district loses 1 tonight."),
                                 bene ? AMBRA : CREMA, 2) +
             6;
    const std::array<std::pair<const char*, std::string>, 7> dati{
        {{T("Passi", "Steps"), n(s.turno) + T(", minimo ", ", minimum ") + n(soccorso_->minimo())},
         {T("Incontro al passo", "Met at step"), q.incontro < 0 ? "–" : n(q.incontro)},
         {T("Passi con lo sciame alle spalle", "Steps with ants on your heels"), n(q.inseguito)},
         {T("Volte che ti hanno visto", "Times spotted"), n(q.agganci)},
         {T("Formica più vicina", "Closest ant"),
          q.sfiorato > 900 ? "–" : n(q.sfiorato / 12) + T(",", ".") + n(q.sfiorato % 12 * 10 / 12) + T(" passi", " steps")},
         {T("Razzi", "Flares"), n(static_cast<long>(q.lanci.size()))},
         {T("Morsi", "Bites"), n(static_cast<long>(q.ferite.size()))}}};
    for (const auto& [nome, v] : dati) {
      g_.medio_.scrivi(t, X + 20, ry, nome, SPENTO);
      g_.medio_.a_destra(t, X + 20 + largo, ry, v, CREMA);
      ry += 19;
    }
    g_.medio_.paragrafo(t, X + 20, ry + 5, largo, T(bene ? r.bene_it : r.male_it, bene ? r.bene_en : r.male_en), ACQUA, 3);
    y += 238;
  } else {
    g_.grande_.scrivi(t, X + 20, Y + 10, T("Pausa", "Paused"), AMBRA);
    y = g_.medio_.paragrafo(
            t, X + 20, y, W - 40,
            T("{Frecce} o clic per camminare, {Spazio} lascia un razzo che le attira per nove passi. Le frecce rosse intorno "
              "al Doc dicono dove verresti morso.",
              "{Arrows} or click to walk, {Space} drops a flare that draws them for nine steps. Red arrows around Doc show "
              "where you would be bitten."),
            CREMA, 2) +
        6;
  }
  elenco(t, scelte, X + 20, y, W - 40, 29, 34);
}
