// Quello che resta su disco: la partita, il salvataggio automatico, le partite di prima, e i file che durano fra una pellicola e l'altra.
//   <partita>                  salvata con F5
//   <partita>.auto             il salvataggio automatico, un posto solo
//   <partita>.precedente[-2|-3] le partite lasciate per cominciarne un'altra, dalla più recente
//   <partita>.annali .album .carri .firme .valle    quello che si è raccolto in tutte le partite
//   <base>.impostazioni .ascolto                    come si vuole il gioco
// Un file che non si legge non si butta mai: si mette da parte col nome .rovinato e si riparte dall'ultima copia buona, il .bak.
#include <algorithm>
#include <filesystem>
#include <sstream>

#include "app/gioco.hpp"
#include "app/reparto.hpp"
#include "nucleo/diario.hpp"
#include "nucleo/disco.hpp"
#include "nucleo/utile.hpp"

using namespace nucleo;
using namespace grafica;
using I = Impostazioni;
namespace fs = std::filesystem;

namespace {

// La testa di un salvataggio: basta per dire di che partita è
struct Testa {
  std::uint32_t seme = 0;
  unsigned episodi = 0;
  std::vector<int> registro;
};
std::optional<Testa> testa(const std::string& file) {
  const auto s = leggi_file(file);
  if (!s) return {};
  std::istringstream f(*s);
  Testa t;
  std::string firma;
  int versione = 0;
  std::size_t quante = 0;
  if (!(f >> firma >> versione >> t.seme) || firma != "segnale57" || versione < 1 || (versione >= 3 && !(f >> t.episodi)) ||
      !(f >> quante) || quante > 5000)
    return {};
  t.registro.resize(quante);
  for (int& id : t.registro)
    if (!(f >> id)) return {};
  return t;
}
}  // namespace

// ---- I file che durano ---------------------------------------------------------------------------------------------

void Gioco::leggi_resto(const std::string& file, std::array<const char*, 2> cosa, const std::function<bool(const std::string&)>& leggi) {
  std::error_code e;
  if (!fs::exists(file, e)) return;
  if (const auto s = leggi_file(file); s && leggi(*s)) {
    if (leggi_file(file + ".bak") != s) (void)scrivi_sicuro(file + ".bak", *s);  // la copia buona, una per avvio
    return;
  }
  const bool via = !metti_da_parte(file).empty();
  if (!via) intoccabili_.insert(file);  // se non si può spostare, almeno non ci si scrive sopra
  const auto copia = leggi_file(file + ".bak");
  const bool ripreso = copia && leggi(*copia);
  annota(ripreso ? "ripreso dall'ultima copia buona: " + file : "nessuna copia buona di " + file);
  if (ripreso && via) (void)scrivi_sicuro(file, *copia);
  rovinati_.push_back({cosa, ripreso});
}

void Gioco::scrivi_resto(const std::string& file, const std::string& testo) const {
  if (intoccabili_.contains(file)) return;
  non_scrive_ = !scrivi_sicuro(file, testo);
}

void Gioco::avvisa_rovinati() {
  if (rovinati_.empty()) return;
  std::string persi, ripresi;
  for (const auto& [cosa, ripreso] : rovinati_) {
    std::string& s = ripreso ? ripresi : persi;
    s += (s.empty() ? "" : ", ") + std::string(T(cosa[0], cosa[1]));
  }
  std::string s;
  if (!ripresi.empty()) s = T("Rovinati e ripresi dall’ultima copia buona: ", "Damaged, restored from the last good copy: ") + ripresi;
  if (!persi.empty())
    s += (s.empty() ? "" : ". ") + std::string(T("Non si leggono, messi da parte (.rovinato): ", "Unreadable, set aside (.rovinato): ")) +
         persi;
  avvisa(s);
  avviso_t_ *= 3;  // è una riga da leggere con calma
  rovinati_.clear();
}

void Gioco::scrivi_impostazioni() const {
  if (!base_.empty()) scrivi_resto(base_ + ".impostazioni", imp_.scrivi());
}

// ---- La partita ----------------------------------------------------------------------------------------------------

bool Gioco::salva_in(const std::string& file) const {
  if (file.empty()) return false;
  std::ostringstream f;
  f << "segnale57 13 " << c_.stato().seme << ' ' << c_.episodi() << ' ' << c_.stato().registro.size();
  for (const int id : c_.stato().registro) f << ' ' << id;
  for (const auto& s : schermate_) s->scrivi(f);
  f << '\n';
  return scrivi_sicuro(file, f.str());
}

