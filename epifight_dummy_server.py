import socket

HOST = '127.0.0.1'
PORT = 8080

print("📡 Serveur simulé Epifight en écoute...")
with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as s:
    s.bind((HOST, PORT))
    s.listen(1)
    conn, addr = s.accept()
    with conn:
        print(f"🔌 Connexion depuis {addr}")
        while True:
            data = conn.recv(1024)
            if not data:
                break
            print(f"📥 Reçu : {data.decode().strip()}")
            response = "0\n"
            print(f"📤 Réponse : {response.strip()}")
            conn.sendall(response.encode())
