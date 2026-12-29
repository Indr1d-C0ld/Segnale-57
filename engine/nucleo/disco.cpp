#include "nucleo/disco.hpp"

#include <cerrno>
#include <cstdio>
#include <fstream>
#include <iterator>
#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>
#endif

namespace fs = std::filesystem;

namespace nucleo {

namespace {
#ifdef _WIN32
std::FILE* apri(const fs::path& p) { return _wfopen(p.c_str(), L"wb"); }
bool fino_in_fondo(std::FILE* f) { return _commit(_fileno(f)) == 0; }
#else
std::FILE* apri(const fs::path& p) { return std::fopen(p.c_str(), "wb"); }
bool fino_in_fondo(std::FILE* f) { return fsync(fileno(f)) == 0 || errno == EINVAL || errno == ENOTSUP; }      // ci sono dischi che non sanno farlo
#endif
}  // namespace

bool scrivi_sicuro(const fs::path& p, std::string_view s) {
  std::error_code e;
  if (p.has_parent_path()) fs::create_directories(p.parent_path(), e);
  fs::path nuovo = p;
  nuovo += ".nuovo";
  std::FILE* f = apri(nuovo);
  if (!f) return false;
  bool bene = std::fwrite(s.data(), 1, s.size(), f) == s.size() && std::fflush(f) == 0 && fino_in_fondo(f);
  bene = std::fclose(f) == 0 && bene;
  if (bene) { fs::rename(nuovo, p, e); bene = !e; }
  if (!bene) fs::remove(nuovo, e);
  return bene;
}

std::optional<std::string> leggi_file(const fs::path& p, std::size_t massimo) {
  std::error_code e;
  if (!fs::is_regular_file(p, e)) return {};
  const auto n = fs::file_size(p, e);
  if (e || n > massimo) return {};
  std::ifstream f(p, std::ios::binary);
  if (!f) return {};
  std::string s{std::istreambuf_iterator<char>(f), {}};
  if (f.bad()) return {};
  return s;
}

fs::path metti_da_parte(const fs::path& p) {
  for (int k = 1; k < 1000; ++k) {
    fs::path q = p;
    q += k == 1 ? ".rovinato" : ".rovinato-" + std::to_string(k);
    std::error_code e;
    if (fs::exists(fs::symlink_status(q, e))) continue;
    fs::rename(p, q, e);
    return e ? fs::path{} : q;
  }
  return {};
}

}  // namespace nucleo
