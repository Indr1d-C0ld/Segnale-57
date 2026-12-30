// Le schermate in fila, e quello che Gioco chiede a chi è davanti. Un minigioco è una classe a sé, con la partita, i comandi, il disegno e
// la sua riga di salvataggio: chi ne aggiunge uno la mette in fila qui sotto.
#include "app/convoglio.hpp"
#include "app/corsa.hpp"
#include "app/duello.hpp"
#include "app/fuoco.hpp"
#include "app/gioco.hpp"
#include "app/nettuno.hpp"
#include "app/reparto.hpp"
#include "app/ritorno.hpp"
#include "app/sottoterra.hpp"
#include "app/volo.hpp"
#include "nucleo/utile.hpp"

using namespace nucleo;
using namespace grafica;

Gioco::~Gioco() = default;

// L'ordine è anche quello delle righe nel salvataggio: chi arriva dopo si mette in fondo
void Gioco::monta_schermate() {
  const auto metti = [this]<class C>(std::unique_ptr<C> s) {
    C* q = s.get();
    schermate_.push_back(std::move(s));
    return q;
  };
  nido_ = metti(std::make_unique<Nido>(*this));
  ospedale_ = metti(std::make_unique<Ospedale>(*this));
  corsa_ = metti(std::make_unique<Rettilineo>(*this));
  duello_ = metti(std::make_unique<Coltelli>(*this));
  nettuno_ = metti(std::make_unique<Societa>(*this));
  fuoco_ = metti(std::make_unique<Fuoco>(*this));
  volo_ = metti(std::make_unique<Biplano>(*this));
  convoglio_ = metti(std::make_unique<Convoglio>(*this));
  ritorno_ = metti(std::make_unique<Ritorno>(*this));
}

Schermata* Gioco::davanti() const {
  for (const auto& s : schermate_)
    if (s->aperta()) return s.get();
  return nullptr;
}

void Gioco::tieni(Tasto k, bool giu) {
  const int d = k == Tasto::su ? 0 : k == Tasto::destra ? 1 : k == Tasto::giu ? 2 : k == Tasto::sinistra ? 3 : -1;
  if (d < 0) return;
  std::erase(tenuti_, d);
  if (!giu || pausa_ || foglio_ != Foglio::nessuno) return;
  if (const auto* s = davanti(); s && s->frecce()) tenuti_.push_back(d);
}

void Gioco::rilascia() {
  if (auto* s = davanti()) s->rilascia();
}

void Gioco::sospendi(bool ferma) {
  tenuti_.clear();
  if (auto* s = davanti()) s->sospendi(ferma);
}

void Gioco::perdi_fuoco() { sospendi(opzione(Impostazioni::ferma)); }

int Gioco::giri_motore() const {
  if (foglio_ != Foglio::nessuno) return 0;
  if (!tragitto_.via.empty() && vista_ == Vista::mappa) return 52 + std::min(26, tragitto_.passo * 2);
  const auto* s = davanti();
  return s ? s->motore() : 0;
}

const char* Gioco::ambiente() const {
  const auto* s = foglio_ == Foglio::nessuno ? davanti() : nullptr;
  return s ? s->ambiente() : nullptr;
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
const Discesa* Gioco::discesa() const { return nido_->discesa(); }
const Fuga* Gioco::fuga() const { return ospedale_->fuga(); }
const Sfida* Gioco::sfida() const { return corsa_->sfida(); }
const Lame* Gioco::duello() const { return duello_->duello(); }
bool Gioco::da_bob() const { return duello_->da_bob(); }
bool Gioco::in_nettuno() const { return nettuno_->aperta(); }
int Gioco::pagina_nettuno() const { return nettuno_->pagina(); }
const Incendio* Gioco::incendio() const { return fuoco_->incendio(); }
int Gioco::capitolo() const { return fuoco_->capitolo(); }
int Gioco::sala() const { return fuoco_->sala(); }
const Volo* Gioco::volo() const { return volo_->volo(); }
int Gioco::tappa() const { return volo_->tappa(); }
bool Gioco::alla_cloche() const { return volo_->alla_cloche(); }
const Valle::Vista& Gioco::aereo() const { return volo_->aereo(); }
std::size_t Gioco::album() const { return volo_->album(); }
const Fronte* Gioco::fronte() const { return convoglio_->fronte(); }
int Gioco::schieramento() const { return convoglio_->schieramento(); }
bool Gioco::a_tempo() const { return convoglio_->aperta() ? convoglio_->a_tempo() : ritorno_->a_tempo(); }
const Soccorso* Gioco::soccorso() const { return ritorno_->soccorso(); }
int Gioco::rientro() const { return ritorno_->rientro(); }
bool Gioco::apri_rogo() {
  if (!contiene(c_.gesti(), ROGO_SPENTO)) return false;
  fuoco_->entra_sala();
  return true;
}
