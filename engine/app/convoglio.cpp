// Il fronte di sabbia: si schierano i carri, si danno otto ordini, passa il convoglio, si legge il rapporto.
// I nove carri della Guardia hanno nome, equipaggio e un ruolino che resta fra una partita e l'altra.
#include <algorithm>
#include <cmath>
#include <sstream>

#include "app/convoglio.hpp"
#include "nucleo/utile.hpp"

using namespace nucleo;
using namespace grafica;

namespace {
constexpr int TEMPO = 175;  // sette secondi per un ordine, in tempo reale
struct Equipaggio {
  const char *it, *en, *capo, *chi_it, *chi_en;
  std::array<std::uint16_t, 9> stemma;
};
// clang-format off
constexpr std::array<Equipaggio, 9> CARRI{{
    {"Mietitrice", "Harvester", "Dolan", "Tre generazioni di contadini. Spara dove passerebbe l’aratro.",
     "Three generations of farmers. Shoots where the plow would go.", {0x010, 0x054, 0x038, 0x054, 0x038, 0x054, 0x038, 0x010, 0x010}},
    {"Vecchia Betsy", "Old Betsy", "Ruiz", "Ha fatto le Ardenne. Il portellone si chiude solo a calci.",
     "She fought in the Ardennes. The hatch only shuts with a kick.", {0x000, 0x0c6, 0x1ef, 0x1ff, 0x1ff, 0x0fe, 0x07c, 0x038, 0x010}},
    {"Mulo", "Mule", "Hobbs", "La retromarcia è rotta dal ’49. Nessuno l’ha mai segnalato.",
     "Reverse gear broken since ’49. Nobody ever reported it.", {0x000, 0x0c6, 0x0c6, 0x183, 0x183, 0x183, 0x1c7, 0x0c6, 0x000}},
    {"Miss Lizard Breath", "Miss Lizard Breath", "Kowalski", "Apriva la parata del 4 luglio. I nastri sono ancora sul cannone.",
     "She led the Fourth of July parade. The ribbons are still on the gun.",
     {0x010, 0x010, 0x038, 0x1ff, 0x0fe, 0x07c, 0x0fe, 0x0c6, 0x082}},
    {"Juke-box", "Jukebox", "Tate", "Radio fissa su KBUG. Tate carica a tempo di musica.", "Radio stuck on KBUG. Tate loads to the beat.",
     {0x01e, 0x03e, 0x032, 0x022, 0x022, 0x066, 0x0ee, 0x0cc, 0x000}},
    {"Sceriffo", "Sheriff", "Burke", "Una multa di Ken incorniciata accanto al periscopio.",
     "One of Ken’s speeding tickets, framed next to the periscope.", {0x010, 0x1ff, 0x1ff, 0x0fe, 0x0fe, 0x0fe, 0x07c, 0x038, 0x010}},
    {"Rubinetto", "Faucet", "Finch", "Perde olio dal ’46. Finch dice che è il suo modo di segnare il territorio.",
     "Leaking oil since ’46. Finch says it’s marking its territory.", {0x010, 0x010, 0x038, 0x07c, 0x07c, 0x0fe, 0x0fe, 0x07c, 0x038}},
    {"Diga", "Dam", "Moreau", "Corazza rattoppata con lamiera della vecchia diga.", "Armor patched with sheet metal from the old dam.",
     {0x1ff, 0x111, 0x1ff, 0x145, 0x1ff, 0x111, 0x1ff, 0x145, 0x1ff}},
    {"Pozzo Nove", "Shaft Nine", "Novak", "Novak era minatore. Riconosce una galleria dal rumore dei cingoli.",
     "Novak was a miner. He can hear a tunnel under the treads.", {0x183, 0x0c6, 0x06c, 0x038, 0x038, 0x06c, 0x0c6, 0x183, 0x101}},
}};
// clang-format on
void stemma(Tela& t, int x, int y, int quale, Colore c, int k = 2) {
  for (int j = 0; j < 9; ++j)
    for (int i = 0; i < 9; ++i)
      if (CARRI[u(quale)].stemma[u(j)] >> (8 - i) & 1) t.rettangolo(x + i * k, y + j * k, k, k, c);
}
std::string romano(int v) {
  std::string r;
  for (const auto& [q, s] : {std::pair{10, "X"}, {9, "IX"}, {5, "V"}, {4, "IV"}, {1, "I"}})
    while (v >= q) {
      r += s;
      v -= q;
    }
  return r;
}
}  // namespace

std::string Gioco::Convoglio::nome_carro(int i, int prima) const {  // chi viene perduto torna con un numero in più
  const int persi = ruolino_[u(i)].perduti - prima;
  return std::string(T(CARRI[u(i)].it, CARRI[u(i)].en)) + (persi && persi < 40 ? " " + romano(persi + 1) : "");
}

