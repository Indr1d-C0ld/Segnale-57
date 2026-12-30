// L'incendio: la pietra di Biff, il filmato, la lotta col fuoco a turni o in tempo reale, il rapporto finale.
// La serie libera ha sei allarmi, da tre a otto focolai.
#include <algorithm>
#include <cmath>

#include "app/fuoco.hpp"
#include "nucleo/utile.hpp"

using namespace nucleo;
using namespace grafica;

namespace {
constexpr int CADUTA = 34;  // quanto si guarda la stanza prima del rapporto
constexpr int CASA = 24;    // casa del Doc, sulla carta
// clang-format off
constexpr std::array<std::array<std::array<const char*, 2>, ZONE>, 4> COSE{{
    {{{"Campione", "Sample"}, {"Lampada", "Lamp"}, {"Armadio", "Cabinet"}, {"Divano", "Sofa"}, {"Assi", "Boards"}, {"Zoccolo", "Skirting"},
      {"Tappeto", "Rug"}, {"Tavolino", "Table"}}},
    {{{"Valvole", "Tubes"}, {"Quadrante", "Meter"}, {"Davanzale", "Ledge"}, {"Ampli", "Amp"}, {"Mensola", "Shelf"}, {"Pulsanti", "Buttons"},
      {"Cavi", "Cables"}, {"Microfono", "Mic"}}},
    {{{"Telefono", "Phone"}, {"Balaustra", "Railing"}, {"Royal", "Royal"}, {"Sottomano", "Blotter"}, {"Risme", "Reams"},
      {"Scrivania", "Desk"}, {"Pavimento", "Floor"}, {"Cancelletto", "Gate"}}},
    {{{"Bancone", "Bench"}, {"Lavandino", "Sink"}, {"Cassetti", "Drawers"}, {"Bunsen", "Bunsen"}, {"Teca", "Case"}, {"Bilancia", "Scales"},
      {"Storta", "Retort"}, {"Serpentina", "Coil"}}}
}};
// clang-format on
// saetta, goccia, fiocco: sette righe da cinque pixel
constexpr std::array<std::array<std::uint8_t, 7>, 3> SEGNI{
    {{2, 4, 12, 31, 6, 4, 8}, {4, 4, 14, 14, 31, 31, 14}, {4, 21, 14, 31, 14, 21, 4}}};
void segnetto(Tela& t, int x, int y, int quale, Colore c) {
  for (int j = 0; j < 7; ++j)
    for (int i = 0; i < 5; ++i)
      if (SEGNI[u(quale)][u(j)] >> (4 - i) & 1) t.rettangolo(x + i * 2, y + j * 2, 2, 2, c);
}
}  // namespace

void Gioco::Fuoco::entra(bool libero, int allarme) {
  if (!libero && !g_.c_.incendio()) return;
  if (libero && allarme == 0) {
    serie_.clear();
    ++g_.libere_;
  }
  g_.libera_ = libero;
  allarme_ = allarme;
  sala_ = -1;
  quaderno_ = tempo_reale_ = mira_libera_ = iniziato_ = g_.pausa_ = false;
  g_.scelta_ = 0;
  g_.vista_ = Vista::scena;
  capitolo_ = 0;
  if (libero)
    accendi((g_.c_.stato().seme * 1664525u + static_cast<std::uint32_t>(g_.libere_) * 977u + static_cast<std::uint32_t>(allarme) * 131u) %
                1000000u,
            3 + allarme, allarme % 4);
  else {
    g_.stanza_.arreda(0, 28);
    g_.suoni_.push_back("suono/elbell");
  }
}

void Gioco::Fuoco::entra_sala() {
  const Rogo* a = g_.c_.rogo();
  if (!a) return;
  sala_ = a->sala;
  g_.libera_ = false;
  quaderno_ = tempo_reale_ = mira_libera_ = iniziato_ = g_.pausa_ = false;
  g_.scelta_ = 0;
  g_.tenuti_.clear();
  accendi(g_.seme_sala(g_.c_, *a), a->livello, a->sala + 1, a->isolata);
  g_.suoni_.push_back("suono/met");
}

const char* Gioco::Fuoco::cosa_brucia(int zona) const { return COSE[u(fuoco_->stanza())][u(zona)][g_.t_.italiano ? 0 : 1]; }

void Gioco::Fuoco::accendi(std::uint32_t seme, int focolai, int pianta, bool isolata) {
  capitolo_ = 2;
  fuoco_.emplace(seme, focolai, pianta, isolata);
  if (pianta || g_.stanza_.pianta() || g_.stanza_.vuota()) g_.stanza_.arreda(pianta, g_.fondo_pianta(pianta));
  gx_ = fuoco_->pianta().x[0];
  gy_ = fuoco_->pianta().y[0] + Incendio::BOCCA;
  gvx_ = gvy_ = 0;
  burst_ = fine_ = scosse_viste_ = 0;
}