bool Gioco::carica_da(const std::string& file) {
  const auto testo = leggi_file(file);
  if (!testo) return false;
  std::istringstream f(*testo);
  std::string firma;
  int versione = 0;
  std::uint32_t seme = 0;
  std::size_t quante = 0;
  unsigned episodi = 0;  // fino alla versione 2 l'ospedale non c'era: quelle partite proseguono senza
  if (!(f >> firma >> versione >> seme) || firma != "segnale57" || versione < 1 || versione > 13) return false;
  if (versione >= 3 && !(f >> episodi)) return false;
  constexpr std::array<unsigned, 15> PUBBLICATI{
      0,    1,     3,      7,       15,      31,       63,   127,
      1023, 16383, 131071, 1048575, 8388607, 16777215, TUTTI};  // gli episodi di ogni versione uscita: una partita prosegue con i suoi
  if (std::find(PUBBLICATI.begin(), PUBBLICATI.end(), episodi) == PUBBLICATI.end() || !(f >> quante) || quante > 5000) return false;
  std::vector<int> r(quante);
  for (int& id : r)
    if (!(f >> id)) return false;
  auto c = Campagna::riprendi(a_.orari(), seme, r, episodi);
  if (!c) return false;
  int nel_nido = 0, tempo = 0;
  std::vector<Mossa> mosse;
  if (versione >= 2) {
    if (!(f >> nel_nido)) return false;
    if (nel_nido) {
      if (c->stato().fase != Fase::finale || !(f >> tempo >> quante) || quante > 200000) return false;
      mosse.resize(quante);
      for (auto& m : mosse)
        if (!(f >> m.tempo >> m.tipo >> m.dato)) return false;
    }
  }
  std::optional<Fuga> fuga;
  if (versione >= 3) {
    if (!Ospedale::leggi(f, *c, fuga) || (fuga && nel_nido)) return false;
  }
  std::optional<Lame> duello;
  int in_duello = 0, ritmo = -1, resta = 0;
  if (versione >= 4) {
    if (!(f >> in_duello)) return false;
    if (in_duello) {
      if (const auto b = c->mosse_nettuno(); nel_nido || fuga || in_duello < 0 || in_duello > 2 ||
                                             !(in_duello == 2 ? contiene(b, BOB_VINTO) : c->duello()) || !(f >> ritmo >> resta >> quante) ||
                                             ritmo < 0 || ritmo > 2 || resta < 0 || resta > 70 || quante > 18)
        return false;
      std::vector<int> m(quante);
      for (int& k : m)
        if (!(f >> k)) return false;
      if (!duello.emplace(seme, in_duello == 1).ripeti(m)) return false;
    }
  }
  std::optional<Incendio> fuoco;
  int in_fuoco = 0;
  std::array<int, 4> come{};  // quaderno, tempo reale, iniziato, passi al fine turno
  if (versione >= 5) {
    if (!(f >> in_fuoco)) return false;
    if (in_fuoco) {
      if (nel_nido || fuga || duello || in_fuoco > 4) return false;
      const Rogo* a = in_fuoco > 1 && versione > 10 ? c->rogo() : nullptr;
      const auto g = c->gesti();
      if (in_fuoco == 1 ? !c->incendio() : !a || a->sala != in_fuoco - 2 || std::find(g.begin(), g.end(), ROGO_SPENTO) == g.end())
        return false;
      for (int& k : come)
        if (!(f >> k) || k < 0 || k > Incendio::TURNO) return false;
      if (!(f >> tempo >> quante) || tempo < 0 || tempo > 1000000 || quante > 100000) return false;
      std::vector<Ordine> o(quante);
      for (Ordine& k : o)
        if (!(f >> k.tempo >> k.tipo >> k.a >> k.b)) return false;
      if (a)
        fuoco.emplace((seme + 37u * static_cast<std::uint32_t>(a->giorno) +
                       static_cast<std::uint32_t>(sale()[static_cast<std::size_t>(a->sala)].luogo)) %
                          1000000u,
                      a->livello, a->sala + 1, a->isolata);
      else fuoco.emplace(seme, come[0] ? 4 : 2);
      if (!fuoco->ripeti(o, tempo)) return false;
    }
  }
  std::optional<Volo> volo;
  int in_volo = 0, cloche = 0, voto = 0;
  if (versione >= 6) {
    if (!(f >> in_volo)) return false;
    if (in_volo) {
      if (nel_nido || fuga || duello || fuoco || !c->volo() || !(f >> cloche >> voto >> quante) || voto < 0 || voto > 3 || quante > 1000)
        return false;
      std::vector<int> v(quante);
      for (int& k : v)
        if (!(f >> k)) return false;
      if (!volo.emplace(a_.terra(), seme, c->stato().atto()).ripeti(v) || volo->stato().esito) return false;
    }
  }
  std::vector<int> ordini;
  int in_fronte = 0, a_tempo = 0;
  if (versione >= 7) {
    if (!(f >> in_fronte)) return false;
    if (in_fronte) {
      if (nel_nido || fuga || duello || fuoco || volo || !c->convoglio() || !(f >> a_tempo >> quante) || quante > Fronte::TURNI)
        return false;
      ordini.resize(quante);
      for (int& o : ordini)
        if (!(f >> o)) return false;
    }
  }
  std::vector<int> passi_corsa;
  int in_corsa = 0;
  if (versione >= 8) {
    if (!(f >> in_corsa)) return false;
    if (in_corsa) {
      if (nel_nido || fuga || duello || fuoco || volo || in_fronte || !c->soccorso() || !(f >> a_tempo >> quante) ||
          quante > static_cast<std::size_t>(Soccorso::PASSI))
        return false;
      passi_corsa.resize(quante);
      for (int& o : passi_corsa)
        if (!(f >> o)) return false;
    }
  }
  // chi ricarica la stessa pellicola torna indietro, non la abbandona
  const auto& qui = c_.stato().registro;
  const auto uguali = std::min(qui.size(), r.size());
  const bool stessa = seme == c_.stato().seme && episodi == c_.episodi() &&
                      std::equal(r.begin(), r.begin() + static_cast<std::ptrdiff_t>(uguali), qui.begin());
  std::swap(c_, *c);
  std::optional<Soccorso> soccorso;
  if (in_corsa) {
    soccorso.emplace(chiamata());
    if (!soccorso->ripeti(passi_corsa) || soccorso->stato().esito) {
      std::swap(c_, *c);
      return false;
    }
  }
  std::optional<Fronte> fronte;
  if (in_fronte) {
    fronte.emplace(battaglia());
    if (!fronte->ripeti(ordini) || fronte->stato().esito) {
      std::swap(c_, *c);
      return false;
    }
  }
  std::optional<Discesa> nido;
  if (nel_nido) {
    nido.emplace(spedizione());
    if (!nido->ripeti(mosse, tempo) || nido->stato().esito) {
      std::swap(c_, *c);
      return false;
    }
  }
  if (!stessa) {
    std::swap(c_, *c);
    archivia();
    std::swap(c_, *c);
    auto_mio_ = false;
  }
  for (const auto& s : schermate_) s->chiudi();
  libera_ = false;
  nido_ = std::move(nido);
  ospedale_->riprendi(std::move(fuga));
  duello_ = std::move(duello);
  ultimo_.reset();
  ritmo_ = ritmo;
  resta_ = resta;
  rivale_ = in_duello == 2 ? 2 : 3;
  fine_ = 0;
  if (duello_) {
    arena_.riparti(in_duello == 2 ? Rivale::billy : Rivale::ice, in_duello == 2);
    arena_.passo(*duello_, azione_, false);
  }
  if (fronte) {
    schiera(a_tempo);
    fronte_ = std::move(fronte);
    campo_.riparti(fronte_->stato());
  }
  if (soccorso) {
    parti_ritorno(a_tempo);
    soccorso_ = std::move(soccorso);
    pista_.riparti(*soccorso_);
  }
  if (volo) {
    quota_ = 1;
    ora_volo_ = Valle::giorno;
    decolla(seme, c_.stato().atto());
    volo_ = std::move(volo);
    cloche_ = cloche;
    const int q = volo_->stato().posto, b = volo_->stato().bersaglio;
    aereo_.x = Valle::centro_x(q);
    aereo_.y = Valle::centro_y(q);
    aereo_.aria = 1;
    aereo_prima_ = aereo_;
    if (volo_->stato().foto) {
      voto_foto_ = std::max(1, voto);
      polaroid_ = valle_.scatta(*volo_, Valle::centro_x(b), Valle::centro_y(b), aereo_);
    }
  }
  if (fuoco) {
    accendi(fuoco->seme(), fuoco->focolai(), fuoco->stanza(), c_.rogo() && c_.rogo()->isolata);
    fuoco_ = std::move(fuoco);
    sala_ = in_fuoco - 2;
    quaderno_ = come[0];
    tempo_reale_ = come[1];
    iniziato_ = come[2];
    burst_ = come[3];
    mira_libera_ = false;
    scosse_viste_ = fuoco_->stato().scosse;
    for (int i = 0; i < 40; ++i) stanza_.passo(&*fuoco_, gx_, gy_ - Incendio::BOCCA);  // il fuoco riprende corpo
  }
  // si riprende con calma
  tenuti_.clear();
  carta_ = false;
  pausa_ = nel_nido || in_duello || (fuoco_ && !fuoco_->stato().esito) || volo_ || fronte_ || soccorso_;
  if (nido_) {
    formicaio_.riparti();
    formicaio_.copre(c_.stato().gallerie[c_.stato().seme % 4], c_.stato().gallerie[static_cast<std::size_t>(4 + c_.stato().seme / 4 % 2)]);
    formicaio_.passo(*nido_);
    passi_meta_ = static_cast<int>(strada(nido_->grotta(), nido_->stato().pos, nido_->meta()).size());
  }
  interno_.congeda();
  viale_.ferma();
  mira_ = false;
  scelta_ = 0;
  visti_ = c_.stato().eventi.size();
  apri_valle();
  vista_ = Vista::scena;
  return true;
}

