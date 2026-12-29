// L'ospedale: comandi, pannello laterale, pausa, ritorno alla campagna. La partita libera non tocca la campagna.
#include <algorithm>

#include "app/reparto.hpp"

using namespace nucleo;
using namespace grafica;

namespace {
std::string n(long v) { return std::to_string(v); }
}  // namespace

// Ogni ricovero ha i suoi turni di ronda; quello del quarto giorno resta quello di sempre
std::uint32_t Gioco::Ospedale::seme(const Campagna& c) {
  return c.stato().seme + (c.stato().giorno == 3 ? 0u : static_cast<std::uint32_t>(c.stato().giorno) * 101u);
}

void Gioco::Ospedale::entra(bool libera) {
  if (!libera && !g_.c_.ricoverato()) return;
  fuga_.emplace(libera ? g_.c_.stato().seme * 1664525u + static_cast<std::uint32_t>(++g_.libere_) * 977u : seme(g_.c_));
  corsia_.riparti();
  g_.libera_ = libera;
  g_.pausa_ = false;
  g_.scelta_ = 0;
  g_.vista_ = Vista::scena;
  g_.suoni_.push_back("suono/elbell");
}

void Gioco::Ospedale::riprendi(std::optional<Fuga> f) {
  fuga_ = std::move(f);
  corsia_.riparti();
}

void Gioco::Ospedale::lascia() {
  const int esito = fuga_->stato().esito;
  fuga_.reset();
  g_.pausa_ = false;
  g_.scelta_ = 0;
  if (!std::exchange(g_.libera_, false)) g_.scegli(esito > 0 ? RESTA + esito : RESTA);
}

void Gioco::Ospedale::muovi(int j) {
  const Fuga prima = *fuga_;
  if (!fuga_->muovi(j)) return;
  corsia_.mossa(prima, *fuga_);
  const auto a = fuga_->stato().avviso;
  g_.suoni_.push_back(a == Cenno::preso                          ? "suono/hurt1"
                      : a == Cenno::tesserino || a == Cenno::kit ? "suono/met"
                      : a == Cenno::scale || a == Cenno::uscita  ? "suono/elbell"
                                                                 : "suono/click");
  if (fuga_->stato().esito) g_.scelta_ = 0;
}

void Gioco::Ospedale::salva() {
  g_.avvisa(g_.salva() ? T("Fuga salvata", "Escape saved") : T("Salvataggio non riuscito", "Could not save"));
}
void Gioco::Ospedale::carica() {
  g_.avvisa(g_.carica() ? T("Partita caricata", "Game loaded") : T("Nessuna partita valida", "No valid save"));
}

std::optional<Schermata::InCorso> Gioco::Ospedale::prova() const {
  const auto& s = fuga_->stato();
  return voto(Annali::fuga, s.esito > 0, 100 - s.fermi * 30 - std::max(0, s.mosse - 20) + (s.kit ? 10 : 0), g_.libera_, &*fuga_, s.esito);
}

void Gioco::Ospedale::scrivi(std::ostream& f) const {
  const bool si = fuga_ && !g_.libera_;
  f << '\n' << si;
  if (!si) return;
  f << ' ' << fuga_->registro().size();
  for (const int d : fuga_->registro()) f << ' ' << d;
}

bool Gioco::Ospedale::leggi(std::istream& f, const Campagna& c, std::optional<Fuga>& fuga) {
  int si = 0;
  std::size_t quante = 0;
  if (!(f >> si)) return false;
  if (!si) return true;
  if (!c.ricoverato() || !(f >> quante) || quante > 100000) return false;
  std::vector<int> passi(quante);
  for (int& d : passi)
    if (!(f >> d)) return false;
  return fuga.emplace(seme(c)).ripeti(passi);
}