void Gioco::Fuoco::lascia(int esito) {
  const int id = (quaderno_ ? QUADERNO_SALVO : FUOCO_SPENTO) + (esito == 1 ? 0 : 1);
  fuoco_.reset();
  capitolo_ = -1;
  g_.tenuti_.clear();
  g_.pausa_ = false;
  g_.scelta_ = 0;
  g_.stanza_.arreda(0, 28);
  if (std::exchange(sala_, -1) >= 0) {
    g_.vista_ = Vista::paese;
    g_.scheda_ = Scheda::roghi;
    if (esito) g_.muovi_paese(esito == 1 ? ROGO_SPENTO : ROGO_PERSO);
    return;
  }
  if (!std::exchange(g_.libera_, false) && esito) g_.scegli(id);
}

void Gioco::Fuoco::chiudi() {
  fuoco_.reset();
  capitolo_ = sala_ = -1;
  g_.stanza_.arreda(0, 28);
}

// ---- Quello che si vede e si sente intorno --------------------------------------------------------------------------

const char* Gioco::Fuoco::ambiente() const {
  if (g_.pausa_) return nullptr;
  return (capitolo_ == 2 && !fuoco_->stato().esito) || (capitolo_ == 1 && film_q_ >= Stanza::SCOPPIO) ? "suono/fire" : nullptr;
}

int Gioco::Fuoco::dove() const { return g_.libera_ ? 0 : sala_ >= 0 ? sale()[u(sala_)].luogo : CASA; }

void Gioco::Fuoco::inquadra(Quadro& q) const {
  if (capitolo_ == 0 && q.attore < 0) q.attore = 3;  // Biff, a meno che non parli qualcun altro
}

// ---- Annali e salvataggio ------------------------------------------------------------------------------------------

std::optional<Schermata::InCorso> Gioco::Fuoco::prova() const {
  if (!fuoco_ || capitolo_ != 2) return {};
  const auto& s = fuoco_->stato();
  const auto& r = fuoco_->cronaca();
  return voto(Annali::incendio, s.esito == 1, 100. * r.a_segno / std::max(1, r.a_segno + r.a_vuoto), g_.libera_, &*fuoco_, s.esito);
}

void Gioco::Fuoco::scrivi(std::ostream& f) const {
  const bool si = capitolo_ == 2 && !g_.libera_;
  f << '\n' << (si ? sala_ + 2 : 0);  // 1 casa del Doc, da 2 le stanze del paese
  if (!si) return;
  f << ' ' << quaderno_ << ' ' << tempo_reale_ << ' ' << iniziato_ << ' ' << burst_ << ' ' << fuoco_->stato().tempo << ' '
    << fuoco_->registro().size();
  for (const Ordine& o : fuoco_->registro()) f << ' ' << o.tempo << ' ' << o.tipo << ' ' << o.a << ' ' << o.b;
}

bool Gioco::Fuoco::leggi(std::istream& f, int versione, const Campagna& c, Ripresa& r) {
  int quale = 0, tempo = 0;
  std::size_t quanti = 0;
  if (versione < 5) return true;
  if (!(f >> quale)) return false;
  if (!quale) return true;
  const Rogo* a = quale > 1 && versione > 10 ? c.rogo() : nullptr;
  if (quale > 4 || (quale == 1 ? !c.incendio() : !a || a->sala != quale - 2 || !contiene(c.gesti(), ROGO_SPENTO))) return false;
  std::array<int, 4> come{};  // quaderno, tempo reale, iniziato, passi alla fine del turno
  for (int& k : come)
    if (!(f >> k) || k < 0 || k > Incendio::TURNO) return false;
  if (!(f >> tempo >> quanti) || tempo < 0 || tempo > 1000000 || quanti > 100000) return false;
  std::vector<Ordine> o(quanti);
  for (Ordine& k : o)
    if (!(f >> k.tempo >> k.tipo >> k.a >> k.b)) return false;
  Incendio q = a ? Incendio(seme_sala(c, *a), a->livello, a->sala + 1, a->isolata) : Incendio(c.stato().seme, come[0] ? 4 : 2);
  if (!q.ripeti(o, tempo)) return false;
  r = [this, q, quale, come] {
    accendi(q.seme(), q.focolai(), q.stanza());
    fuoco_ = q;
    sala_ = quale - 2;
    quaderno_ = come[0];
    tempo_reale_ = come[1];
    iniziato_ = come[2];
    burst_ = come[3];
    mira_libera_ = false;
    scosse_viste_ = fuoco_->stato().scosse;
    for (int i = 0; i < 40; ++i) g_.stanza_.passo(&*fuoco_, gx_, gy_ - Incendio::BOCCA);  // il fuoco riprende corpo
    g_.pausa_ = !fuoco_->stato().esito;
  };
  return true;
}

// ---- Comandi -------------------------------------------------------------------------------------------------------

void Gioco::Fuoco::sospendi(bool ferma) {
  if (!ferma || capitolo_ != 2 || !tempo_reale_ || fuoco_->stato().esito) return;
  g_.pausa_ = true;
  g_.scelta_ = 0;
}

