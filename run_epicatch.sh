#!/usr/bin/env bash
set -euo pipefail

# Options (env):
#   VERBOSE=1  : show make output
#   NO_COLOR=1 : disable colors

VERBOSE="${VERBOSE:-0}"

if [[ -t 1 && -z "${NO_COLOR:-}" ]]; then
  _BOLD=$'\033[1m'
  _DIM=$'\033[2m'
  _RED=$'\033[31m'
  _GREEN=$'\033[32m'
  _YELLOW=$'\033[33m'
  _BLUE=$'\033[34m'
  _RESET=$'\033[0m'
else
  _BOLD='' _DIM='' _RED='' _GREEN='' _YELLOW='' _BLUE='' _RESET=''
fi

step() { printf "\n%s== %s ==%s\n" "${_BOLD}" "$*" "${_RESET}"; }
info() { printf "%s[INFO]%s %s\n" "${_BLUE}" "${_RESET}" "$*"; }
ok() { printf "%s[OK]%s   %s\n" "${_GREEN}" "${_RESET}" "$*"; }
err() { printf "%s[ERR]%s  %s\n" "${_RED}" "${_RESET}" "$*" >&2; }

step "Compilation (epicatch)"
if [[ ! -d epicatch ]]; then
  err "Dossier 'epicatch' introuvable."
  exit 1
fi

pushd epicatch >/dev/null
if [[ ! -f Makefile ]]; then
  err "Aucun Makefile trouvé dans epicatch/."
  exit 1
fi

if [[ "${VERBOSE}" == "1" ]]; then
  make clean --no-print-directory
  make --no-print-directory
else
  make clean --no-print-directory -s
  make --no-print-directory -s
fi
popd >/dev/null

if [[ ! -x epicatch/epicatch ]]; then
  err "Compilation échouée : binaire 'epicatch/epicatch' introuvable."
  exit 1
fi
ok "Compilation réussie"

step "Vérification des données"
DATA_DIR="given_files/data"
if [[ ! -d "${DATA_DIR}" ]]; then
  err "Données absentes dans '${DATA_DIR}'."
  exit 1
fi
ok "Données OK"

step "Lancement"
info "Exécution de ./epicatch/epicatch"
set +e
./epicatch/epicatch
STATUS=$?
set -e

if [[ ${STATUS} -eq 0 ]]; then
  ok "Terminé (code ${STATUS})"
else
  printf "%s[WARN]%s Le programme s'est terminé avec le code %s\n" "${_YELLOW}" "${_RESET}" "${STATUS}"
fi