// ---- Entrata e uscita ----------------------------------------------------------------------------------------------

void Gioco::Convoglio::entra(bool libero) {
  if (!libero && !g_.c_.convoglio()) return;
  g_.libera_ = libero;
  g_.pausa_ = ruolino_aperto_ = false;
  g_.vista_ = Vista::scena;
  g_.scelta_ = 0;
  schiera_ = 0;
  suggerito_ = -1;
  if (!libero) {
    g_.suoni_.push_back("suono/elbell");
    return;
  }
  ++g_.libere_;
  scelte_ = {static_cast<int>(g_.c_.stato().seme % 3), 2, 0, Valle::giorno,
             static_cast<int>((g_.c_.stato().seme * 1664525u + static_cast<std::uint32_t>(g_.libere_) * 977u) % 1000000u)};
  prepara();
}

void Gioco::Convoglio::prepara() {
  const auto& q = scelte_;
  fronte_.emplace(static_cast<std::uint32_t>(q[4]), q[0], q[2] != 0, q[1]);
  campo_.riparti(fronte_->stato());
}

// Nella campagna il seme viene dalla pellicola e dal giorno, come nel prototipo
Fronte Gioco::Convoglio::battaglia(const Campagna& c) {
  const Stato& s = c.stato();
  return Fronte((s.seme + static_cast<std::uint32_t>(s.giorno) * 7919u) % 1000000u, s.turno().zona, s.turno().tempesta != 0, c.jet());
}

void Gioco::Convoglio::schiera(bool a_tempo) {
  if (!g_.libera_) {
    fronte_.emplace(battaglia(g_.c_));
    campo_.riparti(fronte_->stato());
  }
  a_tempo_ = a_tempo;
  schiera_ = 1;
  mancano_ = TEMPO;
  g_.scelta_ = 0;
  fila_ = 1;
  dal_cielo_ = guida_ = false;
  suggerito_ = -1;
  g_.provato_ = -1;
  al_meglio_ = fronte_->salvabili();
  g_.suoni_.push_back("suono/click");
}

void Gioco::Convoglio::lascia(int esito) {
  if (esito && fronte_ && schiera_ == 1) segna_ruolino();  // la ritirata resta scritta
  fronte_.reset();
  schiera_ = -1;
  g_.pausa_ = ruolino_aperto_ = false;
  g_.scelta_ = 0;
  if (!std::exchange(g_.libera_, false) && esito) g_.scegli(esito);
}

// ---- Il ruolino ----------------------------------------------------------------------------------------------------

void Gioco::Convoglio::segna_ruolino() {
  const Stato_fronte& s = fronte_->stato();
  for (int i = 0; i < 3; ++i) {
    Ruolino& r = ruolino_[u(s.zona * 3 + i)];
    ++r.battaglie;
    r.uccise += fronte_->cronaca().uccise[u(i)];
    r.morsi += fronte_->cronaca().morsi[u(i)];
    r.perduti += !s.corazza[u(i)];
    r.intatti += s.esito && s.corazza[u(i)] == Fronte::CORAZZA;
  }
  if (g_.file_.empty()) return;
  std::ostringstream f;
  f << "carri57 1\n";
  for (const Ruolino& r : ruolino_) f << r.battaglie << ' ' << r.uccise << ' ' << r.morsi << ' ' << r.perduti << ' ' << r.intatti << '\n';
  g_.scrivi_resto(g_.file_ + ".carri", f.str());
}

void Gioco::Convoglio::raccolte(Annali::Conto& q) const {
  for (const Ruolino& r : ruolino_) q["carri"] += r.uccise;
}

void Gioco::Convoglio::ricorda() {
  if (!g_.file_.empty())
    g_.leggi_resto(g_.file_ + ".carri", {"ruolino dei carri", "tank roster"}, [this](const std::string& s) {
      std::istringstream f(s);
      std::string firma;
      int versione = 0;
      if (!(f >> firma >> versione) || firma != "carri57" || versione != 1) return false;
      std::array<Ruolino, 9> letti;
      for (Ruolino& r : letti)
        for (int* v : {&r.battaglie, &r.uccise, &r.morsi, &r.perduti, &r.intatti})
          if (!(f >> *v) || *v < 0 || *v > 100000000) return false;
      ruolino_ = letti;
      return true;
    });
}

// ---- Annali e salvataggio ------------------------------------------------------------------------------------------

std::optional<Schermata::InCorso> Gioco::Convoglio::prova() const {
  if (!fronte_ || schiera_ < 1) return {};
  const auto& s = fronte_->stato();
  return voto(Annali::convoglio,
              s.esito == CONVOGLIO_SALVO    ? 1
              : s.esito == CONVOGLIO_FERITO ? 2
                                            : 0,
              100. * (s.corazza[0] + s.corazza[1] + s.corazza[2]) / (3 * Fronte::CORAZZA), g_.libera_, &*fronte_, s.esito);
}