void Gioco::Fuoco::ordina(int tipo, int a, int b) {
  if (capitolo_ != 2 || g_.pausa_ || fuoco_->stato().esito || (!tempo_reale_ && burst_)) return;
  if (!fuoco_->ordina(tipo, a, b)) {
    if (tipo != Ordine::attrezzo && fuoco_->stato().stordito) g_.suoni_.push_back("suono/tick");
    return;
  }
  if (tipo == Ordine::zona) {
    gx_ = fuoco_->pianta().x[u(a)];
    gy_ = fuoco_->pianta().y[u(a)] + Incendio::BOCCA;
    gvx_ = gvy_ = 0;
  }
  if (tipo == Ordine::zona || tipo == Ordine::libero) g_.suoni_.push_back(fuoco_->stato().schiumogeno ? "suono/compair" : "suono/wooosh");
  else if (tipo != Ordine::attendi) g_.suoni_.push_back("suono/click");
  if (tipo == Ordine::attrezzo) return;  // cambiare attrezzo non costa tempo
  iniziato_ = true;
  if (!tempo_reale_) burst_ = Incendio::TURNO;
}

void Gioco::Fuoco::passo() {
  if (capitolo_ == 0) {
    g_.scena_.passo(g_.quadro());
    return;
  }
  if (capitolo_ == 1) {
    if (g_.pausa_) return;
    ++film_t_;
    g_.stanza_.passo(nullptr, 0, 0);
    if (film_q_ + 1 < Stanza::FILMATO) {
      if (film_t_ % 5 == 0 || film_t_ % 5 == 2) {
        g_.stanza_.filma(++film_q_);
        if (film_q_ == Stanza::SCOPPIO) {
          g_.suoni_.push_back("suono/met");
          film_t_ = 0;
        }
      }
    } else if (film_t_ > 50) accendi(g_.c_.stato().seme, quaderno_ ? 4 : 2);
    return;
  }
  if (g_.pausa_) return;
  const Stato_incendio& s = fuoco_->stato();
  if (mira_libera_ && !s.esito) {
    const auto d = [&](int piu, int meno) {
      return static_cast<int>(std::count(g_.tenuti_.begin(), g_.tenuti_.end(), piu) -
                              std::count(g_.tenuti_.begin(), g_.tenuti_.end(), meno));
    };
    if (!g_.tenuti_.empty() || gvx_ || gvy_) {
      inerzia(gx_, gvx_, d(1, 3), 40, 300);
      inerzia(gy_, gvy_, d(2, 0), 165, 240);
    } else if ((g_.mx_ != mira_x_ || g_.my_ != mira_y_) && g_.my_ >= Stanza::Y0 && g_.my_ < Stanza::Y1) {
      gx_ = g_.mx_ / 3;
      gy_ = (g_.my_ - Stanza::Y0) / 3 + Stanza::RIGA + Incendio::BOCCA;
    }
    mira_x_ = g_.mx_;
    mira_y_ = g_.my_;
  }
  if (s.esito) {
    if (fine_ < CADUTA && ++fine_ == CADUTA) {
      g_.scelta_ = 0;
      g_.suoni_.push_back(s.esito == 1 ? "suono/elbell" : "suono/hurt2");
      if (g_.libera_) serie_.push_back(s.esito);
    }
  } else if (tempo_reale_ || burst_) {
    if (burst_) --burst_;
    fuoco_->passo();
    if (s.scosse > scosse_viste_) {
      g_.suoni_.push_back("suono/hurt1");
      scosse_viste_ = s.scosse;
    }
    if (s.esito) burst_ = 0;
  }
  g_.stanza_.passo(&*fuoco_, gx_, gy_ - Incendio::BOCCA);
}

std::vector<Gioco::Voce> Gioco::Fuoco::voci() {
  std::vector<Voce> v;
  const auto metti = [&](std::string s, std::function<void()> f, Colore c = CREMA) { v.push_back({std::move(s), "", std::move(f), c}); };
  if (capitolo_ == 0) {
    const auto via = [this](bool q) {
      quaderno_ = q;
      capitolo_ = 1;
      film_q_ = film_t_ = 0;
      g_.scelta_ = 0;
      g_.stanza_.filma(0);
      g_.suoni_.push_back("suono/click");
    };
    metti(T("Avverti Biff · due focolai, carica +1", "Warn Biff · two fires, charge +1"), [via] { via(false); });
    metti(
        T("Salva il suo quaderno · quattro focolai, carica e fiducia +1", "Save his notebook · four fires, charge and trust +1"),
        [via] { via(true); }, AMBRA);
    metti(T("Torna al distretto", "Back to the district"), [this] {
      capitolo_ = -1;
      g_.scelta_ = 0;
    });
    return v;
  }
  const int e = fuoco_->stato().esito;
  if (e) {
    if (sala_ >= 0) {
      metti(e == 1 ? T("Torna in paese", "Back to town") : T("Esci all’aria", "Get out into the air"), [this, e] { lascia(e); });
      return v;
    }
    if (!g_.libera_) {
      metti(e == 1 ? T("Torna alla campagna", "Return to campaign") : T("Apri gli occhi", "Open your eyes"), [this, e] { lascia(e); });
      return v;
    }
    if (e == 1 && allarme_ < 5)
      metti(T("Prossimo allarme: ", "Next alarm: ") + n(allarme_ + 4) + T(" focolai", " fires"), [this] {
        const bool r = tempo_reale_;
        entra(true, allarme_ + 1);
        tempo_reale_ = r;
      });
    else if (e == 1) metti(T("Nuova serie", "New series"), [this] { entra(true, 0); });
    else
      metti(T("Riprova l’allarme", "Retry this alarm"), [this] {
        const bool r = tempo_reale_;
        entra(true, allarme_);
        tempo_reale_ = r;
      });
    metti(T("Torna al gioco", "Back to the game"), [this] { lascia(0); });
    return v;
  }
  v = voci_di_pausa("Incendio salvato", "Fire saved");
  v.push_back(voce_lingua());
  if (g_.libera_ || !iniziato_)
    metti(g_.libera_   ? T("Lascia la prova", "Leave practice")
          : sala_ >= 0 ? T("Torna al centralino", "Back to the switchboard")
                       : T("Torna al distretto", "Back to the district"),
          [this] { lascia(0); });
  else
    metti(
        sala_ >= 0 ? T("Ritirati: la stanza è perduta", "Retreat: the room is lost")
                   : T("Scappa: ti risvegli al Melville", "Run: you wake up at Melville"),
        [this] { lascia(-1); }, ROSSO);
  return v;
}

