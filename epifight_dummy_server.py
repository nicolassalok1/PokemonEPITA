import argparse
import socket


def main() -> int:
    parser = argparse.ArgumentParser(description="Dummy server for epifight client")
    parser.add_argument("--host", default="127.0.0.1", help="Bind IP (default: 127.0.0.1)")
    parser.add_argument("--port", type=int, default=8080, help="Bind port (default: 8080)")
    args = parser.parse_args()

    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as server:
        server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        server.bind((args.host, args.port))
        server.listen(1)

        print(
            f"📡 Serveur simulé Epifight en écoute sur {args.host}:{args.port} (Ctrl+C pour arrêter)...",
            flush=True,
        )

        try:
            while True:
                conn, addr = server.accept()
                with conn:
                    print(f"🔌 Connexion depuis {addr[0]}:{addr[1]}", flush=True)
                    while True:
                        data = conn.recv(1024)
                        if not data:
                            print("👋 Client déconnecté. En attente d'une nouvelle connexion...", flush=True)
                            break

                        message = data.decode(errors="replace").strip()
                        if message:
                            print(f"📨 Reçu : {message}", flush=True)

                        response = "0\n"
                        conn.sendall(response.encode())
        except KeyboardInterrupt:
            print("\n🛑 Arrêt demandé, fermeture du serveur.", flush=True)
            return 0

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
