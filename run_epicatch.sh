#!/bin/bash

set -e  # Arrêter en cas d'erreur

echo "🔧 Compilation du projet epicatch..."
cd epicatch || { echo "❌ Dossier 'epicatch' introuvable."; exit 1; }

# Compilation avec Makefile local
if [ -f Makefile ]; then
    make clean && make
else
    echo "❌ Aucun Makefile trouvé dans epicatch/"
    exit 1
fi

# Vérification que l'exécutable a été généré
if [ ! -f epicatch ]; then
    echo "❌ Compilation échouée : binaire 'epicatch' introuvable."
    exit 1
fi

echo "✅ Compilation réussie."

# Revenir à la racine
cd ..

# Dossier de données attendu
DATA_DIR="given_files/data"
if [ ! -d "$DATA_DIR" ]; then
    echo "❌ Données absentes dans '$DATA_DIR'."
    exit 1
fi

# Lancement du programme
echo "🚀 Lancement de ./epicatch/epicatch ..."
./epicatch/epicatch

# Résultat
STATUS=$?
if [ $STATUS -eq 0 ]; then
    echo "✅ Test terminé avec succès (code de sortie $STATUS)."
else
    echo "⚠️  Le programme s'est terminé avec le code $STATUS."
fi