void Gioco::Convoglio::scrivi(std::ostream& f) const {
  const bool si = schiera_ == 1 && !g_.libera_ && !fronte_->stato().esito;
  f << '\n' << si;
  if (!si) return;
  f << ' ' << a_tempo_ << ' ' << fronte_->registro().size();
  for (const int o : fronte_->registro()) f << ' ' << o;
}

bool Gioco::Convoglio::leggi(std::istream& f, int versione, const Campagna& c, Ripresa& r) {
  int si = 0, a_tempo = 0;
  std::size_t quanti = 0;
  if (versione < 7) return true;
  if (!(f >> si)) return false;
  if (!si) return true;
  if (!c.convoglio() || !(f >> a_tempo >> quanti) || quanti > Fronte::TURNI) return false;
  std::vector<int> ordini(quanti);
  for (int& o : ordini)
    if (!(f >> o)) return false;
  Fronte q = battaglia(c);
  if (!q.ripeti(ordini) || q.stato().esito) return false;
  r = [this, q, a_tempo] {
    schiera(a_tempo);
    fronte_ = q;
    campo_.riparti(fronte_->stato());
    g_.pausa_ = true;
  };
  return true;
}

// ---- La battaglia --------------------------------------------------------------------------------------------------

int Gioco::Convoglio::dove() const { return g_.libera_ ? 0 : LUOGO_DISTRETTO[u(g_.c_.stato().turno().zona)]; }

void Gioco::Convoglio::muovi(int, int py) {
  if (schiera_ == 1 && !g_.pausa_ && py >= Campo::Y0 && py < Campo::Y1) fila_ = fila(py);
}

void Gioco::Convoglio::sospendi(bool ferma) {
  if (!ferma || schiera_ != 1 || !a_tempo_ || fronte_->stato().esito) return;
  g_.pausa_ = true;
  g_.scelta_ = 0;
}

void Gioco::Convoglio::ordina(int o) {
  if (schiera_ != 1 || g_.pausa_ || fronte_->stato().esito) return;
  campo_.affretta();  // chi ha fretta non aspetta la polvere
  if (!fronte_->posso(o)) {
    g_.suoni_.push_back("suono/tick");
    return;
  }
  const Stato_fronte prima = fronte_->stato();
  fronte_->ordina(o);
  campo_.ordine(prima, o, fronte_->stato());
  mancano_ = TEMPO;
  fila_ = o % 3;
  g_.provato_ = -1;
  suggerito_ = -1;
  if (dal_cielo_ && !fronte_->stato().jet) dal_cielo_ = false;
}

void Gioco::Convoglio::passo() {
  if (schiera_ == 0 && !g_.libera_) {
    g_.scena_.passo(g_.quadro());
    return;
  }
  if (g_.pausa_ || ruolino_aperto_) return;
  campo_.passo(g_.suoni_);
  if (schiera_ == 1 && !campo_.occupato()) {
    if (const int e = fronte_->stato().esito) {
      segna_ruolino();
      schiera_ = 2;
      campo_.sfila(e - CONVOGLIO_SALVO);
      g_.suoni_.push_back(e == CONVOGLIO_PERSO ? "suono/tick" : "suono/elbell");
    } else {
      if (guida_ && suggerito_ < 0) suggerito_ = fronte_->consiglio();
      // in tempo reale chi tace lascia decidere ai carri: spara il primo che può
      if (a_tempo_ && --mancano_ <= 0)
        for (int o = 0; o < 3; ++o)
          if (fronte_->posso(o)) {
            ordina(o);
            break;
          }
    }
  } else if (schiera_ == 2 && campo_.sfilato()) {
    schiera_ = 3;
    g_.scelta_ = 0;
  }
}

