#pragma once
// Il diario: un file di testo con quello che è successo dall'avvio, da allegare quando qualcosa non va.
// Versione, sistema, mod, errori di lettura e di scrittura. Resta sul computer di chi gioca, e i percorsi personali ci
// finiscono abbreviati. Finché non lo si apre annota() non fa niente: prove e strumenti non ne lasciano.
#include <cstddef>
#include <filesystem>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace nucleo {

// Quello dell'avvio prima diventa diario-precedente.txt: se il gioco è caduto, riaprirlo non cancella le tracce.
// brevi: cartella -> come scriverla. Falso se non si riesce ad aprirlo; il gioco va avanti lo stesso
bool apri_diario(const std::filesystem::path& file, std::vector<std::pair<std::string, std::string>> brevi = {});
void chiudi_diario();

// Una riga, con l'ora, subito sul disco. Si può chiamare da qualunque filo. La stessa riga ripetuta si scrive una volta sola
void annota(std::string_view che);

inline constexpr std::size_t DIARIO_MASSIMO = std::size_t{256} << 10;  // oltre si smette: un guasto che si ripete non riempie il disco

std::string scritto(const std::filesystem::path& p);  // il percorso in UTF-8, su ogni sistema

}  // namespace nucleo
