// La discesa: comandi, quadro di bordo, pausa, ritorno alla campagna.
#include <algorithm>
#include <cstdio>

#include "app/sottoterra.hpp"
#include "nucleo/utile.hpp"

using namespace nucleo;
using namespace grafica;

namespace {
std::string secondi(int fotogrammi) {
  char b[16];
  std::snprintf(b, sizeof b, "%d,%d s", fotogrammi / 25, fotogrammi % 25 * 10 / 25);
  return b;
}
constexpr int RX = 712, RY = 38, RW = 240, RH = 150, FASCIA = 468;
}  // namespace

// Il minatore regala un getto per ogni promessa mantenuta, ogni prova superata vale una vita, due getti e sei secondi
Discesa Gioco::Nido::spedizione(const Campagna& c) const {
  const Stato& s = c.stato();
  const auto prove = std::count(s.prove.begin(), s.prove.end(), true);
  const auto promesse = std::count_if(s.fili.begin(), s.fili.end(), [](const Filo& f) { return f.aiutato; });
  return Discesa(g_.a_.nidi(), s.seme, static_cast<int>(prove), static_cast<int>(promesse), c.episodi() & RISERVA ? s.contea.taniche : 2,
                 true);
}

void Gioco::Nido::mostra() {
  formicaio_.riparti();
  formicaio_.copre(g_.c_.stato().gallerie[g_.c_.stato().seme % 4],
                   g_.c_.stato().gallerie[static_cast<std::size_t>(4 + g_.c_.stato().seme / 4 % 2)]);
  formicaio_.passo(*discesa_);
}

void Gioco::Nido::entra() {
  if (g_.c_.stato().fase != Fase::finale) return;
  discesa_.emplace(spedizione(g_.c_));
  mostra();
  g_.tenuti_.clear();
  g_.pausa_ = carta_ = false;
  g_.scelta_ = 0;
  g_.vista_ = Vista::scena;
  passi_meta_ = 0;
  g_.suoni_.push_back("suono/met");
}

// Dalla spedizione conclusa all'epilogo; ritirarsi riporta alla scelta finale
void Gioco::Nido::lascia() {
  const int esito = discesa_->stato().esito, soccorsi = discesa_->stato().soccorsi;
  discesa_.reset();
  g_.tenuti_.clear();
  g_.pausa_ = carta_ = false;
  g_.scelta_ = 0;
  if (esito) g_.scegli(esito == 1 ? (soccorsi ? NIDO_PERSO + soccorsi : NIDO_VINTO) : NIDO_PERSO);
}

// ---- Annali e salvataggio ------------------------------------------------------------------------------------------

std::optional<Schermata::InCorso> Gioco::Nido::prova() const {
  const auto& s = discesa_->stato();
  return voto(Annali::discesa, s.esito == 1, 100. * s.vita / std::max(1, 4 + s.bonus), g_.libera_, &*discesa_, s.esito);
}

void Gioco::Nido::scrivi(std::ostream& f) const {  // la spedizione si salva come elenco di mosse, e si rigioca al caricamento
  f << '\n' << aperta();
  if (!aperta()) return;
  f << ' ' << discesa_->tempo() << ' ' << discesa_->mosse().size();
  for (const auto& m : discesa_->mosse()) f << ' ' << m.tempo << ' ' << m.tipo << ' ' << m.dato;
}

bool Gioco::Nido::leggi(std::istream& f, int versione, const Campagna& c, Ripresa& r) {
  int si = 0, tempo = 0;
  std::size_t quante = 0;
  if (versione < 2) return true;
  if (!(f >> si)) return false;
  if (!si) return true;
  if (c.stato().fase != Fase::finale || !(f >> tempo >> quante) || quante > 200000) return false;
  std::vector<Mossa> mosse(quante);
  for (auto& m : mosse)
    if (!(f >> m.tempo >> m.tipo >> m.dato)) return false;
  Discesa d = spedizione(c);
  if (!d.ripeti(mosse, tempo) || d.stato().esito) return false;
  r = [this, d] {
    discesa_ = d;
    mostra();
    passi_meta_ = static_cast<int>(strada(discesa_->grotta(), discesa_->stato().pos, discesa_->meta()).size());
    g_.pausa_ = true;
  };
  return true;
}

// ---- Comandi -------------------------------------------------------------------------------------------------------