std::vector<Gioco::Voce> Gioco::Convoglio::voci() {
  std::vector<Voce> v;
  const auto metti = [&](std::string s, std::function<void()> f, Colore c = CREMA) { v.push_back({std::move(s), "", std::move(f), c}); };
  if (schiera_ == 0) {
    if (g_.libera_) {
      auto& q = scelte_;
      const auto gira = [this](std::size_t k, int modulo) {
        return [this, k, modulo] {
          scelte_[k] = (scelte_[k] + 1) % modulo;
          prepara();
          g_.suoni_.push_back("suono/click");
        };
      };
      metti(T("Zona: ", "Area: ") + g_.area(q[0]), gira(0, 3));
      metti("Jet: " + n(q[1]), gira(1, 4));
      metti(std::string(T("Tempo: ", "Weather: ")) +
                (q[2] ? T("tempesta, rinforzi più vicini", "storm, reinforcements closer") : T("sereno", "clear")),
            gira(2, 2));
      metti(std::string(T("Ora: ", "Time: ")) +
                std::array{T("alba", "dawn"), T("giorno", "day"), T("tramonto", "sunset"), T("notte", "night")}[u(q[3])],
            gira(3, 4));
      metti(T("Altra pellicola: ", "Another reel: ") + n(q[4]), [this] {
        scelte_[4] = static_cast<int>((static_cast<std::uint32_t>(scelte_[4]) * 1664525u + 1013u) % 1000000u);
        prepara();
        g_.suoni_.push_back("suono/click");
      });
    }
    metti(T("In marcia · a turni", "Move out · turn by turn"), [this] { schiera(false); }, AMBRA);
    metti(
        T("In marcia · in tempo reale, sette secondi per ordine", "Move out · real time, seven seconds per order"),
        [this] { schiera(true); }, AMBRA);
    metti(g_.libera_ ? T("Indietro", "Back") : T("Torna al distretto", "Back to the district"), [this] { lascia(0); });
    return v;
  }
  if (schiera_ == 3) {
    if (g_.libera_) {
      metti(T("Rigioca la stessa battaglia", "Replay the same battle"), [this] {
        prepara();
        schiera(a_tempo_);
      });
      metti(T("Altra battaglia", "Another battle"), [this] {
        schiera_ = 0;
        g_.scelta_ = 0;
        scelte_[4] = static_cast<int>((static_cast<std::uint32_t>(scelte_[4]) * 1664525u + 1013u) % 1000000u);
        prepara();
      });
      metti(T("Torna al gioco", "Return to the game"), [this] { lascia(0); });
    } else metti(T("Torna alla campagna", "Return to campaign"), [this] { lascia(fronte_->stato().esito); });
    return v;
  }
  v = voci_di_pausa("Battaglia salvata", "Battle saved");
  metti(T("Ruolino dei carri", "Tank roster"), [this] {
    ruolino_aperto_ = true;
    g_.pausa_ = false;
  });
  v.push_back(voce_lingua());
  if (g_.libera_) metti(T("Lascia la battaglia", "Leave the battle"), [this] { lascia(0); });
  else if (fronte_->registro().empty()) metti(T("Torna al distretto", "Back to the district"), [this] { lascia(0); });
  else metti(T("Ritirata: il raid passa", "Retreat: the raid gets through"), [this] { lascia(CONVOGLIO_PERSO); }, ROSSO);
  return v;
}

void Gioco::Convoglio::premi(Tasto k) {
  if (ruolino_aperto_) {
    if (k == Tasto::esc || k == Tasto::pausa || k == Tasto::invio || k == Tasto::spazio || k == Tasto::taccuino) ruolino_aperto_ = false;
    return;
  }
  if (schiera_ == 0 || schiera_ == 3 || g_.pausa_) {
    if (g_.pausa_ && (k == Tasto::esc || k == Tasto::pausa)) {
      g_.pausa_ = false;
      return;
    }
    if (k == Tasto::taccuino) {
      ruolino_aperto_ = true;
      return;
    }
    menu(voci(), k, schiera_ == 0);
    return;
  }
  if (schiera_ == 2) {
    if (k == Tasto::invio || k == Tasto::spazio || k == Tasto::esc) {
      schiera_ = 3;
      g_.scelta_ = 0;
    }
    return;
  }
  if (k >= Tasto::n1 && k <= Tasto::n6) {
    ordina(static_cast<int>(k) - static_cast<int>(Tasto::n1));
    return;
  }
  switch (k) {
    case Tasto::su: fila_ = (fila_ + 2) % 3; break;
    case Tasto::giu: fila_ = (fila_ + 1) % 3; break;
    case Tasto::sinistra:
    case Tasto::destra:
    case Tasto::getto:
      if (fronte_->stato().jet) dal_cielo_ = !dal_cielo_;
      g_.suoni_.push_back("suono/click");
      break;
    case Tasto::spazio:
    case Tasto::invio: ordina(fila_ + (dal_cielo_ ? 3 : 0)); break;
    case Tasto::guida:
      guida_ = !guida_;
      suggerito_ = -1;
      break;
    case Tasto::segnale:
      a_tempo_ = !a_tempo_;
      mancano_ = TEMPO;
      break;
    case Tasto::taccuino: ruolino_aperto_ = true; break;
    case Tasto::esc:
    case Tasto::pausa:
      g_.pausa_ = true;
      g_.scelta_ = 0;
      break;
    case Tasto::salva:
      if (!g_.libera_) salva("Battaglia salvata", "Battle saved");
      break;
    case Tasto::carica: carica(); break;
    default: break;
  }
}

void Gioco::Convoglio::clic(int, int py) {
  if (ruolino_aperto_) {
    ruolino_aperto_ = false;
    return;
  }
  if (schiera_ == 2) {
    schiera_ = 3;
    g_.scelta_ = 0;
    return;
  }
  if (schiera_ != 1 || g_.pausa_ || py < Campo::Y0 || py >= Campo::Y1) return;
  ordina(fila(py) + (dal_cielo_ ? 3 : 0));
}

