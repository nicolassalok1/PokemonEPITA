Dans Ubuntu (WSL), depuis la racine du projet :

- Tout lancer (build + serveur dummy + epicatch + epifight) : `./run_all.sh`
- Lancer uniquement epicatch : `./run_epicatch.sh`
- Lancer uniquement le serveur dummy : `python3 epifight_dummy_server.py --host 127.0.0.1 --port 8080`

Options utiles :
- `VERBOSE=1 ./run_all.sh` (affiche la sortie de `make`)
- `EPIC_VERBOSE=1 ./run_all.sh` (active les logs détaillés côté C++)
- `NO_COLOR=1 ./run_all.sh` (désactive les couleurs)