void Gioco::Nido::sospendi(bool ferma) {
  if (ferma && !discesa_->stato().esito) g_.pausa_ = true;
}

void Gioco::Nido::spara() {
  if (discesa_->stato().fuoco && !discesa_->stato().attesa) g_.suoni_.push_back("suono/wooosh");
  discesa_->spara();
}

void Gioco::Nido::usa() {
  if (!discesa_->vicino()) return;
  discesa_->usa();
  g_.suoni_.push_back(discesa_->stato().esito ? "suono/exp" : "suono/elbell");
}

std::vector<Gioco::Voce> Gioco::Nido::voci() {
  if (discesa_->stato().esito) return {{T("Torna in superficie", "Back to the surface"), "", [this] { lascia(); }, CREMA}};
  auto v = voci_di_pausa("Spedizione salvata", "Expedition saved");
  v.push_back(voce_lingua());
  v.push_back({T("Ritirati: torna alla scelta finale", "Withdraw: back to the final decision"), "", [this] { lascia(); }, CREMA});
  return v;
}

void Gioco::Nido::premi(Tasto k) {
  if (g_.pausa_ || discesa_->stato().esito) {
    if (discesa_->stato().esito == 0 && (k == Tasto::esc || k == Tasto::pausa)) {
      g_.pausa_ = false;
      return;
    }
    menu(voci(), k);
    return;
  }
  switch (k) {
    case Tasto::esc:
      if (carta_) {
        carta_ = false;
        break;
      }
      [[fallthrough]];
    case Tasto::pausa:
      g_.pausa_ = true;
      g_.scelta_ = 0;
      g_.tenuti_.clear();
      break;
    case Tasto::mappa: carta_ = !carta_; break;
    case Tasto::guida:
      if (discesa_->stato().pista.empty()) discesa_->segui();
      else discesa_->ferma();
      break;
    case Tasto::spazio: spara(); break;
    case Tasto::usa:
    case Tasto::invio: usa(); break;
    case Tasto::segnale: discesa_->cambia_meta(); break;
    case Tasto::getto: discesa_->getto(!discesa_->stato().breve); break;
    case Tasto::salva: salva("Spedizione salvata", "Expedition saved"); break;
    case Tasto::carica: carica(); break;
    default: break;
  }
}

void Gioco::Nido::clic(int px, int py) {
  if (g_.pausa_ || discesa_->stato().esito) return;
  int x = formicaio_.mondo_x(px), y = formicaio_.mondo_y(py);
  if (carta_) {
    x = (px - 16) * 1600 / 640;
    y = (py - 56) * 999 / 400;
  } else if (px >= RX && px < RX + RW && py >= RY && py < RY + RH) {
    x = (px - RX) * 1600 / RW;
    y = (py - RY) * 999 / RH;
  } else if (py < 30 || py >= FASCIA) return;
  if (const int c = discesa_->cella(x, y); c >= 0) discesa_->vai(c);
}

void Gioco::Nido::passo() {
  if (g_.pausa_ || discesa_->stato().esito) return;
  const Avviso prima = discesa_->stato().avviso;
  const int morsi = discesa_->bilancio().morsi;
  discesa_->passo(g_.tenuti_.empty() ? -1 : g_.tenuti_.back());
  formicaio_.passo(*discesa_);
  const Spedizione& s = discesa_->stato();
  if (s.avviso == Avviso::allarme && prima != Avviso::allarme) g_.suoni_.push_back("suono/ants");
  if (discesa_->bilancio().morsi > morsi) g_.suoni_.push_back("suono/hurt1");
  if (s.esito) {
    g_.suoni_.push_back("suono/exp");
    g_.scelta_ = 0;
    carta_ = false;
    g_.tenuti_.clear();
  } else if (s.armata && s.conto % std::max(5, 25 - (2400 + s.bonus * 150 - s.conto) / 300 * 3) == 0) g_.suoni_.push_back("suono/click");
  if (discesa_->tempo() % 8 == 1) passi_meta_ = static_cast<int>(strada(discesa_->grotta(), s.pos, discesa_->meta()).size());
}

