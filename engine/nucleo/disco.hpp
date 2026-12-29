#pragma once
// I file di chi gioca: scritti per intero o per niente, e mai buttati quando non si leggono più.
// Tutto ciò che il gioco salva passa di qui: partite, annali, impostazioni, mod, risorse ricavate dai dischi.
#include <cstddef>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

namespace nucleo {

// Prima il file nuovo accanto, fin sul disco vero, poi il cambio di nome: chi legge trova sempre il vecchio o il nuovo, interi.
// Falso se qualcosa non va; in quel caso il file di prima è rimasto com'era
[[nodiscard]] bool scrivi_sicuro(const std::filesystem::path& p, std::string_view s);

// Tutto il file, o niente se manca, non si legge o supera la misura
std::optional<std::string> leggi_file(const std::filesystem::path& p, std::size_t massimo = std::size_t{64} << 20);

// Cambia nome a un file che non si legge, senza coprire quelli messi da parte prima. Ritorna il nome nuovo, vuoto se non riesce
std::filesystem::path metti_da_parte(const std::filesystem::path& p);

// L'indirizzo file:// di una cartella, per chi deve aprirla: spazi, # e % non si possono lasciare come sono
std::string indirizzo(std::string_view percorso, bool windows);

}  // namespace nucleo