void Gioco::Fuoco::premi(Tasto k) {
  const bool numero = k >= Tasto::n1 && k <= Tasto::n9;
  const int cifra = numero ? static_cast<int>(k) - static_cast<int>(Tasto::n1) : -1;
  if (capitolo_ == 1) {  // il filmato: pausa, o si salta
    if (k == Tasto::pausa) g_.pausa_ = !g_.pausa_;
    else if (k == Tasto::esc || k == Tasto::invio || k == Tasto::spazio) salta_filmato();
    return;
  }
  if (capitolo_ == 0 || g_.pausa_ || fine_ >= CADUTA) {
    if (capitolo_ == 2 && g_.pausa_ && (k == Tasto::esc || k == Tasto::pausa)) {
      g_.pausa_ = false;
      return;
    }
    menu(voci(), k, capitolo_ == 0);
    return;
  }
  if (cifra >= 0 && cifra < ZONE) {
    ordina(Ordine::zona, cifra);
    return;
  }
  switch (k) {
    case Tasto::spazio:
    case Tasto::invio:
      if (mira_libera_) ordina(Ordine::libero, gx_, gy_);
      else if (!tempo_reale_) ordina(Ordine::attendi);
      break;
    case Tasto::getto: ordina(Ordine::attrezzo); break;
    case Tasto::usa: ordina(Ordine::stacca); break;
    case Tasto::guida: ordina(Ordine::ventola); break;
    case Tasto::mappa:
      mira_libera_ = !mira_libera_;
      mira_x_ = g_.mx_;
      mira_y_ = g_.my_;
      g_.tenuti_.clear();
      gvx_ = gvy_ = 0;
      break;
    case Tasto::segnale:
      tempo_reale_ = !tempo_reale_;
      if (tempo_reale_) iniziato_ = true;
      break;
    case Tasto::esc:
    case Tasto::pausa:
      if (!fuoco_->stato().esito) {
        g_.pausa_ = true;
        g_.scelta_ = 0;
        g_.tenuti_.clear();
      }
      break;
    case Tasto::salva:
      if (!g_.libera_ && !fuoco_->stato().esito) salva("Incendio salvato", "Fire saved");
      break;
    case Tasto::carica: carica(); break;
    default: break;
  }
}

void Gioco::Fuoco::salta_filmato() {
  g_.pausa_ = false;
  while (film_q_ + 1 < Stanza::FILMATO) g_.stanza_.filma(++film_q_);
  accendi(g_.c_.stato().seme, quaderno_ ? 4 : 2);
}

void Gioco::Fuoco::clic(int px, int py) {
  if (capitolo_ == 1) {
    salta_filmato();
    return;
  }
  if (capitolo_ != 2 || g_.pausa_ || fuoco_->stato().esito || py < Stanza::Y0 || py >= Stanza::Y1) return;
  const int ox = px / 3, oy = (py - Stanza::Y0) / 3 + Stanza::RIGA;
  if (mira_libera_) {
    gx_ = ox;
    gy_ = oy + Incendio::BOCCA;
    gvx_ = gvy_ = 0;
    ordina(Ordine::libero, gx_, gy_);
    return;
  }
  int meglio = 32 * 32, z = -1;
  for (int i = 0; i < ZONE; ++i)
    if (fuoco_->stato().fuoco[u(i)]) {
      const int d = (ox - fuoco_->pianta().x[u(i)]) * (ox - fuoco_->pianta().x[u(i)]) +
                    (oy - fuoco_->pianta().y[u(i)]) * (oy - fuoco_->pianta().y[u(i)]);
      if (d < meglio) {
        meglio = d;
        z = i;
      }
    }
  if (z >= 0) ordina(Ordine::zona, z);
}