std::string Gioco::Nido::avviso() const {
  const Spedizione& s = discesa_->stato();
  if (s.avviso != Avviso::allarme && discesa_->vicino()) return T("Obiettivo raggiunto. Premi {E}.", "Destination reached. Press {E}.");
  switch (s.avviso) {
    case Avviso::inizio:
      return T("Indica una meta sulla scena o premi {G} per seguire la pista.",
               "Pick a spot in the scene or press {G} to follow the trail.");
    case Avviso::cammina: return T("In marcia. La guida si ferma a contatto col nemico.", "Moving. Guidance stops on enemy contact.");
    case Avviso::fermo: return T("Fermo. Indica una meta o premi {G}.", "Stopped. Pick a destination or press {G}.");
    case Avviso::allarme: return T("Formica a tiro! Premi {Spazio}.", "Ant in range! Press {Space}.");
    case Avviso::libero: return T("Passaggio libero. Riprendi la pista con {G}.", "Clear. Resume the trail with {G}.");
    case Avviso::mancato: return T("Fuori portata. Aspetta il segnale di attacco.", "Out of range. Wait for the attack signal.");
    case Avviso::vuoto: return T("Serbatoio vuoto. Cerca un kit verde.", "Tank empty. Find a green kit.");
    case Avviso::morso: return T("Morso! Cerca un kit di soccorso.", "Bitten! Find a supply kit.");
    case Avviso::pronto: return T("Sei arrivato.", "You are there.");
    case Avviso::fuga: return T("Carica innescata. Torna al pozzo!", "Charge armed. Back to the shaft!");
    case Avviso::kit: return T("Rifornimento: quattro getti in più e cure sul posto.", "Supplies: four extra bursts and first aid.");
    case Avviso::salvo:
      return T("Il minatore è al sicuro. Hai recuperato il suo combustibile.", "The miner is safe. You recovered his fuel.");
    case Avviso::radio:
      return T("Trasmettitore acceso. Metà delle inseguitrici seguirà il segnale.",
               "Transmitter live. Half the pursuers will follow the signal.");
  }
  return {};
}

// ---- Disegno -------------------------------------------------------------------------------------------------------

