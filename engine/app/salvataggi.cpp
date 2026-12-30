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
  Schermata::Ripresa riprendi;
  for (const auto& s : schermate_) {
    Schermata::Ripresa sua;
    if (!s->leggi(f, versione, *c, sua) || (sua && riprendi)) return false;  // se ne tiene aperta una sola
    if (sua) riprendi = std::move(sua);
  }
  // chi ricarica la stessa pellicola torna indietro, non la abbandona
  const auto& qui = c_.stato().registro;
  const auto uguali = std::min(qui.size(), r.size());
  const bool stessa = seme == c_.stato().seme && episodi == c_.episodi() &&
                      std::equal(r.begin(), r.begin() + static_cast<std::ptrdiff_t>(uguali), qui.begin());
  if (!stessa) {
    archivia();
    auto_mio_ = false;
  }
  std::swap(c_, *c);
  for (const auto& s : schermate_) s->chiudi();
  libera_ = pausa_ = false;
  if (riprendi) riprendi();  // si riprende con calma: chi ha fretta si riapre in pausa
  tenuti_.clear();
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
