#!/bin/bash
set -e

SERVER_IP="127.0.0.1"
SERVER_PORT="1337"

echo "[TEST] Connexion à un serveur déjà en cours d'exécution..."
./epifight/epifight $SERVER_IP $SERVER_PORT
