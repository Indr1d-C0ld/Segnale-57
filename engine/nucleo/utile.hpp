#pragma once
// Le funzioni piccole che servono dappertutto: una copia sola.
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>

namespace nucleo {

inline std::size_t u(int i) { return static_cast<std::size_t>(i); }
inline std::string n(long long v) { return std::to_string(v); }

// ---- Parole ----
inline std::string segno(int v) { return (v > 0 ? "+" : v < 0 ? "−" : "") + n(std::abs(v)); }
inline std::string punto(std::string s) { return s + (s.empty() || s.back() == '.' ? "" : "."); }
inline std::string orologio(int m) {  // minuti dalla mezzanotte
  return (m < 600 ? "0" : "") + n(m / 60) + ":" + (m % 60 < 10 ? "0" : "") + n(m % 60);
}
// Solo le lettere senza accento: basta per estensioni e nomi di file
inline std::string minuscolo(std::string s) {
  for (char& c : s)
    if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
  return s;
}
// Una frase vuota non ha pezzi; «a,» ne ha due
inline std::vector<std::string> taglia(const std::string& s, char dove) {
  if (s.empty()) return {};
  std::vector<std::string> v(1);
  for (const char c : s) {
    if (c == dove) v.emplace_back();
    else v.back() += c;
  }
  return v;
}

// ---- Numeri ----
inline bool contiene(const std::vector<int>& v, int x) { return std::find(v.begin(), v.end(), x) != v.end(); }
inline int giu(float v) {  // floor, senza chiamate
  const int k = static_cast<int>(v);
  return k - (static_cast<float>(k) > v);
}
// Rimescolare: numeri che sembrano a caso e sono sempre gli stessi. Cambiarli sposta sassi, nuvole e traffico
inline std::uint32_t mischia(std::uint32_t x) {
  x ^= x >> 15;
  x *= 0x2c1b3c6du;
  x ^= x >> 12;
  x *= 0x297a2d39u;
  return x ^ x >> 15;
}
inline std::uint32_t mischia(std::uint32_t a, std::uint32_t b) {
  std::uint32_t h = a * 374761393u + b * 668265263u;
  h = (h ^ (h >> 13)) * 1274126177u;
  return h ^ (h >> 16);
}
inline int dado(int seme, int facce) {
  return static_cast<int>(mischia(static_cast<std::uint32_t>(seme) * 7919u + 13u) % static_cast<std::uint32_t>(facce));
}
inline float sorte(std::uint32_t x) { return static_cast<float>(mischia(x) >> 8) / 16777216.0f; }  // da 0 a 1

}  // namespace nucleo
