#pragma once
// Gli archivi ZIP: l'unico posto che li sa leggere. Servono per le mod in un file solo (Pacco) e per i dischi originali (grafica/origini).
// L'elenco si legge senza decomprimere niente: chi chiama guarda nomi e misure, decide che cosa accettare e solo dopo estrae.
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace nucleo {

// Una voce dell'elenco, com'è scritta nell'archivio: il nome può essere qualunque cosa, le misure sono solo dichiarate
struct VoceZip {
  std::string nome;  // con le barre normali
  std::uint32_t somma = 0;
  size_t stretto = 0, largo = 0, dove = 0;  // byte compressi e no; dove comincia la sua intestazione
  unsigned metodo = 0;
  bool cartella = false, collegamento = false, cifrata = false;
};
std::vector<VoceZip> elenco_zip(std::string_view zip);       // std::runtime_error se non è uno ZIP o è troncato
std::string estrai(std::string_view zip, const VoceZip& v);  // misura e somma di controllo devono tornare; std::runtime_error

// Una mod in un file solo: un normale ZIP, che chiunque può aprire e fare con gli strumenti che ha già.
// Si legge con cura: niente percorsi che escono dalla cartella, niente collegamenti, misure limitate prima di allocare.
struct Pacco {
  // nome con le barre normali, relativo
  struct Voce {
    std::string nome, dati;
  };
  struct Limiti {
    size_t file = 2000, uno = 8u << 20, tutti = 64u << 20;
  };
  std::vector<Voce> voci;
  static Pacco apri(std::string_view zip);  // std::runtime_error col motivo
  static Pacco apri(std::string_view zip, const Limiti& l);
  std::string zip() const;  // sempre gli stessi byte a parità di contenuto
};

bool percorso_sicuro(const std::string& nome);  // relativo, senza "..", senza nomi che Windows non accetta
std::uint32_t crc32(const std::string& dati);
std::string sgonfia(std::string_view dati, size_t attesi);  // deflate; std::runtime_error se non torna
std::string gonfia(const std::string& dati);                // il contrario: LZ77 e codici fissi, semplice e sempre uguale

}  // namespace nucleo