// ---- Disegno -------------------------------------------------------------------------------------------------------

void Gioco::Convoglio::pagina_ruolino(Tela& t) {
  t.rettangolo(0, 0, LARGO, ALTO, NOTTE);
  g_.grande_.scrivi(t, 24, 12, T("Ruolino dei carri", "Tank roster"), AMBRA);
  Ruolino tot;
  for (const Ruolino& r : ruolino_) {
    tot.battaglie += r.battaglie;
    tot.uccise += r.uccise;
    tot.morsi += r.morsi;
    tot.perduti += r.perduti;
  }
  g_.medio_.a_destra(
      t, LARGO - 24, 18,
      T("Formiche abbattute ", "Ants destroyed ") + n(tot.uccise) + T(" · carri perduti ", " · tanks lost ") + n(tot.perduti), CREMA);
  for (int i = 0; i < 9; ++i) {
    const int x = 24 + i % 3 * 308, y = 74 + i / 3 * 144;
    if (i % 3 == 0) g_.medio_.scrivi(t, 24, y - 22, g_.area(i / 3), SPENTO);
    const Ruolino& r = ruolino_[u(i)];
    t.rettangolo(x, y, 296, 114, TASTO);
    t.cornice(x, y, 296, 114, r.intatti ? AMBRA : BORDO);
    stemma(t, x + 10, y + 9, i, r.battaglie ? AMBRA : SPENTO);
    g_.medio_.scrivi(t, x + 36, y + 4, nome_carro(i), CREMA);
    g_.piccolo_.scrivi(t, x + 36, y + 20, T("Sergente ", "Sergeant ") + std::string(CARRI[u(i)].capo), ACQUA);
    g_.piccolo_.paragrafo(t, x + 10, y + 37, 280, T(CARRI[u(i)].chi_it, CARRI[u(i)].chi_en), CREMA, 3);
    g_.piccolo_.scrivi(t, x + 10, y + 82, T("Battaglie ", "Battles ") + n(r.battaglie) + T(" · intatto ", " · unscathed ") + n(r.intatti),
                       r.battaglie ? CREMA : SPENTO);
    g_.piccolo_.scrivi(
        t, x + 10, y + 96,
        T("Formiche ", "Ants ") + n(r.uccise) + T(" · morsi ", " · bites ") + n(r.morsi) + T(" · perduto ", " · lost ") + n(r.perduti),
        r.battaglie ? CREMA : SPENTO);
  }
  g_.medio_.scrivi(t, 24, 502,
                   T("Contano anche i convogli liberi. Un carro perduto torna con un numero in più. {J} o {Esc} per chiudere.",
                     "Free convoys count too. A lost tank comes back with a higher number. {J} or {Esc} to close."),
                   SPENTO);
}

std::pair<std::string, Colore> Gioco::Convoglio::avviso() const {
  const Stato_fronte& s = fronte_->stato();
  const auto linea = [&](int i) { return std::string(std::array{T("Nord", "North"), T("Centro", "Center"), T("Sud", "South")}[u(i)]); };
  if (schiera_ >= 2)
    return s.esito == CONVOGLIO_SALVO
               ? std::pair{std::string(T("Strada libera. Il convoglio passa e le formiche tornano sottoterra.",
                                         "The road is clear. The convoy rolls through and the ants go back underground.")),
                           Colore{VERDE}}
           : s.esito == CONVOGLIO_FERITO ? std::pair{std::string(T("Il convoglio passa, ma un carro è rimasto sulla sabbia.",
                                                                   "The convoy gets through, but one tank is left on the sand.")),
                                                     Colore{AMBRA}}
                                         : std::pair{x("fronte.perso"), Colore{ROSSO}};
  if (guida_ && suggerito_ >= 0 && !campo_.occupato())
    return {T("Il sergente consiglia: ", "The sergeant suggests: ") + n(suggerito_ + 1) + " · " +
                (suggerito_ < 3 ? T("carro ", "tank ") : "jet ") + linea(suggerito_ % 3),
            ACQUA};
  std::string morde, arriva;
  for (int i = 0; i < 3; ++i)
    if (s.corazza[u(i)] && !s.linee[u(i)].empty() && s.linee[u(i)][0] == 1) morde += (morde.empty() ? "" : ", ") + linea(i);
  if (s.turno < Fronte::TURNI)
    for (int i = 0; i < 3; ++i)
      if (std::count(s.ondate[u(s.turno - 1)].begin(), s.ondate[u(s.turno - 1)].end(), i) && s.corazza[u(i)])
        arriva += (arriva.empty() ? "" : " + ") + linea(i);
  return {(morde.empty() ? std::string(T("Nessun carro è sotto i denti.", "No tank is within biting range."))
                         : T("Stanno per mordere: ", "About to bite: ") + morde + ".") +
              " " + (arriva.empty() ? std::string(T("Ultimo turno.", "Last turn.")) : T("In arrivo: ", "Incoming: ") + arriva + "."),
          morde.empty() ? CREMA : ROSSO};
}

