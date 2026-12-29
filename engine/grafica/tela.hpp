#pragma once
// La tela: 960x540 pixel, un byte per pixel, indice in una tavolozza di 256 colori. Tutto il gioco si disegna qui.
#include <algorithm>
#include <array>
#include <cstdint>
#include <vector>

namespace grafica {

inline constexpr int LARGO = 960, ALTO = 540;
using Colore = std::uint8_t;
using Tavolozza = std::array<std::uint32_t, 256>;  // 0xRRGGBB

// Dove stanno i colori
inline constexpr int BASI = 32, LIVELLI = 5;  // 0..159: i 32 colori del fondale, per 5 livelli di luce (0 = sotto i pannelli)
inline constexpr int VOLTI = 160, INCHIOSTRO = 192, ACCENTI = 208, CARTA = 224;
enum Tinta : Colore { CREMA = 232, SPENTO, AMBRA, ACQUA, ROSSO, NOTTE, BUIO, BORDO, VERDE, BIANCO, TASTO, TASTO_VIVO, VIOLA };

inline constexpr std::array<std::uint8_t, 16> BAYER{0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
inline float retino(int x, int y) { return (static_cast<float>(BAYER[static_cast<std::size_t>((y & 3) * 4 + (x & 3))]) + 0.5f) / 16.0f; }

// Scale2x: raddoppia una figura arrotondando le diagonali, senza colori nuovi. Oltre il bordo si ripete l'ultimo pixel, o c'è «fuori» se si
// dà
inline std::vector<Colore> raddoppia(const std::vector<Colore>& p, int w, int h, int fuori = -1) {
  const auto dove = [](int x, int y, int largo) {
    return static_cast<std::size_t>(y) * static_cast<std::size_t>(largo) + static_cast<std::size_t>(x);
  };
  const auto a = [&](int x, int y) {
    if (fuori >= 0 && (x < 0 || y < 0 || x >= w || y >= h)) return static_cast<Colore>(fuori);
    return p[dove(std::clamp(x, 0, w - 1), std::clamp(y, 0, h - 1), w)];
  };
  std::vector<Colore> r(p.size() * 4);
  for (int y = 0; y < h; ++y)
    for (int x = 0; x < w; ++x) {
      const Colore qui = a(x, y), su = a(x, y - 1), sotto = a(x, y + 1), sin = a(x - 1, y), des = a(x + 1, y);
      const bool spigolo = su != sotto && sin != des;
      const std::size_t alto = dove(x * 2, y * 2, w * 2), basso = dove(x * 2, y * 2 + 1, w * 2);
      r[alto] = spigolo && sin == su ? sin : qui;
      r[alto + 1] = spigolo && su == des ? des : qui;
      r[basso] = spigolo && sin == sotto ? sin : qui;
      r[basso + 1] = spigolo && sotto == des ? des : qui;
    }
  return r;
}

class Tela {
 public:
  Tela() : p_(static_cast<std::size_t>(LARGO) * ALTO, 0) {}
  Colore* riga(int y) { return p_.data() + static_cast<std::size_t>(y) * LARGO; }
  const Colore* riga(int y) const { return p_.data() + static_cast<std::size_t>(y) * LARGO; }
  void pixel(int x, int y, Colore c) {
    if (x >= 0 && y >= 0 && x < LARGO && y < ALTO) riga(y)[x] = c;
  }
  void rettangolo(int x, int y, int w, int h, Colore c) {
    const int x0 = std::max(x, 0), x1 = std::min(x + w, LARGO);
    if (x0 < x1)
      for (int j = std::max(y, 0); j < std::min(y + h, ALTO); ++j) std::fill(riga(j) + x0, riga(j) + x1, c);
  }
  void cornice(int x, int y, int w, int h, Colore c) {
    rettangolo(x, y, w, 1, c);
    rettangolo(x, y + h - 1, w, 1, c);
    rettangolo(x, y, 1, h, c);
    rettangolo(x + w - 1, y, 1, h, c);
  }
  void disco(int cx, int cy, int r, Colore c) {
    for (int j = -r; j <= r; ++j)
      for (int i = -r; i <= r; ++i)
        if (i * i + j * j <= r * r + r / 2) pixel(cx + i, cy + j, c);
  }
  // Velo scuro: il fondale scende al livello di luce più basso, gli altri colori si retinano col buio
  void velo(int x, int y, int w, int h) {
    for (int j = std::max(y, 0); j < std::min(y + h, ALTO); ++j)
      for (int i = std::max(x, 0); i < std::min(x + w, LARGO); ++i) {
        Colore& c = riga(j)[i];
        if (c < BASI * LIVELLI) c = static_cast<Colore>(c / LIVELLI * LIVELLI);
        else if ((i + j) & 1) c = BUIO;
      }
  }

 private:
  std::vector<Colore> p_;
};

}  // namespace grafica