// Una riga sola: il pericolo più vicino, o che cosa conviene sapere adesso
std::pair<std::string, Colore> Gioco::Fuoco::avviso() const {
  const Stato_incendio& s = fuoco_->stato();
  std::string ciechi, vivi;
  bool rischio = false;
  for (int i = 0; i < ZONE; ++i) {
    if (s.fumo[u(i)] >= Incendio::CIECO && s.fuoco[u(i)]) ciechi += (ciechi.empty() ? "" : ", ") + n(i + 1);
    if (s.fuoco[u(i)] && fuoco_->scossa(i)) {
      rischio = true;
      vivi += (vivi.empty() ? "" : ", ") + n(i + 1);
    }
  }
  if (s.esito)
    return {s.esito == 1 ? T("Silenzio. Solo il soffitto che scricchiola.", "Silence. Only the ceiling creaks.")
                         : T("Le ginocchia cedono.", "Your knees give way."),
            s.esito == 1 ? VERDE : ROSSO};
  if (s.stordito)
    return {std::string(T("Scossa! Il braccio non risponde.", "Shock! Your arm won’t respond.")) +
                (tempo_reale_ ? "" : T(" {Spazio} per lasciar passare il turno.", " {Space} to let the turn pass.")),
            ROSSO};
  if (s.calore >= 15)
    return {T("Il soffitto annerisce: a calore 20 il fumo ti stende.", "The ceiling is blackening: at heat 20 the smoke takes you."),
            ROSSO};
  if (!ciechi.empty())
    return {T("Fumo fitto: non vedi ", "Thick smoke: you can’t see ") + ciechi +
                T(". Accendi la ventola o usa la mira libera.", ". Turn on the fan or use free aim."),
            AMBRA};
  if (rischio && !s.schiumogeno)
    return {T("Presa in corto: l’acqua su ", "Shorted outlet: water on ") + vivi +
                T(" dà la scossa. Stacca la corrente o usa la schiuma.", " means a shock. Cut the power or use foam."),
            AMBRA};
  if (s.ventola)
    return {T("La ventola porta via il fumo, ma il fuoco corre più in fretta sottovento.",
              "The fan clears smoke, but fire spreads faster downwind."),
            CREMA};
  if (s.schiumogeno)
    return {T("Schiuma: toglie 3 e protegge la zona per 14 turni.", "Foam: removes 3 and shields the zone for 14 turns."), CREMA};
  if (mira_libera_)
    return {T("Mira libera: centra il numero, o bagna una zona prima che prenda fuoco.",
              "Free aim: hit the number, or wet a zone before it catches."),
            CREMA};
  return {T("Premi il numero di un focolaio. L’acqua toglie 1 e bagna anche le zone vicine.",
            "Press a fire’s number. Water removes 1 and wets nearby zones too."),
          CREMA};
}

// ---- Disegno -------------------------------------------------------------------------------------------------------

