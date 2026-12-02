
import json
import sys

class Juego:
    def __init__(self, tamano=4, nombres=None):
        self.iniciar(tamano, nombres)

    def iniciar(self, tamano=4, nombres=None):
        if tamano not in [3, 4, 5]:
            tamano = 4

        self.n = tamano
        self.nombres = nombres or ["Jugador 1", "Jugador 2"]

        self.h = [[0] * self.n for _ in range(self.n + 1)]
        self.v = [[0] * (self.n + 1) for _ in range(self.n)]
        self.cajas = [[""] * self.n for _ in range(self.n)]

        self.turno = 0
        self.puntajes = [0, 0]
        self.terminado = False

    def jugar(self, tipo, fila, col):
        if self.terminado:
            return False

        if tipo == "H":
            if not (0 <= fila <= self.n and 0 <= col < self.n):
                return False
            if self.h[fila][col] == 1:
                return False
            self.h[fila][col] = 1

        elif tipo == "V":
            if not (0 <= fila < self.n and 0 <= col <= self.n):
                return False
            if self.v[fila][col] == 1:
                return False
            self.v[fila][col] = 1
        else:
            return False

        cerradas = 0

        for f in range(self.n):
            for c in range(self.n):
                if self.cajas[f][c] == "":
                    if (self.h[f][c] and self.h[f + 1][c]
                        and self.v[f][c] and self.v[f][c + 1]):

                        jugador = "J1" if self.turno == 0 else "J2"
                        self.cajas[f][c] = jugador
                        cerradas += 1

        self.puntajes[self.turno] += cerradas

        if cerradas == 0:
            self.turno = 1 - self.turno

        if sum(self.puntajes) == self.n * self.n:
            self.terminado = True

        return True

    def estado(self):
        ganador = None

        if self.terminado:
            if self.puntajes[0] > self.puntajes[1]:
                ganador = self.nombres[0]
            elif self.puntajes[1] > self.puntajes[0]:
                ganador = self.nombres[1]
            else:
                ganador = "Empate"

        return {
            "ok": True,
            "tamano": self.n,
            "horizontales": self.h,
            "verticales": self.v,
            "cajas": self.cajas,
            "puntajes": self.puntajes,
            "turno": self.turno,
            "jugador_actual": self.nombres[self.turno],
            "terminado": self.terminado,
            "ganador": ganador
        }


juego = Juego()

for linea in sys.stdin:
    try:
        datos = json.loads(linea)
        accion = datos.get("accion")

        if accion == "iniciar":
            juego.iniciar(
                datos.get("tamano", 4),
                datos.get("nombres")
            )
            respuesta = juego.estado()

        elif accion == "jugar":
            valido = juego.jugar(
                datos.get("tipo"),
                datos.get("fila"),
                datos.get("col")
            )
            respuesta = juego.estado()
            respuesta["jugada_valida"] = valido

        elif accion == "estado":
            respuesta = juego.estado()

        else:
            respuesta = {"ok": False, "error": "Accion desconocida"}

    except Exception as error:
        respuesta = {"ok": False, "error": str(error)}

    print(json.dumps(respuesta), flush=True)
