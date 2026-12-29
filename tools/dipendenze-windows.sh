#!/bin/bash
# Quello che serve a compilare per Windows da Linux: llvm-mingw e la SDL3 per MinGW, in tools/deps/windows (vedi tools/windows.cmake).
#   tools/dipendenze-windows.sh                 li scarica, 85 MB; ne occupano circa 600
#   tools/dipendenze-windows.sh --da CARTELLA   usa gli archivi che stanno già lì, senza rete
# Un archivio si estrae solo se la sua impronta è quella scritta qui. Quello che è già a posto non si rifà.
set -euo pipefail
RADICE="$(cd "$(dirname "$0")/.." && pwd)"; W="$RADICE/tools/deps/windows"
#      cartella    indirizzo; impronta SHA-256; che cosa se ne tiene
LLVM=(llvm-mingw https://github.com/mstorsjo/llvm-mingw/releases/download/20261117/llvm-mingw-20261117-ucrt-ubuntu-22.04-x86_64.tar.xz
      e7a15a49a2ea95e9f3d8a9d0cfabe5052a4b10fb4777cc54de5a8c27b64bb701 llvm-mingw-20261117-ucrt-ubuntu-22.04-x86_64)
SDL=(sdl3 https://github.com/libsdl-org/SDL/releases/download/release-3.2.10/SDL3-devel-3.2.10-mingw.tar.gz
     7ae252153992997470918917f899ef7e414c77b33685f43232a4f56c9cb75ac3 SDL3-3.2.10/x86_64-w64-mingw32)
basta() { echo "$1" >&2; exit 1; }

da=""
case "${1:-}" in
  "") ;;
  --da) da="$(cd "${2:?serve la cartella con gli archivi}" && pwd)";;
  *) echo "uso: tools/dipendenze-windows.sh [--da CARTELLA]" >&2; exit 2;;
esac
[[ "$(uname -sm)" == "Linux x86_64" ]] || basta "questo llvm-mingw è per Linux x86-64: per altri sistemi si prende quello adatto e si indica con LLVM_MINGW"
if [[ -L "$W" ]]; then echo "$W era un collegamento a $(readlink "$W"): si toglie il collegamento, non la cartella"; rm "$W"; fi
mkdir -p "$W"
P="$(mktemp -d "$W/.lavoro.XXXXXX")"; trap 'rm -rf "$P"' EXIT

metti() {
  local nome="$1" url="$2" impronta="$3" dentro="$4" a
  if [[ "$(cat "$W/$nome/.impronta" 2>/dev/null)" == "$impronta" ]]; then echo "$nome: già a posto"; return; fi
  [[ ! -e "$W/$nome" || -L "$W/$nome" || -e "$W/$nome/.impronta" ]] || basta "$W/$nome c'è già e non l'ha messa questo script: spostala tu"
  if [[ -n "$da" ]]; then a="$da/${url##*/}"; [[ -f "$a" ]] || basta "in $da manca ${url##*/}"
  else a="$P/${url##*/}"; echo "$nome: scarico $url"; curl -fL --proto '=https' --retry 3 -o "$a" "$url"; fi
  echo "$impronta  $a" | sha256sum --check --status || basta "$nome: l'impronta di ${url##*/} non è quella attesa; non si estrae"
  mkdir "$P/$nome"; tar -xf "$a" -C "$P/$nome" "$dentro"
  echo "$impronta" > "$P/$nome/$dentro/.impronta"      # per ultima: una cartella senza non è finita
  rm -rf "${W:?}/$nome"; mv "$P/$nome/$dentro" "$W/$nome"
  echo "$nome: a posto"
}
metti "${LLVM[@]}"
metti "${SDL[@]}"