// ---- Salvataggio automatico ----------------------------------------------------------------------------------------

void Gioco::salva_da_solo() {
  if (file_.empty() || libera_) return;
  const auto& s = c_.stato();
  const std::pair ora{s.giorno, s.registro.size()};
  if (!salvato_ || s.registro.empty()) {
    salvato_ = ora;
    return;
  }
  if (*salvato_ == ora) return;
  const int m = imp_.di(I::da_solo);
  if (m == 2 || (m == 1 && salvato_->first != ora.first)) non_scrive_ = !salva_auto();
  salvato_ = ora;
}

// Il posto è uno solo. La prima volta si guarda di chi è quello che c'è: se è un'altra partita ancora aperta, passa fra quelle di prima
bool Gioco::salva_auto() {
  const std::string f = file_ + ".auto";
  if (!auto_mio_) {
    std::error_code e;
    if (fs::exists(f, e)) {
      const auto t = testa(f);
      const auto& qui = c_.stato().registro;
      const bool nostra = t && t->seme == c_.stato().seme && t->registro.size() <= qui.size() &&
                          std::equal(t->registro.begin(), t->registro.end(), qui.begin());
      if (!nostra) {
        const auto c = t ? Campagna::riprendi(a_.orari(), t->seme, t->registro, t->episodi) : std::nullopt;
        if (!c ? metti_da_parte(f).empty() : !t->registro.empty() && c->stato().fase != Fase::conclusa && !fai_posto(f)) return false;
      }
    }
    auto_mio_ = true;
  }
  return salva_in(f);
}

