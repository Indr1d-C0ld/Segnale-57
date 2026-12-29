#!/bin/bash
# Le regole giocano ancora le stesse partite? Uso: confronto.sh BANCO [PRIMO] [QUANTI] [--discesa …]
#   con le tabelle di ricerca (analysis/research, che vengono dagli originali): confronta passo per passo con il prototipo in JavaScript
#   senza: confronta l'impronta di tutte le partite con quella scritta in riferimenti.tsv, presa quando le due versioni coincidevano
#   se mancano anche le risorse ricavate dai dischi, e quel gruppo ne ha bisogno: esce con 77 e la prova si salta
# Cambiate apposta le regole, dopo il confronto con il prototipo: confronto.sh --aggiorna BANCO PRIMO QUANTI [--gruppo] riscrive l'impronta
set -euo pipefail
QUI="$(cd "$(dirname "$0")" && pwd)"
aggiorna=0; if [[ "${1:-}" == --aggiorna ]]; then aggiorna=1; shift; fi
BANCO="$1" PRIMO="${2:-0}" QUANTI="${3:-5000}" GRUPPO="${4:-}"
RIFERIMENTI="$QUI/riferimenti.tsv" CHIAVE="${GRUPPO:---campagna}	$PRIMO	$QUANTI"
T="$(mktemp -d)"; trap 'rm -rf "$T"' EXIT
esito=0; "$BANCO" "$PRIMO" "$QUANTI" ${GRUPPO:+"$GRUPPO"} > "$T/cpp" || esito=$?
if [[ $esito -ne 0 ]]; then exit $esito; fi
impronta="$(sha256sum < "$T/cpp" | cut -d' ' -f1)"
attesa="$(awk -F'\t' -v k="$CHIAVE" '$1 FS $2 FS $3 == k {print $4}' "$RIFERIMENTI")"
if [[ $aggiorna -eq 0 && -z "$attesa" ]]; then echo "in riferimenti.tsv manca questo gruppo: confronto.sh --aggiorna"; exit 1; fi

come="uguali all'impronta di riferimento"
if [[ -f "$QUI/../../analysis/research/admissions.json" ]]; then
  node "$QUI/oracolo.mjs" "$PRIMO" "$QUANTI" ${GRUPPO:+"$GRUPPO"} > "$T/js"
  if ! cmp -s "$T/cpp" "$T/js"; then echo "DIVERSI dal prototipo"; diff "$T/cpp" "$T/js" | head; exit 1; fi
  come="identiche al prototipo"
fi
if [[ $aggiorna -eq 1 ]]; then
  { grep -vF "$CHIAVE	" "$RIFERIMENTI" || true; printf '%s\t%s\n' "$CHIAVE" "$impronta"; } > "$T/nuovi"
  cat "$T/nuovi" > "$RIFERIMENTI"; echo "impronta scritta: $CHIAVE"; exit 0
fi
if [[ "$impronta" != "$attesa" ]]; then echo "DIVERSE dall'impronta di riferimento: $impronta invece di $attesa. Se le regole sono cambiate apposta: confronto.sh --aggiorna"; exit 1; fi
echo "$(wc -l < "$T/cpp") partite $come, $(awk '{n+=$3} END {print n}' "$T/cpp") passi; esiti: $(awk '{print $4}' "$T/cpp" | sort | uniq -c | awk '{printf "%s×%s ", $2, $1}')"
