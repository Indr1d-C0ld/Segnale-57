#!/bin/bash
# Avvia Segnale 57 (motore C++), compilandolo la prima volta.
QUI="$(cd "$(dirname "$0")" && pwd)"      # senza spostarsi: un percorso dato a --importa vale da dove lo si scrive
[[ -x "$QUI/engine/build/segnale57" ]] || "$QUI/engine/costruisci.sh"
exec "$QUI/engine/build/segnale57" "$@"