std::vector<Gioco::Voce> Gioco::Ospedale::voci() {
  std::vector<Voce> v;
  const auto metti = [&](std::string s, std::function<void()> f) { v.push_back({std::move(s), "", std::move(f), CREMA}); };
  if (fuga_->stato().esito) {
    if (g_.libera_) metti(T("Un’altra notte", "Another night"), [this] { entra(true); });
    metti(g_.libera_ ? T("Torna al gioco", "Back to the game") : T("Torna alla campagna", "Return to campaign"), [this] { lascia(); });
    return v;
  }
  metti(T("Riprendi", "Resume"), [this] { g_.pausa_ = false; });
  metti(T("Impostazioni", "Settings"), [this] { g_.apri_impostazioni(); });
  if (!g_.libera_) {
    metti(T("Salva", "Save"), [this] { salva(); });
    metti(T("Carica", "Load"), [this] { carica(); });
  }
  metti("Italiano / English", [this] { g_.opzione(Impostazioni::lingua, g_.t_.italiano); });
  metti(g_.libera_ ? T("Lascia la prova", "Leave practice") : T("Resta a letto fino alle 15", "Stay in bed until 15:00"),
        [this] { lascia(); });
  return v;
}

void Gioco::Ospedale::premi(Tasto k) {
  if (g_.pausa_ || fuga_->stato().esito) {
    if (!fuga_->stato().esito && (k == Tasto::esc || k == Tasto::pausa)) {
      g_.pausa_ = false;
      return;
    }
    const auto v = voci();
    const int m = static_cast<int>(v.size());
    g_.scelta_ = std::clamp(g_.scelta_, 0, m - 1);
    if (k == Tasto::giu) g_.scelta_ = (g_.scelta_ + 1) % m;
    if (k == Tasto::su) g_.scelta_ = (g_.scelta_ + m - 1) % m;
    const int i = k == Tasto::invio                  ? g_.scelta_
                  : k >= Tasto::n1 && k <= Tasto::n9 ? static_cast<int>(k) - static_cast<int>(Tasto::n1)
                                                     : -1;
    if (i >= 0 && i < m) {
      const auto f = v[static_cast<std::size_t>(i)].fai;
      f();
    }
    return;
  }
  const int pos = fuga_->stato().pos;
  switch (k) {
    case Tasto::su: muovi(pos - 3); break;
    case Tasto::giu: muovi(pos + 3); break;
    case Tasto::sinistra: muovi(pos - 1); break;
    case Tasto::destra: muovi(pos + 1); break;
    case Tasto::spazio: muovi(pos); break;
    case Tasto::guida:
      if (fuga_->chiedi()) g_.suoni_.push_back("suono/met");
      break;
    case Tasto::esc:
    case Tasto::pausa:
      g_.pausa_ = true;
      g_.scelta_ = 0;
      break;
    case Tasto::salva:
      if (!g_.libera_) salva();
      break;
    case Tasto::carica: carica(); break;
    default: break;
  }
}

void Gioco::Ospedale::clic(int px, int py) {
  if (g_.pausa_ || fuga_->stato().esito) return;
  for (const int j : fuga_->mosse()) {
    const auto [x, y] = Fuga::punto(fuga_->stato().piano, j);
    const int dx = px - Corsia::X0 - x, dy = py - Corsia::Y0 - y;
    if (dx * dx + dy * dy < 45 * 45) {
      muovi(j);
      return;
    }
  }
}

std::string Gioco::Ospedale::avviso() const {
  const Reparto& s = fuga_->stato();
  if (s.consiglio >= 0) return T("Il biglietto di Judy indica l’incrocio verde.", "Judy’s note points to the green crossing.");
  switch (s.avviso) {
    case Cenno::inizio: return T("Judy ha lasciato il pass sul carrello.", "Judy left her pass on the cart.");
    case Cenno::attesa: return T("Trattieni il respiro.", "You hold your breath.");
    case Cenno::cammina: return T("Le pattuglie si sono mosse.", "The patrols have moved.");
    case Cenno::preso: return T("Ti hanno fermato. Al secondo fermo resti qui.", "Caught. A second stop keeps you here.");
    case Cenno::tesserino: return T("Pass recuperato.", "Pass recovered.");
    case Cenno::scale: return T("Sei al piano inferiore.", "You made it downstairs.");
    case Cenno::kit: return T("Kit recuperato.", "Kit recovered.");
    case Cenno::uscita: return s.kit ? T("Kit consegnato.", "Kit delivered.") : T("Sei fuori.", "You’re out.");
  }
  return {};
}

