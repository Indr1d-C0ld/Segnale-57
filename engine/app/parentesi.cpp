// Quello che ogni parentesi nella campagna ha in comune: il menu, la pausa, salvare e caricare.
#include "app/parentesi.hpp"

#include <algorithm>

#include "nucleo/utile.hpp"

using namespace nucleo;
using namespace grafica;

void Gioco::Parentesi::menu(const std::vector<Voce>& v, Tasto k, bool esci) {
  const int m = static_cast<int>(v.size());
  int& s = g_.scelta_;
  s = std::clamp(s, 0, m - 1);
  if (k == Tasto::giu) s = (s + 1) % m;
  if (k == Tasto::su) s = (s + m - 1) % m;
  const int i = esci && k == Tasto::esc            ? m - 1
                : k == Tasto::invio                ? s
                : k >= Tasto::n1 && k <= Tasto::n9 ? static_cast<int>(k) - static_cast<int>(Tasto::n1)
                                                   : -1;
  if (i >= 0 && i < m) v[u(i)].fai();
}

void Gioco::Parentesi::elenco(Tela& t, const std::vector<Voce>& v, int px, int y, int w, int h, int passo) {
  const int m = static_cast<int>(v.size());
  g_.scelta_ = std::clamp(g_.scelta_, 0, m - 1);
  for (int i = 0; i < m; ++i) g_.bottone(t, px, y + i * passo, w, h, v[u(i)], i, true);
}

std::vector<Gioco::Voce> Gioco::Parentesi::voci_di_pausa(const char* it, const char* en) {
  std::vector<Voce> v{{T("Riprendi", "Resume"), "", [this] { g_.pausa_ = false; }, CREMA},
                      {T("Impostazioni", "Settings"), "", [this] { g_.apri_impostazioni(); }, CREMA}};
  if (it && !g_.libera_) {
    v.push_back({T("Salva", "Save"), "", [this, it, en] { salva(it, en); }, CREMA});
    v.push_back({T("Carica", "Load"), "", [this] { carica(); }, CREMA});
  }
  return v;
}

Gioco::Voce Gioco::Parentesi::voce_lingua() {
  return {"Italiano / English", "", [this] { g_.opzione(Impostazioni::lingua, g_.t_.italiano); }, CREMA};
}

void Gioco::Parentesi::salva(const char* it, const char* en) {
  g_.avvisa(g_.salva() ? T(it, en) : T("Salvataggio non riuscito", "Could not save"));
}

void Gioco::Parentesi::carica() {
  g_.avvisa(g_.carica() ? T("Partita caricata", "Game loaded") : T("Nessuna partita valida", "No valid save"));
}