void Gioco::Nido::quadro(Tela& t) {
  const Spedizione& s = discesa_->stato();
  // in alto: livello, vita, serbatoio, distanza
  Formicaio::velo(t, 0, 0, LARGO, 30);
  t.rettangolo(0, 30, LARGO, 1, AMBRA);
  int px = g_.medio_.scrivi(t, 12, 7, T("Livello ", "Level ") + n(s.piano + 1) + "/2", AMBRA) + 20;
  px = g_.medio_.scrivi(t, px, 7, T("Vita", "Health"), CREMA) + 8;
  for (int i = 0; i < 4 + s.bonus; ++i) t.rettangolo(px + i * 11, 9, 8, 13, i < s.vita ? (s.vita <= 1 ? ROSSO : VERDE) : BORDO);
  px += (4 + s.bonus) * 11 + 20;
  px = g_.medio_.scrivi(t, px, 7, T("Serbatoio", "Tank"), CREMA) + 8;
  for (int i = 0; i < std::min(48, s.fuoco); ++i) t.rettangolo(px + i / 2 * 8 + i % 2 * 3, 9, 3, 13, s.fuoco <= 2 ? ROSSO : AMBRA);
  px = std::max(px + std::min(24, (s.fuoco + 1) / 2) * 8 + 8, 440);
  g_.medio_.scrivi(t, px, 7, s.breve || s.fuoco == 1 ? T("getto breve", "short burst") : T("getto lungo", "long burst"), SPENTO);
  g_.medio_.a_destra(t, LARGO - 12, 7, T("Meta: ", "Goal: ") + n(passi_meta_) + T(" passi", " steps"), s.devia ? VIOLA : CREMA);
  // il radar
  t.rettangolo(RX - 2, RY - 2, RW + 4, RH + 4, BORDO);
  formicaio_.carta(t, *discesa_, RX, RY, RW, RH, true);
  if (formicaio_.esteso(s.piano)) g_.piccolo_.a_destra(t, RX + RW - 4, RY + RH - 16, T("radar esteso", "wide radar"), VERDE);
  if (s.armata) {
    const bool poco = s.conto < 750;
    const int w = 168;
    t.rettangolo((LARGO - w) / 2, 40, w, 38, NOTTE);
    t.cornice((LARGO - w) / 2, 40, w, 38, poco ? ROSSO : AMBRA);
    g_.grande_.al_centro(t, LARGO / 2, 47, secondi(s.conto), poco && s.conto % 25 < 12 ? BIANCO : poco ? ROSSO : AMBRA);
  }
  // in basso: che cosa fare, che cosa succede, comandi
  Formicaio::velo(t, 0, FASCIA, LARGO, ALTO - FASCIA);
  t.rettangolo(0, FASCIA, LARGO, 1, AMBRA);
  std::string capo = s.armata  ? T("Raggiungi il pozzo", "Reach the shaft")
                     : s.piano ? T("Trova la regina", "Find the queen")
                               : T("Scendi nella tana", "Descend into the nest");
  std::string sotto =
      s.armata  ? T("Torna all’ingresso e risali prima dello scoppio.", "Return to the entrance and climb out before the blast.")
      : s.piano ? T("Innesca la carica nella sua camera, poi torna indietro.", "Arm the charge in her chamber, then get back out.")
                : T("Il riquadro dorato è il passaggio. I kit verdi curano e riforniscono.",
                    "The gold frame marks the way down. Green kits heal and refuel.");
  if (s.devia) {
    capo = s.piano ? T("Accendi il diversivo", "Switch on the decoy") : T("Salva il minatore", "Save the miner");
    sotto = s.piano ? T("Una radio accesa dimezza lo sciame al ritorno.", "A live radio halves the swarm on the way back.")
                    : T("«Qui pozzo nove… la mia lampada si sta spegnendo.»", "“Shaft nine here… my lamp is dying.”");
  }
  g_.grande_.scrivi(t, 14, FASCIA + 5, capo, s.devia ? VIOLA : AMBRA);
  g_.medio_.scrivi(t, 14, FASCIA + 31, avviso(),
                   s.avviso == Avviso::allarme || s.avviso == Avviso::morso || s.avviso == Avviso::vuoto ? ROSSO : ACQUA);
  g_.piccolo_.scrivi(t, 14, FASCIA + 51, sotto, SPENTO);
  const auto tasto = [&](int i, const std::string& nome, bool attivo, Colore c, std::function<void()> f) {
    const int w = 118, x = LARGO - 14 - (3 - i % 3) * (w + 6) + 6, y = FASCIA + 8 + i / 3 * 30;
    g_.bottone(t, x, y, w, 26, {nome, "", std::move(f), attivo ? c : static_cast<Colore>(BORDO)}, -1, false);
  };
  tasto(0, s.pista.empty() ? T("{G}  Pista", "{G}  Trail") : T("{G}  Fermo", "{G}  Stop"), true, CREMA, [this] { premi(Tasto::guida); });
  tasto(1, T("{Spazio} Fuoco", "{Space} Flame"), s.fuoco > 0 && !s.attesa, s.avviso == Avviso::allarme ? ROSSO : CREMA,
        [this] { premi(Tasto::spazio); });
  tasto(2,
        std::string("{E}  ") + (s.devia    ? (s.piano ? T("Accendi", "Enable") : T("Soccorri", "Rescue"))
                                : s.armata ? T("Risali", "Ascend")
                                : s.piano  ? T("Innesca", "Arm")
                                           : T("Scendi", "Descend")),
        discesa_->vicino(), AMBRA, [this] { premi(Tasto::usa); });
  tasto(3, std::string("{F}  ") + (s.breve ? T("Lungo", "Long") : T("Breve", "Short")), s.fuoco > 1, CREMA,
        [this] { premi(Tasto::getto); });
  tasto(4,
        std::string("{R}  ") + (s.devia   ? T("Rinuncia", "Give up")
                                : s.piano ? T("Diversivo", "Decoy")
                                          : T("SOS", "SOS")),
        discesa_->segnale_attivo(), VIOLA, [this] { premi(Tasto::segnale); });
  tasto(5, T("{M}  Carta", "{M}  Map"), true, CREMA, [this] { premi(Tasto::mappa); });
}