bool Gioco::riprendi_automatico() {
  if (file_.empty()) return false;
  const std::string f = file_ + ".auto";
  std::error_code e;
  if (!fs::exists(f, e)) return false;
  if (!carica_da(f)) {
    if (!metti_da_parte(f).empty()) rovinati_.push_back({{"il salvataggio automatico", "the autosave"}, false});
    avvisa_rovinati();
    return false;
  }
  auto_mio_ = true;
  salvato_.reset();
  return true;
}

// ---- Le partite di prima -------------------------------------------------------------------------------------------

std::string Gioco::posto_prima(int k) const { return file_ + ".precedente" + (k ? "-" + n(k + 1) : ""); }

// Un salvataggio già scritto prende il primo posto; gli altri scalano. Se uno era la stessa partita, più indietro, lascia il suo
bool Gioco::fai_posto(const std::string& file) {
  const auto t = testa(file);
  if (!t) return false;
  std::error_code e;
  if (t->registro.empty()) return fs::remove(file, e);  // non era ancora cominciata
  prima_letta_ = false;
  int libero = PRIMA - 1;
  for (int k = 0; k < PRIMA; ++k) {
    const auto q = testa(posto_prima(k));
    if (!fs::exists(posto_prima(k), e) || (q && q->seme == t->seme && q->registro.size() <= t->registro.size() &&
                                           std::equal(q->registro.begin(), q->registro.end(), t->registro.begin()))) {
      libero = k;
      break;
    }
  }
  for (int k = libero; k > 0; --k) {
    fs::rename(posto_prima(k - 1), posto_prima(k), e);
    if (e) return false;
  }
  fs::rename(file, posto_prima(0), e);
  return !e;
}

