#include "app/avvio.hpp"

#include <charconv>
#include <cstdint>

namespace {
constexpr long ULTIMO_SEME = 999999, TANTI = 1000000000;

long numero(const std::string& nome, const std::string& s, long da, long a) {
  long v = 0;
  const char* fine = s.data() + s.size();
  if (const auto [dove, male] = std::from_chars(s.data(), fine, v); male == std::errc{} && dove == fine && v >= da && v <= a) return v;
  const std::string q = std::to_string(da), z = std::to_string(a);
  throw Avvio::Sbagliato({nome + " vuole un numero da " + q + " a " + z + ", non «" + s + "»",
                          nome + " takes a number from " + q + " to " + z + ", not “" + s + "”"});
}
}  // namespace

Avvio Avvio::leggi(const std::vector<std::string>& parole) {
  Avvio r;
  for (std::size_t i = 0; i < parole.size(); ++i) {
    const std::string& nome = parole[i];
    const auto valore = [&]() -> const std::string& {
      if (i + 1 == parole.size() || parole[i + 1].empty()) throw Sbagliato({"dopo " + nome + " manca il valore", nome + " needs a value"});
      return parole[++i];
    };
    if (nome == "--aiuto" || nome == "--help" || nome == "-h") r.aiuto = true;
    else if (nome == "--versione" || nome == "--version") r.versione = true;
    else if (nome == "--importa") r.importa = valore();
    else if (nome == "--seme") r.seme = numero(nome, valore(), 0, ULTIMO_SEME);
    else if (nome == "--fotogrammi") r.fotogrammi = numero(nome, valore(), 1, TANTI);
    else if (nome == "--scatto") r.scatto = valore();
    else throw Sbagliato({"opzione sconosciuta: " + nome, "unknown option: " + nome});
  }
  if (!r.scatto.empty() && r.fotogrammi < 0) {
    throw Sbagliato({"--scatto vuole anche --fotogrammi: l’immagine è quella dell’ultimo",
                     "--scatto also needs --fotogrammi: the picture is the last frame"});
  }
  return r;
}

std::string Avvio::istruzioni(bool italiano) {
  return italiano ? "Uso: segnale57 [opzioni]\n"
                    "  --importa CARTELLA   prepara le risorse dai dischi che stanno lì, senza aprire finestre, e finisce\n"
                    "  --seme N             comincia la pellicola numero N, da 0 a 999999\n"
                    "  --fotogrammi N       si chiude dopo N fotogrammi\n"
                    "  --scatto FILE.bmp    con --fotogrammi: salva l’ultimo\n"
                    "  --versione           dice la versione\n"
                    "  --aiuto              queste righe\n"
                  : "Usage: segnale57 [options]\n"
                    "  --importa FOLDER     build the resources from the disks in there, without opening windows, and exit\n"
                    "  --seme N             start reel number N, from 0 to 999999\n"
                    "  --fotogrammi N       quit after N frames\n"
                    "  --scatto FILE.bmp    with --fotogrammi: save the last one\n"
                    "  --version            print the version\n"
                    "  --help               these lines\n";
}
