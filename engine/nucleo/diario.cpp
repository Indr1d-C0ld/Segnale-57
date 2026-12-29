#include "nucleo/diario.hpp"

#include <algorithm>
#include <array>
#include <ctime>
#include <fstream>
#include <mutex>

namespace fs = std::filesystem;

namespace nucleo {
namespace {

struct Diario {
  std::mutex chiave;
  std::ofstream f;
  std::vector<std::pair<std::string, std::string>> brevi;
  std::string ultima;
  long volte = 0;
  std::size_t scritti = 0;
};
Diario& diario() {
  static Diario d;
  return d;
}

void riga(Diario& d, std::string_view s) {
  const std::time_t t = std::time(nullptr);
  std::array<char, 16> ora{};
  if (const std::tm* q = std::localtime(&t)) std::strftime(ora.data(), ora.size(), "%H:%M:%S  ", q);
  d.f << ora.data() << s << '\n' << std::flush;
  d.scritti += s.size() + 11;
}
void ripetute(Diario& d) {
  if (d.volte) riga(d, "  (altre " + std::to_string(d.volte) + " volte)");
  d.volte = 0;
}

}  // namespace

bool apri_diario(const fs::path& file, std::vector<std::pair<std::string, std::string>> brevi) {
  Diario& d = diario();
  const std::scoped_lock l(d.chiave);
  if (d.f.is_open()) d.f.close();
  std::error_code e;
  if (file.has_parent_path()) fs::create_directories(file.parent_path(), e);
  fs::path vecchio = file;
  vecchio.replace_filename(file.stem());
  vecchio += "-precedente";
  vecchio += file.extension();
  if (fs::exists(file, e)) fs::rename(file, vecchio, e);
  d.f.clear();
  d.f.open(file, std::ios::binary | std::ios::trunc);
  std::erase_if(brevi, [](const auto& b) { return b.first.size() < 2; });
  for (auto& [da, a] : brevi)
    while (da.size() > 1 && (da.back() == '/' || da.back() == '\\')) da.pop_back();
  // prima le più lunghe: la cartella delle partite sta dentro quella personale
  std::stable_sort(brevi.begin(), brevi.end(), [](const auto& a, const auto& b) { return a.first.size() > b.first.size(); });
  d.brevi = std::move(brevi);
  d.ultima.clear();
  d.volte = 0;
  d.scritti = 0;
  return d.f.is_open();
}

void chiudi_diario() {
  Diario& d = diario();
  const std::scoped_lock l(d.chiave);
  if (!d.f.is_open()) return;
  ripetute(d);
  d.f.close();
}

void annota(std::string_view che) {
  Diario& d = diario();
  const std::scoped_lock l(d.chiave);
  if (!d.f.is_open()) return;
  std::string s(che);
  for (const auto& [da, a] : d.brevi)
    for (std::size_t i = s.find(da); i != std::string::npos; i = s.find(da, i + a.size())) s.replace(i, da.size(), a);
  for (char& c : s)
    if (static_cast<unsigned char>(c) < 32) c = ' ';  // una riga resta una riga
  if (s == d.ultima) {
    ++d.volte;
    return;
  }
  ripetute(d);
  if (d.scritti + s.size() > DIARIO_MASSIMO) {
    riga(d, "Il diario si ferma qui: è troppo lungo.");
    d.f.close();
    return;
  }
  riga(d, s);
  d.ultima = std::move(s);
}

std::string scritto(const fs::path& p) {
  const auto s = p.u8string();
  return {s.begin(), s.end()};
}

}  // namespace nucleo
