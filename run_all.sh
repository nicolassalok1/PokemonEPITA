#!/bin/bash
set -e

# === CONFIGURATION ===
SERVER_SCRIPT="epifight_dummy_server.py"
SERVER_PORT="1337"
SERVER_IP="127.0.0.1"

EPICATCH_EXEC="epicatch/epicatch"
EPIFIGHT_EXEC="epifight/epifight"

# === Compilation (si tu veux l'ajouter) ===
 echo "[INFO] Compilation du projet..."
 make -C epicatch
 make -C epifight

# === Vérification des exécutables ===
if [ ! -x "$EPICATCH_EXEC" ]; then
    echo "[ERREUR] Binaire '$EPICATCH_EXEC' manquant ou non exécutable."
    exit 1
fi
if [ ! -x "$EPIFIGHT_EXEC" ]; then
    echo "[ERREUR] Binaire '$EPIFIGHT_EXEC' manquant ou non exécutable."
    exit 1
fi

# === Lancement du serveur Python ===
echo "[INFO] Démarrage du serveur epifight..."
python3 "$SERVER_SCRIPT" &
SERVER_PID=$!
echo "[INFO] Serveur lancé avec PID $SERVER_PID"
sleep 1

# === Lancement d'epicatch (exploration) ===
echo "[INFO] Lancement de epicatch : $EPICATCH_EXEC"
./"$EPICATCH_EXEC"

# === Lancement d'epifight (combat client) ===
echo "[INFO] Lancement de epifight : $EPIFIGHT_EXEC $SERVER_IP $SERVER_PORT"
./"$EPIFIGHT_EXEC" $SERVER_IP $SERVER_PORT

# === Nettoyage ===
echo "[INFO] Arrêt du serveur epifight..."
kill "$SERVER_PID"

echo "[✅] Exécution terminée."
