"""Faz uma pergunta ao jogo rodando. Uso: python perguntar.py "onde bolinha" [porta]"""
import socket
import sys

if len(sys.argv) < 2:
    sys.exit('uso: python perguntar.py "onde bolinha" [porta]')
porta = int(sys.argv[2]) if len(sys.argv) > 2 else 7777
try:
    with socket.create_connection(("127.0.0.1", porta), timeout=3) as s:
        s.sendall(sys.argv[1].encode() + b"\n")
        print(s.makefile().readline().rstrip())
except OSError:
    sys.exit(f"jogo nao esta rodando na porta {porta}")