void Gioco::Fuoco::disegna(Tela& t, Tavolozza& p, float) {
  if (capitolo_ == 0) {
    g_.scena_.disegna(t, g_.quadro());
    g_.scena_.velo(t, 0, 28);
    t.rettangolo(0, 27, LARGO, 1, AMBRA);
    g_.medio_.scrivi(t, 12, 5, T("La pietra di Biff", "Biff’s Stone"), AMBRA);
    g_.medio_.a_destra(t, LARGO - 12, 5, g_.luogo(CASA), SPENTO);
    g_.scena_.velo(t, 364, ALTO - 364);
    t.rettangolo(0, 364, LARGO, 1, AMBRA);
    int y = g_.medio_.paragrafo(t, 16, 374, LARGO - 32, "Biff: " + x("fuoco.biff." + n(g_.c_.stato().seme % 2)), ACQUA) + 3;
    y = g_.medio_.paragrafo(t, 16, y, LARGO - 32,
                            T("La carta sotto il campione comincia a fumare. Che cosa fai? Se il fuoco vince, ti risvegli al Melville.",
                              "The paper under the sample starts to smoke. What do you do? If the fire wins, you wake up at Melville."),
                            CREMA);
    const auto v = voci();
    elenco(t, v, 16, std::max(y + 6, 424), LARGO - 32, 30, 36);
    return;
  }
  g_.stanza_.disegna(t, capitolo_ == 2 ? &*fuoco_ : nullptr);
  g_.stanza_.colori(p);
  t.rettangolo(0, 0, LARGO, 28, NOTTE);
  t.rettangolo(0, 27, LARGO, 1, AMBRA);
  t.rettangolo(0, Stanza::Y1, LARGO, ALTO - Stanza::Y1, NOTTE);
  t.rettangolo(0, Stanza::Y1, LARGO, 1, AMBRA);
  int px = g_.medio_.scrivi(t, 12, 5,
                            capitolo_ == 1     ? T("La pietra di Biff", "Biff’s Stone")
                            : fuoco_->stanza() ? x("sala." + n(fuoco_->stanza() - 1) + ".t").c_str()
                                               : T("La stanza in fiamme", "The Burning Room"),
                            AMBRA) +
           18;
  if (capitolo_ == 1) {
    g_.medio_.a_destra(t, LARGO - 12, 5, g_.luogo(CASA), SPENTO);
    g_.medio_.paragrafo(
        t, 16, Stanza::Y1 + 12, LARGO - 32,
        std::string("Doc: ") + (film_q_ >= Stanza::SCOPPIO ? T("«La pietra toccò terra. In un attimo la stanza prese fuoco.»",
                                                               "“The stone hit the floor. In an instant the room was ablaze.”")
                                : quaderno_ ? T("«Afferrai il quaderno. Quando alzai gli occhi la pietra era già in aria.»",
                                                "“I grabbed the notebook. When I looked up the stone was already in the air.”")
                                            : T("«Gridai a Biff di mollare la pietra. Mi prese alla lettera.»",
                                                "“I yelled at Biff to drop the stone. He took me at my word.”")),
        ACQUA, 2);
    g_.piccolo_.scrivi(t, 16, ALTO - 22, T("{Spazio} salta la scena, {P} la ferma", "{Space} skips the scene, {P} pauses"), SPENTO);
    return;
  }
  const Stato_incendio& s = fuoco_->stato();
  const auto viva = fuoco_->tensione();
  // in alto: calore, scosse, fumo, getti
  px = g_.medio_.scrivi(t, px, 5, T("Calore ", "Heat ") + n(s.calore) + "/" + n(Incendio::CALORE), s.calore >= 15 ? ROSSO : CREMA) + 8;
  t.rettangolo(px, 8, 162, 11, BUIO);
  for (int i = 0; i < Incendio::CALORE; ++i)
    t.rettangolo(px + 1 + i * 8, 9, 7, 9, i < s.calore ? (i >= 15 ? ROSSO : i >= 10 ? AMBRA : VERDE) : TASTO);
  px = g_.medio_.scrivi(t, px + 180, 5, T("Scosse", "Shocks"), CREMA) + 6;
  for (int i = 0; i < Incendio::SCOSSE; ++i) segnetto(t, px + i * 14, 7, 0, i < s.scosse ? ROSSO : TASTO_VIVO);
  px = g_.medio_.scrivi(t, px + 58, 5,
                        T("Fumo ", "Smoke ") + n(std::lround(*std::max_element(s.fumo.begin(), s.fumo.end()) * 100 / 12.0)) + "%", CREMA) +
       18;
  g_.medio_.scrivi(t, px, 5, T("In volo ", "In flight ") + n(static_cast<long>(s.getti.size())) + "/5", SPENTO);
  g_.medio_.a_destra(t, LARGO - 12, 5,
                     g_.libera_               ? T("Allarme ", "Alarm ") + n(allarme_ + 1) + "/6"
                     : quaderno_ && sala_ < 0 ? T("Quaderno in salvo", "Notebook saved")
                                              : T("Turno ", "Turn ") + n(s.turno),
                     SPENTO);

  // i numeri nella stanza
  if (!s.esito)
    for (int i = 0; i < ZONE; ++i) {
      const int zx = Stanza::sx(fuoco_->pianta().x[u(i)]), zy = Stanza::sy(fuoco_->pianta().y[u(i)]);
      if (!s.fuoco[u(i)]) {
        if (viva[u(i)]) {
          t.rettangolo(zx - 8, zy - 10, 17, 21, NOTTE);
          segnetto(t, zx - 5, zy - 7, 0, AMBRA);
        }
        continue;
      }
      const bool cieco = s.fumo[u(i)] >= Incendio::CIECO,
                 arriva = std::any_of(s.getti.begin(), s.getti.end(), [&](const Getto& g) { return g.zona == i; }),
                 rischio = !s.schiumogeno && fuoco_->scossa(i);
      const int w = viva[u(i)] || s.bagnato[u(i)] || s.schiuma[u(i)] ? 36 : 21;
      t.rettangolo(zx - 10, zy - 12, w, 25, NOTTE);
      t.cornice(zx - 10, zy - 12, w, 25, cieco ? BORDO : rischio ? ROSSO : arriva ? ACQUA : AMBRA);
      g_.medio_.al_centro(t, zx + 1, zy - 8, cieco ? "?" : n(i + 1), cieco ? SPENTO : arriva ? ACQUA : BIANCO);
      if (w > 21)
        segnetto(t, zx + 11, zy - 7, viva[u(i)] ? 0 : s.schiuma[u(i)] ? 2 : 1, viva[u(i)] ? AMBRA : s.schiuma[u(i)] ? BIANCO : ACQUA);
    }
  if (mira_libera_ && !s.esito) {
    const int cx = Stanza::sx(gx_) + 1, cy = Stanza::sy(gy_ - Incendio::BOCCA) + 1;
    const auto tacca = [&](int a, int b, int w, int h) {
      if (b >= Stanza::Y0 && b + h < Stanza::Y1) {
        t.rettangolo(a - 1, b - 1, w + 2, h + 2, BUIO);
        t.rettangolo(a, b, w, h, ACQUA);
      }
    };
    tacca(cx - 34, cy, 18, 1);
    tacca(cx + 17, cy, 18, 1);
    tacca(cx, cy - 34, 1, 18);
    tacca(cx, cy + 17, 1, 18);
    tacca(cx, cy, 1, 1);
  }

  // in basso: le otto zone, gli attrezzi, l'avviso
  for (int i = 0; i < ZONE; ++i) {
    const int bx = 8 + i * 118, by = 461, h = s.fuoco[u(i)];
    const bool si = fuoco_->posso(Ordine::zona, i), cieco = s.fumo[u(i)] >= Incendio::CIECO;
    t.rettangolo(bx, by, 114, 27, si ? TASTO_VIVO : TASTO);
    t.cornice(bx, by, 114, 27, si ? AMBRA : BORDO);
    g_.piccolo_.scrivi(t, bx + 6, by + 3, n(i + 1) + " " + cosa_brucia(i), h ? CREMA : SPENTO);
    for (int k = 0; k < Incendio::LIMITE[u(i)]; ++k)
      t.rettangolo(bx + 6 + k * 11, by + 20, 9, 4, cieco && h ? SPENTO : k < h ? ROSSO : BUIO);
    int ix = bx + 100;
    if (viva[u(i)]) {
      segnetto(t, ix, by + 6, 0, AMBRA);
      ix -= 13;
    }
    if (s.schiuma[u(i)]) segnetto(t, ix, by + 6, 2, BIANCO);
    else if (s.bagnato[u(i)]) segnetto(t, ix, by + 6, 1, ACQUA);
    g_.zone_.push_back({bx, by, 114, 27, [this, i] { ordina(Ordine::zona, i); }, -1});
  }
  const bool posso = !s.esito && !g_.pausa_ && !s.stordito;
  const std::array<Voce, 6> attrezzi{
      {{std::string("{F} ") + (s.schiumogeno ? T("Schiuma: ", "Foam: ") + n(s.cariche) + "/3" : T("Acqua", "Water")), "",
        [this] { premi(Tasto::getto); },
        static_cast<Colore>(!posso          ? int{BORDO}
                            : s.schiumogeno ? int{BIANCO}
                                            : int{ACQUA})},
       {std::string("{E} ") + (s.corrente ? T("Stacca corrente", "Cut power") : T("Corrente giù", "Power off")), "",
        [this] { premi(Tasto::usa); }, static_cast<Colore>(!posso || !s.corrente ? int{BORDO} : int{AMBRA})},
       {std::string("{G} ") + T("Ventola ", "Fan ") + (s.ventola ? (s.verso > 0 ? "→" : "←") : T("spenta", "off")), "",
        [this] { premi(Tasto::guida); },
        static_cast<Colore>(!posso      ? int{BORDO}
                            : s.ventola ? int{VERDE}
                                        : int{CREMA})},
       {std::string("{M} ") + (mira_libera_ ? T("Mira libera", "Free aim") : T("Mira guidata", "Guided aim")), "",
        [this] { premi(Tasto::mappa); }, static_cast<Colore>(mira_libera_ ? int{ACQUA} : int{CREMA})},
       {std::string("{R} ") + (tempo_reale_ ? T("Tempo reale", "Real time") : T("A turni", "Turn-based")), "",
        [this] { premi(Tasto::segnale); }, static_cast<Colore>(tempo_reale_ ? int{ROSSO} : int{CREMA})},
       {tempo_reale_ && !mira_libera_ ? std::string("{P} ") + T("Pausa", "Pause")
        : mira_libera_                ? T("{Spazio}: spara", "{Space}: fire")
                                      : T("{Spazio}: attendi", "{Space}: wait"),
        "", [this] { premi(tempo_reale_ && !mira_libera_ ? Tasto::pausa : Tasto::spazio); }, CREMA}}};
  for (int i = 0; i < 6; ++i) g_.bottone(t, 8 + i * 158, 492, 154, 24, attrezzi[u(i)], -1, false);
  const auto [detto, tinta] = avviso();
  g_.medio_.scrivi(t, 12, 520, detto, tinta);

  if (!g_.pausa_ && fine_ < CADUTA) return;
  g_.zone_.clear();
  const auto v = voci();
  const int W = 700, X = (LARGO - W) / 2, H = (s.esito ? 226 : 88) + static_cast<int>(v.size()) * 36,
            Y = Stanza::Y0 + (Stanza::Y1 - Stanza::Y0 - H) / 2;
  t.rettangolo(X, Y, W, H, NOTTE);
  t.cornice(X, Y, W, H, AMBRA);
  int y = Y + 44;
  if (s.esito) {
    g_.grande_.scrivi(t, X + 20, Y + 12,
                      s.esito == 1                   ? T("Fuoco spento", "Fire out")
                      : s.scosse >= Incendio::SCOSSE ? T("Scarica elettrica", "Electric shock")
                                                     : T("Il fumo ti ha stordito", "Overcome by smoke"),
                      s.esito == 1 ? VERDE : ROSSO);
    g_.medio_.paragrafo(
        t, X + 20, y, W - 40,
        sala_ >= 0 ? (s.esito == 1 ? T("Apri la finestra. In strada applaudono, poi qualcuno passa un secchio e si comincia a "
                                       "pulire. Un passo verso la confidenza, e il suo progetto va avanti.",
                                       "You open the window. People clap in the street, then someone passes a bucket and the "
                                       "cleaning begins. One step closer, and their project moves on.")
                                   : T("Ti trascinano fuori per le bretelle. La stanza è perduta: domani si ripulisce, e il "
                                       "prossimo incendio sarà più grave.",
                                       "They drag you out by the suspenders. The room is lost: tomorrow is for cleaning up, "
                                       "and the next fire will be worse."))
        : s.esito != 1
            ? (s.scosse >= Incendio::SCOSSE ? T("Tre scosse di fila. L’ultima cosa che vedi è la lampada che si accende da sola.",
                                                "Three shocks. The last thing you see is the lamp turning itself on.")
                                            : T("Cerchi la porta a tentoni. La trova Biff, e trova anche te.",
                                                "You grope for the door. Biff finds it, and finds you too."))
        : g_.libera_ ? T("La stanza regge ancora. Quasi tutta.", "The room still stands. Most of it.")
        : quaderno_  ? T("Biff sfoglia il quaderno annerito senza dire una parola. Fiducia +1 e una carica recuperata.",
                         "Biff leafs through the scorched notebook without a word. Trust +1 and one charge recovered.")
                     : T("Fra la cenere, una carica è ancora buona.", "In the ashes, one charge is still good."),
        CREMA, 2);
    y += 40;
    const Cronaca_incendio& q = fuoco_->cronaca();
    const std::array<std::pair<const char*, std::string>, 6> dati{
        {{T("Getti a segno", "Jets on target"), n(q.a_segno) + "/" + n(q.a_segno + q.a_vuoto)},
         {T("A mira libera", "By free aim"), n(q.a_mano)},
         {T("Focolai nuovi", "New fires"), n(s.propagati)},
         {T("Schiuma usata", "Foam used"), n(3 - s.cariche) + "/3"},
         {T("Fumo massimo", "Peak smoke"), n(std::lround(s.picco * 100 / 12.0)) + "%"},
         {T("Scosse", "Shocks"), n(s.scosse)}}};
    for (std::size_t i = 0; i < dati.size(); ++i) {
      const int cy = y + static_cast<int>(i) * 18;
      g_.medio_.scrivi(t, X + 20, cy, dati[i].first, SPENTO);
      g_.medio_.a_destra(t, X + 236, cy, dati[i].second, CREMA);
    }
    // il calore, turno per turno, sotto la soglia dei venti
    const int gx = X + 262, gw = 200, gh = 88;
    t.rettangolo(gx, y + 2, gw, gh, BUIO);
    for (int k = 1; k < 4; ++k) t.rettangolo(gx, y + 2 + gh * k / 4, gw, 1, TASTO);
    t.rettangolo(gx, y + 2, gw, 1, ROSSO);
    const int m = static_cast<int>(q.calore.size());
    for (int i = 0; i < gw; ++i) {
      const int c = std::min(20, q.calore[u(i * m / gw)]), h = c * (gh - 2) / 20;
      if (h) {
        t.rettangolo(gx + i, y + 2 + gh - h, 1, h, i & 1 ? TASTO_VIVO : BORDO);
        t.rettangolo(gx + i, y + 2 + gh - h, 1, 2, c >= 15 ? ROSSO : AMBRA);
      }
    }
    g_.piccolo_.scrivi(t, gx, y + 94, T("Calore in ", "Heat over ") + n(s.turno) + T(" turni", " turns"), SPENTO);
    // che cosa resta della stanza
    for (int i = 0; i < ZONE; ++i) {
      const int q1 = q.massimo[u(i)], cx = X + 482, cy = y + i * 14;
      const Colore c = !q1 ? VERDE : q1 >= Incendio::LIMITE[u(i)] ? ROSSO : AMBRA;
      g_.piccolo_.scrivi(t, cx, cy, cosa_brucia(i), CREMA);
      g_.piccolo_.a_destra(t, X + W - 20, cy,
                           !q1                            ? T("salvo", "saved")
                           : q1 >= Incendio::LIMITE[u(i)] ? T("perduto", "lost")
                                                          : T("annerito", "scorched"),
                           c);
    }
    y += 126;
  } else {
    g_.grande_.scrivi(t, X + 20, Y + 12, T("Pausa", "Paused"), AMBRA);
    y = g_.medio_.paragrafo(
            t, X + 20, y, W - 40,
            T("Spegni tutto prima che il calore arrivi a 20. Un getto arriva dopo due turni. Il fumo nasconde i numeri; tre "
              "scosse e sei a terra.",
              "Put everything out before heat reaches 20. A jet lands after two turns. Smoke hides the numbers; three shocks "
              "and you are down."),
            CREMA, 2) +
        6;
  }
  elenco(t, v, X + 20, y, W - 40, 30, 36);
}