void Gioco::Nido::carta(Tela& t) {
  const Spedizione& s = discesa_->stato();
  g_.titolo(t, s.piano ? T("La tana della regina", "The queen’s nest") : T("Primo livello", "First level"));
  g_.zone_.back().fai = [this] { carta_ = false; };
  formicaio_.carta(t, *discesa_, 16, 56, 640, 400, false);
  t.cornice(15, 55, 642, 402, BORDO);
  constexpr int X = 676;
  int y = 58;
  const auto voce = [&](Colore c, const std::string& r) {
    t.rettangolo(X, y + 3, 10, 10, c);
    y = g_.medio_.paragrafo(t, X + 18, y, 250, r, CREMA) + 8;
  };
  voce(BIANCO, T("Tu", "You"));
  voce(AMBRA, s.armata  ? T("Il pozzo per risalire", "The shaft out")
              : s.piano ? T("La camera della regina", "The queen’s chamber")
                        : T("Il passaggio verso il basso", "The way down"));
  if (discesa_->segnale_attivo())
    voce(VIOLA, (s.piano ? std::string(T("Diversivo", "Decoy")) : std::string(T("Minatore disperso", "Missing miner"))) + T(": +", ": +") +
                    n(s.giro) + T(" passi dall’ingresso", " steps from the entrance"));
  voce(ACQUA, T("Kit: quattro getti e una vita", "Kits: four bursts and one health"));
  voce(ROSSO, formicaio_.esteso(s.piano) ? T("Formiche: il radar copre tutto il livello", "Ants: the radar covers the whole level")
                                         : T("Formiche entro la portata del radar", "Ants within radar range"));
  y += 8;
  g_.medio_.paragrafo(
      t, X, y, 268,
      T("Clicca su una galleria per raggiungerla. Il tempo continua a scorrere.", "Click a tunnel to go there. The clock keeps running."),
      SPENTO);
  g_.medio_.scrivi(t, 16, 470, avviso(), s.avviso == Avviso::allarme ? ROSSO : ACQUA);
  if (s.armata) g_.grande_.a_destra(t, 656, 466, secondi(s.conto), s.conto < 750 ? ROSSO : AMBRA);
}

void Gioco::Nido::disegna(Tela& t, Tavolozza& p, float frazione) {
  const Spedizione& s = discesa_->stato();
  formicaio_.disegna(t, *discesa_, g_.pausa_ || s.esito ? 1 : frazione);
  formicaio_.colori(p, *discesa_);
  if (carta_) {
    carta(t);
    return;
  }
  quadro(t);
  if (!g_.pausa_ && !s.esito) return;
  g_.zone_.clear();
  const int W = 560, X = (LARGO - W) / 2, H = s.esito ? 236 : 396, Y = 40 + (428 - H) / 2;
  t.rettangolo(X, Y, W, H, NOTTE);
  t.cornice(X, Y, W, H, AMBRA);
  const char* capo = !s.esito        ? T("Pausa", "Paused")
                     : s.esito == 1  ? T("La terra si richiude", "The earth seals shut")
                     : s.esito == -1 ? T("Travolto dallo sciame", "Overrun by the swarm")
                                     : T("Tempo scaduto", "Time’s up");
  g_.grande_.scrivi(t, X + 20, Y + 14, capo, s.esito < 0 ? ROSSO : AMBRA);
  std::string testo = !s.esito ? T("Il conto alla rovescia è fermo.", "The countdown is stopped.")
                               : T("Nessuna risposta dal sottosuolo.", "No reply from below.");
  if (s.esito == 1)
    testo = std::string(T("Il pozzo crolla alle tue spalle. ", "The shaft collapses behind you. ")) +
            (s.soccorsi & 1 ? T("Un minatore torna a casa.", "A miner goes home.")
                            : T("Resta un appello senza risposta.", "One call went unanswered.")) +
            (s.soccorsi & 2 ? T(" La radio trasmette ancora.", " The radio is still on air.") : "");
  int y = g_.medio_.paragrafo(t, X + 20, Y + 46, W - 40, testo, CREMA) + 10;
  const Bilancio& b = discesa_->bilancio();
  const std::array<std::pair<const char*, std::string>, 6> dati{{{T("Tempo sottoterra", "Time underground"), secondi(discesa_->tempo())},
                                                                 {T("Passi", "Steps"), n(b.passi)},
                                                                 {T("Formiche bruciate", "Ants burned"), n(s.uccise)},
                                                                 {T("Getti", "Bursts"), n(b.getti)},
                                                                 {T("Morsi", "Bites"), n(b.morsi)},
                                                                 {T("Kit raccolti", "Kits collected"), n(b.kit)}}};
  for (std::size_t i = 0; i < dati.size(); ++i) {
    const int x = X + 20 + static_cast<int>(i % 2) * 265, yy = y + static_cast<int>(i / 2) * 22;
    g_.medio_.scrivi(t, x, yy, dati[i].first, SPENTO);
    g_.medio_.a_destra(t, x + 235, yy, dati[i].second, CREMA);
  }
  y += 82;
  elenco(t, voci(), X + 20, y, W - 40, 30, 36);
}
