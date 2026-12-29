#include "nucleo/disco.hpp"

#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <system_error>
#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif

#include "nucleo/diario.hpp"

namespace fs = std::filesystem;

namespace nucleo {

namespace {
#ifdef _WIN32
std::FILE* apri(const fs::path& p) { return _wfopen(p.c_str(), L"wb"); }
bool fino_in_fondo(std::FILE* f) { return _commit(_fileno(f)) == 0; }
#else
std::FILE* apri(const fs::path& p) { return std::fopen(p.c_str(), "wb"); }
bool fino_in_fondo(std::FILE* f) {
  return fsync(fileno(f)) == 0 || errno == EINVAL || errno == ENOTSUP;
}  // ci sono dischi che non sanno farlo
#endif
std::string perche(int numero) { return std::generic_category().message(numero); }
}  // namespace

bool scrivi_sicuro(const fs::path& p, std::string_view s) {
  std::error_code e;
  if (p.has_parent_path()) fs::create_directories(p.parent_path(), e);
  fs::path nuovo = p;
  nuovo += ".nuovo";
  errno = 0;
  std::FILE* f = apri(nuovo);
  if (!f) {
    annota("non si può scrivere " + scritto(p) + ": " + perche(errno));
    return false;
  }
  bool bene = std::fwrite(s.data(), 1, s.size(), f) == s.size() && std::fflush(f) == 0 && fino_in_fondo(f);
  int guasto = bene ? 0 : errno;
  if (std::fclose(f) != 0 && bene) {
    bene = false;
    guasto = errno;
  }
  std::string motivo = perche(guasto);
  if (bene) {
    fs::rename(nuovo, p, e);
    bene = !e;
    motivo = e.message();
  }
  if (!bene) {
    annota("non scritto " + scritto(p) + ": " + motivo);
    fs::remove(nuovo, e);
  }
  return bene;
}

std::optional<std::string> leggi_file(const fs::path& p, std::size_t massimo) {
  std::error_code e;
  if (!fs::is_regular_file(p, e)) return {};  // che manchi è normale: non si annota
  const auto no = [&](const std::string& motivo) {
    annota("non letto " + scritto(p) + ": " + motivo);
    return std::nullopt;
  };
  const auto n = fs::file_size(p, e);
  if (e) return no(e.message());
  if (n > massimo) return no("è di " + std::to_string(n) + " byte, il massimo è " + std::to_string(massimo));
  errno = 0;
  std::ifstream f(p, std::ios::binary);
  if (!f) return no(perche(errno));
  std::string s{std::istreambuf_iterator<char>(f), {}};
  if (f.bad()) return no(perche(errno));
  return s;
}

fs::path metti_da_parte(const fs::path& p) {
  for (int k = 1; k < 1000; ++k) {
    fs::path q = p;
    q += k == 1 ? ".rovinato" : ".rovinato-" + std::to_string(k);
    std::error_code e;
    if (fs::exists(fs::symlink_status(q, e))) continue;
    fs::rename(p, q, e);
    annota((e ? "non si riesce a mettere da parte " : "messo da parte ") + scritto(p) +
           (e ? ": " + e.message() : " come " + scritto(q.filename())));
    return e ? fs::path{} : q;
  }
  return {};
}

std::string indirizzo(std::string_view percorso, bool windows) {
  std::string p(percorso);
  if (windows) std::replace(p.begin(), p.end(), '\\', '/');
  std::string s = p.starts_with("//") ? "file:" : p.starts_with('/') ? "file://" : "file:///";  // rete di Windows, assoluto, C:/
  for (const char c : p) {
    const auto b = static_cast<unsigned char>(c);
    // Windows legge le lettere accentate codificate nella sua vecchia tabella, non in UTF-8: a lui si lasciano intere
    const bool liscia =
        (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || std::string_view("0123456789/-._~").find(c) != std::string_view::npos;
    if (liscia || (windows && (c == ':' || b >= 128))) s += c;
    else {
      s += '%';
      s += "0123456789ABCDEF"[b / 16];
      s += "0123456789ABCDEF"[b % 16];
    }
  }
  return s;
}

}  // namespace nucleo
