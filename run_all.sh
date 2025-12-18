#!/usr/bin/env bash
set -euo pipefail

# ------------------------------------------------------------------------------
# run_all.sh — Build + dummy server + epicatch + epifight
#
# Options (env):
#   VERBOSE=1           : show build commands (make not silent)
#   NO_COLOR=1          : disable colors
#   SERVER_IP=127.0.0.1 : dummy server IP
#   SERVER_PORT=8080    : dummy server port (must match epifight args)
#   SERVER_VERBOSE=1    : show server logs in terminal
#   SERVER_LOG=...      : server log file (default: build/epifight_dummy_server.log)
# ------------------------------------------------------------------------------

SERVER_SCRIPT="${SERVER_SCRIPT:-epifight_dummy_server.py}"
SERVER_IP="${SERVER_IP:-127.0.0.1}"
SERVER_PORT="${SERVER_PORT:-8080}"

EPICATCH_EXEC="${EPICATCH_EXEC:-epicatch/epicatch}"
EPIFIGHT_EXEC="${EPIFIGHT_EXEC:-epifight/epifight}"

VERBOSE="${VERBOSE:-0}"
SERVER_VERBOSE="${SERVER_VERBOSE:-0}"
SERVER_LOG="${SERVER_LOG:-build/epifight_dummy_server.log}"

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
warn() { printf "%s[WARN]%s %s\n" "${_YELLOW}" "${_RESET}" "$*"; }
err() { printf "%s[ERR]%s  %s\n" "${_RED}" "${_RESET}" "$*" >&2; }

SERVER_PID=""
cleanup() {
  if [[ -n "${SERVER_PID}" ]] && kill -0 "${SERVER_PID}" 2>/dev/null; then
    info "Arrêt du serveur dummy (PID ${SERVER_PID})"
    kill "${SERVER_PID}" >/dev/null 2>&1 || true
  fi
}
trap cleanup EXIT INT TERM

step "Compilation"
if [[ "${VERBOSE}" == "1" ]]; then
  make -C epicatch clean --no-print-directory
  make -C epifight clean --no-print-directory
  make -C epicatch --no-print-directory
  make -C epifight --no-print-directory
else
  make -C epicatch clean --no-print-directory -s
  make -C epifight clean --no-print-directory -s
  make -C epicatch --no-print-directory -s
  make -C epifight --no-print-directory -s
fi
ok "Compilation terminée"

step "Vérification"
if [[ ! -x "${EPICATCH_EXEC}" ]]; then
  err "Binaire '${EPICATCH_EXEC}' manquant ou non exécutable."
  exit 1
fi
if [[ ! -x "${EPIFIGHT_EXEC}" ]]; then
  err "Binaire '${EPIFIGHT_EXEC}' manquant ou non exécutable."
  exit 1
fi
ok "Binaires prêts"

step "Serveur Epifight (dummy)"
info "Démarrage sur ${SERVER_IP}:${SERVER_PORT} (${SERVER_SCRIPT})"
if [[ "${SERVER_VERBOSE}" == "1" ]]; then
  python3 "${SERVER_SCRIPT}" --host "${SERVER_IP}" --port "${SERVER_PORT}" &
else
  mkdir -p "$(dirname "${SERVER_LOG}")"
  python3 "${SERVER_SCRIPT}" --host "${SERVER_IP}" --port "${SERVER_PORT}" >"${SERVER_LOG}" 2>&1 &
  info "Logs serveur: ${SERVER_LOG}"
fi
SERVER_PID=$!
ok "Serveur lancé (PID ${SERVER_PID})"
sleep 0.2

step "Epicatch"
printf "%sAstuce:%s EPIC_INTERACTIVE=1 (mode clavier) | EPIC_STEP_MAPS=1 (réaffiche la carte) | EPIC_VERBOSE=1 (logs)\n" "${_DIM}" "${_RESET}"
./"${EPICATCH_EXEC}"

step "Epifight"
warn "Combat interactif: choisissez un ID d'attaque (ou 1..4)."
./"${EPIFIGHT_EXEC}" "${SERVER_IP}" "${SERVER_PORT}"

step "Fin"
ok "Exécution terminée"