bool Gioco::avviata() const { return !c_.stato().registro.empty() && c_.stato().fase != Fase::conclusa; }

// La partita in corso passa fra quelle di prima. Vero anche se non c'è niente da tenere
bool Gioco::accantona() {
  if (file_.empty() || !avviata()) return true;
  const std::string f = file_ + ".scambio";
  return salva_in(f) && fai_posto(f);
}

// Quello che fanno il menu e la pagina finale: la partita lasciata non si perde
void Gioco::ricomincia(std::uint32_t seme) {
  if (!accantona()) {
    vista_ = Vista::scena;
    avvisa(T("Non riesco a mettere da parte la partita: non comincio la nuova", "Could not set this game aside: not starting a new one"));
    return;
  }
  const bool mio = auto_mio_;  // l'automatico, se era di questa partita, adesso è di troppo
  nuova(seme);
  auto_mio_ = mio;
}

const std::vector<Gioco::Prima>& Gioco::di_prima() {
  if (prima_letta_) return prima_;
  if (!file_.empty())
    for (const char* resto : {".in-ripresa", ".scambio", ".ripresa"})
      if (std::error_code e; fs::exists(file_ + resto, e))
        (void)fai_posto(file_ + resto);  // uno scambio, o un cambio di mod, interrotto a metà
  prima_.clear();
  prima_letta_ = true;
  if (file_.empty()) return prima_;
  for (int k = 0; k < PRIMA; ++k)
    if (const auto t = testa(posto_prima(k)))
      if (const auto c = Campagna::riprendi(a_.orari(), t->seme, t->registro, t->episodi))
        prima_.push_back({k, t->seme, c->stato().giorno, static_cast<int>(t->registro.size())});
  return prima_;
}

// Si scambiano: quella ripresa lascia il posto a quella che si stava giocando
void Gioco::riprendi_prima(int k) {
  const auto male = [&](const char* it, const char* en) {
    vista_ = Vista::scena;
    avvisa(T(it, en));
  };
  const bool da_tenere = avviata(), mio = auto_mio_;
  const std::string scambio = file_ + ".scambio", sua = posto_prima(k), fuori = file_ + ".in-ripresa";
  std::error_code e;
  if (da_tenere && !salva_in(scambio)) {
    male("Non riesco a mettere da parte la partita di adesso", "Could not set the current game aside");
    return;
  }
  fs::rename(sua, fuori, e);
  if (e || !carica_da(fuori)) {
    fs::rename(fuori, sua, e);
    fs::remove(scambio, e);
    male("Quella partita non si legge", "That game can’t be read");
    return;
  }
  for (int i = k + 1; i < PRIMA; ++i)
    if (fs::exists(posto_prima(i), e)) fs::rename(posto_prima(i), posto_prima(i - 1), e);
  const bool tenuta = !da_tenere || fai_posto(scambio);
  auto_mio_ = mio && tenuta;
  salvato_.reset();
  prima_letta_ = false;
  const bool scritta = salva_auto();  // adesso sta nell'automatico; se non riesce, il suo file torna fra quelle di prima
  if (scritta) fs::remove(fuori, e);
  else (void)fai_posto(fuori);
  vista_ = Vista::scena;
  avvisa(tenuta && scritta
             ? da_tenere ? T("Ripresa. Quella che stavi giocando è fra le partite di prima",
                             "Resumed. The game you were playing is now among the earlier ones")
                         : T("Partita ripresa", "Game resumed")
             : T("Ripresa, ma non riesco a scrivere sul disco: salva con {F5}", "Resumed, but the disk can’t be written: save with {F5}"));
}

// ---- Quando si chiude ----------------------------------------------------------------------------------------------

void Gioco::congeda() {
  mod_.scampato();  // chi chiude con calma non è caduto: le mod hanno retto
  sorveglia();
  if (imp_.di(I::da_solo) && !file_.empty() && !c_.stato().registro.empty()) (void)salva_auto();
  scrivi_annali();
}

// Il gioco sta cadendo: si salva quello che si può. La partita va fra quelle di prima, perché l'automatico potrebbe servire com'è
bool Gioco::salvagente() noexcept {
  try {
    if (file_.empty()) return false;
    const bool partita = avviata() && accantona();
    if (partita) (void)scrivi_sicuro(file_ + ".interrotta", "1\n");
    scrivi_annali();
    return partita;
  } catch (...) { return false; }
}
