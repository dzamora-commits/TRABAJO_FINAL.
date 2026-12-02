
import sys

TAMANO_MAXIMO = 5


class Juego:
    def __init__(self):
        self.iniciar(4, "Jugador 1", "Jugador 2")

    def iniciar(self, tamano, nombre1, nombre2):
        self.tamano = max(3, min(5, int(tamano)))
        self.turno = 0
        self.puntos = [0, 0]
        self.nombres = [nombre1, nombre2]
        self.terminado = False

        self.horizontales = [
            [-1 for _ in range(TAMANO_MAXIMO)]
            for _ in range(TAMANO_MAXIMO + 1)
        ]

        self.verticales = [
            [-1 for _ in range(TAMANO_MAXIMO + 1)]
            for _ in range(TAMANO_MAXIMO)
        ]

        self.cajas = [
            [-1 for _ in range(TAMANO_MAXIMO)]
            for _ in range(TAMANO_MAXIMO)
        ]

    def comprobar_cajas(self):
        cerradas = 0

        for f in range(self.tamano):
            for c in range(self.tamano):
                if self.cajas[f][c] == -1:
                    if (
                        self.horizontales[f][c] != -1
                        and self.horizontales[f + 1][c] != -1
                        and self.verticales[f][c] != -1
                        and self.verticales[f][c + 1] != -1
                    ):
                        self.cajas[f][c] = self.turno
                        self.puntos[self.turno] += 1
                        cerradas += 1

        return cerradas

    def jugar(self, tipo, fila, columna):
        if self.terminado:
            return

        if tipo == "H":
            if not (0 <= fila <= self.tamano):
                return
            if not (0 <= columna < self.tamano):
                return
            if self.horizontales[fila][columna] != -1:
                return

            self.horizontales[fila][columna] = self.turno

        elif tipo == "V":
            if not (0 <= fila < self.tamano):
                return
            if not (0 <= columna <= self.tamano):
                return
            if self.verticales[fila][columna] != -1:
                return

            self.verticales[fila][columna] = self.turno

        else:
            return

        cerradas = self.comprobar_cajas()

        if cerradas == 0:
            self.turno = 1 - self.turno

        if sum(self.puntos) == self.tamano * self.tamano:
            self.terminado = True

    def aplanar(self, matriz, filas, columnas):
        valores = []

        for f in range(filas):
            for c in range(columnas):
                valores.append(str(matriz[f][c]))

        return ",".join(valores)

    def estado(self):
        horizontal = self.aplanar(self.horizontales, 6, 5)
        vertical = self.aplanar(self.verticales, 5, 6)
        cajas = self.aplanar(self.cajas, 5, 5)

        return (
            f"{self.tamano}|{self.turno}|"
            f"{self.puntos[0]}|{self.puntos[1]}|"
            f"{int(self.terminado)}|"
            f"{horizontal}|{vertical}|{cajas}"
        )


juego = Juego()

for linea in sys.stdin:
    try:
        datos = linea.strip().split("|")

        if not datos or not datos[0]:
            print(juego.estado(), flush=True)
            continue

        comando = datos[0]

        if comando == "INICIAR":
            if len(datos) >= 4:
                juego.iniciar(
                    int(datos[1]),
                    datos[2],
                    datos[3]
                )

        elif comando == "JUGAR":
            if len(datos) >= 4:
                juego.jugar(
                    datos[1],
                    int(datos[2]),
                    int(datos[3])
                )

        elif comando == "ESTADO":
            pass

        else:
            print(
                f"Comando desconocido: {comando}",
                file=sys.stderr,
                flush=True
            )

        print(juego.estado(), flush=True)

    except Exception as error:
        print(
            f"Error en Python: {error}",
            file=sys.stderr,
            flush=True
        )
        print(juego.estado(), flush=True)