void Gioco::Convoglio::disegna(Tela& t, Tavolozza& p, float) {
  if (ruolino_aperto_) {
    pagina_ruolino(t);
    return;
  }
  const auto scelte = voci();
  if (schiera_ == 0 && !g_.libera_) {
    g_.scena_.disegna(t, g_.quadro());
    g_.scena_.velo(t, 0, 28);
    t.rettangolo(0, 27, LARGO, 1, AMBRA);
    g_.medio_.scrivi(t, 12, 5, T("Fronte di sabbia", "Sand Front"), AMBRA);
    g_.medio_.a_destra(t, LARGO - 12, 5, g_.area(g_.c_.stato().turno().zona), SPENTO);
    g_.scena_.velo(t, 346, ALTO - 346);
    t.rettangolo(0, 346, LARGO, 1, AMBRA);
    const int z = g_.c_.stato().turno().zona * 3;
    int y =
        g_.medio_.paragrafo(t, 16, 354, LARGO - 32,
                            T("Un convoglio deve passare prima del tramonto. Tre carri della Guardia tengono la strada per otto turni: ",
                              "A convoy must get through before sundown. Three National Guard tanks hold the road for eight turns: ") +
                                nome_carro(z) + ", " + nome_carro(z + 1) + ", " + nome_carro(z + 2) + ".",
                            CREMA) +
        3;
    g_.medio_.paragrafo(t, 16, y, LARGO - 32,
                        (g_.c_.jet() == 3 ? T("Jet: 3, grazie alle foto di Louie. ", "Jets: 3, thanks to the photos you took with Louie. ")
                                          : T("Jet: 2. ", "Jets: 2. ")) +
                            std::string(g_.c_.stato().turno().tempesta
                                            ? T("Tempesta: i rinforzi spuntano più vicini. ", "Storm: reinforcements surface closer. ")
                                            : "") +
                            T("Tutti salvi: raid annullato. Un carro perso: un danno in meno. Costa un turno.",
                              "All safe: raid canceled. One tank lost: one less damage. Takes one shift."),
                        ACQUA);
    elenco(t, scelte, 16, 432, LARGO - 32, 30, 35);
    return;
  }
  const Stato_fronte& s = fronte_->stato();
  const int ora = g_.libera_ ? scelte_[3] : Valle::giorno;
  g_.valle_.colori(p, ora);
  const bool fermo = schiera_ == 1 && !g_.pausa_ && !campo_.occupato();
  const int mira = g_.provato_ >= 0 && fronte_->posso(g_.provato_) ? g_.provato_ : fila_ + (dal_cielo_ ? 3 : 0);
  campo_.disegna(t, s, fermo ? mira : -1, ora, g_.libera_ ? ora == Valle::tramonto : g_.c_.stato().ora == 15);
  const auto linea = [&](int i) { return std::string(std::array{T("Nord", "North"), T("Centro", "Center"), T("Sud", "South")}[u(i)]); };
  if (schiera_ < 2)
    for (int i = 0; i < 3; ++i) {  // corazza, tacche e nome sotto ogni carro
      const int y = Campo::fila(i) + 40, c = campo_.corazza(i);
      const std::string nome = nome_carro(s.zona * 3 + i);
      const int w = std::max(112, 28 + g_.piccolo_.misura(nome));
      t.rettangolo(8, y, w, 26, NOTTE);
      t.cornice(8, y, w, 26, fermo && fila_ == i ? AMBRA : BORDO);
      stemma(t, 11, y + 4, s.zona * 3 + i, c ? AMBRA : SPENTO, 2);
      g_.piccolo_.scrivi(t, 33, y + 1, nome, c ? CREMA : SPENTO);
      for (int k = 0; k < 5; ++k) t.rettangolo(33 + k * 9, y + 16, 8, 6, k * 5 < c ? (c > 10 ? VERDE : ROSSO) : BORDO);
      for (int k = 0; k < std::min(9, fronte_->cronaca().uccise[u(i)]); ++k) t.rettangolo(82 + k * 4, y + 16, 2, 6, CREMA);
    }
  t.rettangolo(0, 0, LARGO, 28, NOTTE);
  t.rettangolo(0, 27, LARGO, 1, AMBRA);
  t.rettangolo(0, Campo::Y1, LARGO, ALTO - Campo::Y1, NOTTE);
  t.rettangolo(0, Campo::Y1, LARGO, 1, AMBRA);
  int px = g_.medio_.scrivi(t, 12, 5, T("Fronte di sabbia", "Sand Front"), AMBRA) + 18;
  px = g_.medio_.scrivi(t, px, 5, g_.area(s.zona), CREMA) + 18;
  px = g_.medio_.scrivi(t, px, 5, T("Turno ", "Turn ") + n(s.turno) + "/8", CREMA) + 8;
  for (int k = 0; k < 8; ++k) t.rettangolo(px + k * 11, 9, 9, 9, k < s.turno - 1 || s.esito ? SPENTO : k == s.turno - 1 ? AMBRA : TASTO);
  px += 106;
  px = g_.medio_.scrivi(t, px, 5, "Jet ", s.jet ? CREMA : SPENTO);
  for (int k = 0; k < s.jet; ++k)
    for (int j = 0; j < 9; ++j) {
      const int w = j < 3 ? 1 : j < 7 ? (j - 2) * 2 + 1 : 3;
      t.rettangolo(px + 6 + k * 16 - w / 2, 9 + j, w, 1, ACQUA);
    }
  px += s.jet * 16 + 16;
  if (s.tempesta) px = g_.medio_.scrivi(t, px, 5, T("Tempesta", "Storm"), ROSSO) + 18;
  if (a_tempo_ && schiera_ == 1) {
    t.rettangolo(px, 9, 102, 9, TASTO);
    t.rettangolo(px + 1, 10, std::max(0, mancano_) * 100 / TEMPO, 7, mancano_ < 50 ? ROSSO : VERDE);
  }
  g_.medio_.a_destra(t, LARGO - 12, 5,
                     g_.avviso_t_ ? g_.avviso_
                     : g_.libera_
                         ? T("Convoglio libero", "Free convoy")
                         : T("Giorno ", "Day ") + n(g_.c_.stato().giorno + 1) + "  " + (g_.c_.stato().ora == 9 ? "09:00" : "15:00"),
                     SPENTO);

  for (int o = 0; o < 6; ++o) {
    const int w = 157, bx = 8 + o * 158;
    const bool si = schiera_ == 1 && fronte_->posso(o);
    t.rettangolo(bx, 462, w - 3, 26, si && fermo && o == mira ? TASTO_VIVO : TASTO);
    t.cornice(bx, 462, w - 3, 26, si && o == suggerito_ && guida_ ? ACQUA : si && fermo && o == mira ? AMBRA : BORDO);
    const int tx = g_.medio_.scrivi(t, bx + 7, 467, n(o + 1) + " " + (o < 3 ? T("Carro ", "Tank ") : "Jet ") + linea(o % 3),
                                    !si     ? SPENTO
                                    : o < 3 ? CREMA
                                            : ACQUA);
    if (si)
      g_.medio_.a_destra(t, bx + w - 10, 467, tx > bx + w - 26 ? "" : "×" + n(o < 3 ? 1 : static_cast<long>(s.linee[u(o % 3)].size())),
                         SPENTO);
    if (schiera_ == 1) g_.zone_.push_back({bx, 462, w - 3, 26, [this, o] { ordina(o); }, 100 + o});
  }
  const auto tasto = [&](int i, std::string nome, Tasto k, Colore c) {
    g_.bottone(t, 8 + i * 158, 491, 154, 24, {std::move(nome), "", [this, k] { premi(k); }, c}, -1, false);
  };
  tasto(0, T("{Spazio} Fuoco!", "{Space} Fire!"), Tasto::spazio, AMBRA);
  tasto(1, std::string("{F} ") + (dal_cielo_ ? "Jet" : T("Cannone", "Cannon")), Tasto::getto, dal_cielo_ ? ACQUA : CREMA);
  tasto(2, std::string("{G} ") + T("Consiglio", "Advice"), Tasto::guida, guida_ ? ACQUA : CREMA);
  tasto(3, std::string("{R} ") + (a_tempo_ ? T("Tempo reale", "Real time") : T("A turni", "Turn-based")), Tasto::segnale,
        a_tempo_ ? ACQUA : CREMA);
  tasto(4, std::string("{J} ") + T("Ruolino", "Roster"), Tasto::taccuino, CREMA);
  tasto(5, std::string("{P} ") + T("Pausa", "Pause"), Tasto::pausa, CREMA);
  const auto [detto, tinta] = avviso();
  g_.medio_.paragrafo(t, 12, 519, LARGO - 24, detto, tinta, 1);

  if (schiera_ == 0) {  // il convoglio libero: si sceglie guardando il campo
    g_.zone_.clear();
    const int W = 560, X = 330, H = 58 + static_cast<int>(scelte.size()) * 34, Y = Campo::Y0 + (Campo::Y1 - Campo::Y0 - H) / 2;
    t.rettangolo(X, Y, W, H, NOTTE);
    t.cornice(X, Y, W, H, AMBRA);
    g_.grande_.scrivi(t, X + 18, Y + 10, T("Convoglio libero", "Free convoy"), AMBRA);
    elenco(t, scelte, X + 18, Y + 46, W - 36, 29, 34);
    return;
  }
  if (!g_.pausa_ && schiera_ != 3) return;
  g_.zone_.clear();
  const int W = 720, X = (LARGO - W) / 2, H = (schiera_ == 3 ? 256 : 92) + static_cast<int>(scelte.size()) * 34,
            Y = Campo::Y0 + (Campo::Y1 - Campo::Y0 - H) / 2;
  t.rettangolo(X, Y, W, H, NOTTE);
  t.cornice(X, Y, W, H, AMBRA);
  int y = Y + 44;
  if (schiera_ == 3) {
    const int persi = s.esito - CONVOGLIO_SALVO;
    const Cronaca_fronte& q = fronte_->cronaca();
    g_.grande_.scrivi(t, X + 20, Y + 10,
                      persi == 0   ? T("Convoglio al sicuro", "Convoy safe")
                      : persi == 1 ? T("Il convoglio passa", "The convoy gets through")
                                   : T("Fronte sfondato", "Front broken"),
                      persi == 0   ? VERDE
                      : persi == 1 ? AMBRA
                                   : ROSSO);
    g_.medio_.paragrafo(t, X + 20, y, W - 40,
                        persi == 0   ? T("Nessun carro perduto. Stanotte il raid non arriva.", "No tanks lost. No raid tonight.")
                        : persi == 1 ? T("Un carro perduto. Stanotte un danno in meno.", "One tank lost. One less damage tonight.")
                                     : T("Due carri perduti. Stanotte il raid passa.", "Two tanks lost. The raid gets through tonight."),
                        CREMA, 1);
    y += 26;
    for (int i = 0; i < 3; ++i) {
      const int z = s.zona * 3 + i, cy = y + i * 24, c = s.corazza[u(i)];
      stemma(t, X + 20, cy, z, c ? AMBRA : SPENTO);
      g_.medio_.scrivi(t, X + 46, cy + 1, nome_carro(z, !c), c ? CREMA : SPENTO);
      g_.medio_.scrivi(t, X + 230, cy + 1, c ? T("corazza ", "armor ") + n(c) + "/25" : T("perduto", "lost"),
                       c == 25 ? VERDE
                       : c     ? CREMA
                               : ROSSO);
      g_.medio_.scrivi(t, X + 370, cy + 1, T("formiche ", "ants ") + n(q.uccise[u(i)]), CREMA);
      g_.medio_.scrivi(t, X + 500, cy + 1, T("morsi ", "bites ") + n(q.morsi[u(i)]), q.morsi[u(i)] ? AMBRA : CREMA);
    }
    y += 82;
    // quante formiche in campo a ogni turno
    const int gx = X + 370, gw = 25;
    t.rettangolo(gx, y, gw * 8 + 2, 66, BUIO);
    for (std::size_t k = 0; k < q.pressione.size(); ++k) {
      const int h = std::min(60, q.pressione[k] * 5);
      t.rettangolo(gx + 2 + static_cast<int>(k) * gw, y + 64 - h, gw - 3, h, q.pressione[k] > 8 ? ROSSO : AMBRA);
    }
    g_.piccolo_.scrivi(t, gx, y + 69, T("Formiche in campo, turno per turno", "Ants on the field, turn by turn"), SPENTO);
    const std::array<std::pair<const char*, std::string>, 4> dati{
        {{T("Cannonate", "Cannon shots"), n(q.cannonate)},
         {T("Attacchi dei jet", "Jet strikes"), n(q.jet)},
         {T("Formiche colpite dal cielo", "Ants hit from the air"), n(q.per_jet)},
         {T("Carri che si potevano salvare", "Tanks that could be saved"), n(al_meglio_) + "/3"}}};
    for (std::size_t i = 0; i < dati.size(); ++i) {
      const int cy = y + static_cast<int>(i) * 19;
      g_.medio_.scrivi(t, X + 20, cy, dati[i].first, SPENTO);
      g_.medio_.a_destra(t, X + 340, cy, dati[i].second, CREMA);
    }
    y += 90;
  } else {
    g_.grande_.scrivi(t, X + 20, Y + 10, T("Pausa", "Paused"), AMBRA);
    y = g_.medio_.paragrafo(
            t, X + 20, y, W - 40,
            T("Un ordine per turno. Il carro colpisce la formica più vicina della sua linea, il jet le abbatte tutte. Poi "
              "avanzano: quelle con la barra rossa mordono e tolgono 10.",
              "One order per turn. A tank hits the nearest ant in its lane, a jet destroys them all. Then they advance: those "
              "under a red bar bite for 10."),
            CREMA, 2) +
        6;
  }
  elenco(t, scelte, X + 20, y, W - 40, 29, 34);
}