void Gioco::Ospedale::disegna(Tela& t, Tavolozza& p, float frazione) {
  const Reparto& s = fuga_->stato();
  corsia_.disegna(t, *fuga_, g_.pausa_ ? 1 : frazione);
  corsia_.colori(p, *fuga_);
  t.rettangolo(0, 0, LARGO, 30, NOTTE);
  t.rettangolo(0, 510, LARGO, 30, NOTTE);
  t.rettangolo(768, 30, 192, 480, NOTTE);
  t.rettangolo(0, 29, LARGO, 1, AMBRA);
  t.rettangolo(0, 510, LARGO, 1, AMBRA);
  t.rettangolo(768, 30, 1, 480, BORDO);
  // in alto
  int x = g_.medio_.scrivi(t, 12, 7, T("Ospedale Melville", "Melville Hospital"), AMBRA) + 20;
  x = g_.medio_.scrivi(t, x, 7, T("Piano ", "Floor ") + n(2 - s.piano), CREMA) + 20;
  x = g_.medio_.scrivi(t, x, 7, T("Mosse ", "Moves ") + n(s.mosse), CREMA) + 20;
  x = g_.medio_.scrivi(t, x, 7, T("Fermi", "Stops"), CREMA) + 8;
  for (int i = 0; i < 2; ++i) t.rettangolo(x + i * 14, 9, 11, 13, i < s.fermi ? ROSSO : BORDO);
  x += 48;
  if (s.tesserino) x = g_.medio_.scrivi(t, x, 7, "Pass", VERDE) + 14;
  if (s.kit) g_.medio_.scrivi(t, x, 7, "Kit", VERDE);
  g_.medio_.a_destra(t, LARGO - 12, 7,
                     g_.libera_ ? std::string(T("Partita libera", "Free play"))
                                : T("Giorno ", "Day ") + n(g_.c_.stato().giorno + 1) + T(", ore 9", ", 9:00"),
                     SPENTO);
  g_.medio_.scrivi(t, 12, 517, avviso(), s.avviso == Cenno::preso ? ROSSO : ACQUA);
  g_.medio_.a_destra(
      t, LARGO - 12, 517,
      T("{Frecce} o clic: muovi   {Spazio}: aspetta   {Esc}: pausa", "{Arrows} or click: move   {Space}: wait   {Esc}: pause"), SPENTO);
  // a destra: che cosa fare
  constexpr int X = 780, W = 168;
  const std::string capo = s.piano       ? T("Porta sud", "South door")
                           : s.tesserino ? T("Le scale", "The stairs")
                                         : T("Il pass di Judy", "Judy’s pass");
  const std::string testo =
      s.piano       ? (s.kit ? T("Porta il kit fuori dalla porta a sud.", "Take the kit out through the south door.")
                             : T("Esci a sud. Il kit a nord-ovest è facoltativo: ripara 1 punto nel distretto più debole.",
                                 "Exit south. The kit in the northwest is optional: it repairs 1 point in the weakest district."))
      : s.tesserino ? T("Raggiungi il riquadro dorato vicino al vano scale.", "Reach the gold frame by the stairwell.")
                    : T("Raggiungi il pass in alto a destra, poi le scale.", "Reach the pass in the upper right, then the stairs.");
  int y = g_.medio_.paragrafo(t, X, 42, W, capo, AMBRA) + 6;
  g_.medio_.paragrafo(t, X, y, W, testo, CREMA);
  // le mosse, disposte come le frecce
  const auto tasto = [&](int cx, int cy, const char* nome, int j, Tasto k) {
    const auto m = fuga_->mosse();
    const bool si = std::find(m.begin(), m.end(), j) != m.end(), male = si && fuga_->rischio(j);
    g_.bottone(t, X + cx * 57, 232 + cy * 34, 56, 30,
               {std::string(nome) + (!male        ? ""
                                     : j == s.pos ? "!"
                                                  : " !"),
                "", [this, k] { premi(k); },
                static_cast<Colore>(!si    ? BORDO
                                    : male ? ROSSO
                                           : ACQUA)},
               -1, false);
  };
  tasto(1, 0, "  ↑", s.pos - 3, Tasto::su);
  tasto(0, 1, "  ←", s.pos % 3 ? s.pos - 1 : -1, Tasto::sinistra);
  tasto(1, 1, T("Stai", "Wait"), s.pos, Tasto::spazio);
  tasto(2, 1, "  →", s.pos % 3 < 2 ? s.pos + 1 : -1, Tasto::destra);
  tasto(1, 2, "  ↓", s.pos + 3, Tasto::giu);
  const int resta = Fuga::BIGLIETTI - s.consigli;
  g_.bottone(t, X, 344, W, 28,
             {T("{G}  Biglietto · ", "{G}  Judy’s note · ") + n(resta), "", [this] { premi(Tasto::guida); },
              static_cast<Colore>(resta ? VERDE : BORDO)},
             -1, false);
  y = 386;
  for (const auto& [c, r] : std::initializer_list<std::pair<Colore, const char*>>{{ACQUA, T("Passaggio sicuro", "Safe move")},
                                                                                  {ROSSO, T("Qui ti fermano", "You get caught")},
                                                                                  {AMBRA, T("La tua meta", "Your goal")}}) {
    t.rettangolo(X, y + 3, 9, 9, c);
    g_.piccolo_.scrivi(t, X + 16, y, r, CREMA);
    y += 18;
  }
  g_.piccolo_.paragrafo(
      t, X, y + 4, W, T("Le torce puntano dove le pattuglie stanno andando.", "Flashlights point where the patrols are heading."), SPENTO);

  if (!g_.pausa_ && (!s.esito || corsia_.in_moto())) return;
  g_.zone_.clear();
  const auto v = voci();
  const int LW = 560, LX = (768 - LW) / 2, LH = (s.esito ? 176 : 100) + static_cast<int>(v.size()) * 36, LY = 30 + (480 - LH) / 2;
  t.rettangolo(LX, LY, LW, LH, NOTTE);
  t.cornice(LX, LY, LW, LH, AMBRA);
  g_.grande_.scrivi(t, LX + 20, LY + 14,
                    !s.esito      ? T("Pausa", "Paused")
                    : s.esito > 0 ? T("Fuori dal Melville", "Out of Melville")
                                  : T("Sotto osservazione", "Under observation"),
                    s.esito < 0 ? ROSSO : AMBRA);
  std::string racconto = T("Le pattuglie si muovono solo quando ti muovi tu.", "The patrols only move when you do.");
  if (s.esito < 0) racconto = g_.x("ricovero.10");
  if (s.esito > 0)
    racconto = s.kit ? T("Hai raggiunto la strada con il kit sotto il camice. Alla clinica da campo sapranno che farne.",
                         "You reach the street with the kit under your gown. The field clinic will know what to do with it.")
                     : T("Hai raggiunto la strada. La città si sveglia adesso, e ha ancora bisogno di te.",
                         "You reach the street. The town is just waking up, and it still needs you.");
  y = g_.medio_.paragrafo(t, LX + 20, LY + 46, LW - 40, racconto, CREMA) + 10;
  if (s.esito) {
    const std::array<std::pair<const char*, int>, 4> dati{{{T("Mosse", "Moves"), s.mosse},
                                                           {T("Attese", "Waits"), s.attese},
                                                           {T("Fermi", "Stops"), s.fermi},
                                                           {T("Biglietti usati", "Notes used"), s.consigli}}};
    for (std::size_t i = 0; i < 4; ++i) {
      const int cx = LX + 20 + static_cast<int>(i % 2) * 265, cy = y + static_cast<int>(i / 2) * 22;
      g_.medio_.scrivi(t, cx, cy, dati[i].first, SPENTO);
      g_.medio_.a_destra(t, cx + 235, cy, n(dati[i].second), CREMA);
    }
    y += 56;
  }
  g_.scelta_ = std::clamp(g_.scelta_, 0, static_cast<int>(v.size()) - 1);
  for (int i = 0; i < static_cast<int>(v.size()); ++i)
    g_.bottone(t, LX + 20, y + i * 36, LW - 40, 30, v[static_cast<std::size_t>(i)], i, true);
}
