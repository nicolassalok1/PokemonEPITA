Dans Ubuntu (WSL), depuis la racine du projet :

- Tout lancer (build + serveur dummy + epicatch + epifight) : `./run_all.sh`
- Lancer uniquement epicatch : `./run_epicatch.sh`
- Lancer uniquement le serveur dummy : `python3 epifight_dummy_server.py --host 127.0.0.1 --port 8080`

Sous Windows (PowerShell), lance via WSL :
- `.\run_all.ps1` (équivalent de `./run_all.sh`)
- Exemple : `.\run_all.ps1 -Interactive`

Options utiles :
- `VERBOSE=1 ./run_all.sh` (affiche la sortie de `make`)
- `EPIC_VERBOSE=1 ./run_all.sh` (active les logs détaillés côté C++)
- `EPIC_INTERACTIVE=1 ./run_all.sh` (mode clavier dans `epicatch` : flèches / WASD, `q` pour quitter)
- `EPIC_SHOW_TRAIL=1 ./run_all.sh` (en mode clavier : affiche la trace `X`)
- `EPIC_STEP_MAPS=1 ./run_all.sh` (en mode auto : réaffiche la carte à chaque cible)
- `SERVER_VERBOSE=1 ./run_all.sh` (affiche les logs du serveur dummy dans le terminal)
- `NO_COLOR=1 ./run_all.sh` (désactive les couleurs)

Si tu vois l'erreur `/usr/bin/env: 'bash\r': No such file or directory`, convertis le script en LF :
`dos2unix run_all.sh` (ou `sed -i 's/\r$//' run_all.sh`).
