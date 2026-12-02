
#include <winsock2.h>
#include <ws2tcpip.h>
#include <SFML/Graphics.hpp>
#include <iostream>
#include <string>
#include <sstream>
#include <vector>
#include <cmath>

using namespace std;

// ==========================================
// CONEXION CON JAVA
// ==========================================

SOCKET conexion = INVALID_SOCKET;
bool conectado = false;

bool conectarJava() {

    WSADATA datos;

    if (WSAStartup(MAKEWORD(2, 2), &datos) != 0) {
        cout << "Error al iniciar Winsock." << endl;
        return false;
    }

    conexion = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    if (conexion == INVALID_SOCKET) {
        cout << "Error al crear el socket." << endl;
        WSACleanup();
        return false;
    }

    sockaddr_in servidor{};

    servidor.sin_family = AF_INET;
    servidor.sin_port = htons(5000);

    inet_pton(AF_INET, "127.0.0.1", &servidor.sin_addr);

    if (connect(
        conexion,
        (sockaddr*)&servidor,
        sizeof(servidor)
    ) == SOCKET_ERROR) {

        cout << "No se pudo conectar con Java." << endl;

        closesocket(conexion);
        conexion = INVALID_SOCKET;
        WSACleanup();

        return false;
    }

    conectado = true;

    cout << "C++ conectado correctamente con Java." << endl;

    return true;
}

bool enviarMensaje(const string& mensaje) {

    if (!conectado) {
        return false;
    }

    string texto = mensaje + "\n";
    int enviados = 0;
    int total = static_cast<int>(texto.size());

    while (enviados < total) {

        int resultado = send(
            conexion,
            texto.c_str() + enviados,
            total - enviados,
            0
        );

        if (resultado == SOCKET_ERROR || resultado == 0) {
            cout << "Error enviando mensaje." << endl;
            return false;
        }

        enviados += resultado;
    }

    return true;
}

bool recibirMensaje(string& respuesta) {

    if (!conectado) {
        return false;
    }

    respuesta.clear();

    char caracter;

    while (true) {

        int resultado = recv(conexion, &caracter, 1, 0);

        if (resultado <= 0) {
            cout << "Error recibiendo respuesta de Java." << endl;
            return false;
        }

        if (caracter == '\n') {
            break;
        }

        if (caracter != '\r') {
            respuesta += caracter;
        }
    }

    return true;
}

// ==========================================
// VARIABLES DEL JUEGO
// ==========================================

const int ANCHO = 580;
const int ALTO = 970;

const float BOARD_X = 95;
const float BOARD_Y = 415;
const float BOARD_SIZE = 390;

const sf::Color FONDO(15, 24, 43);
const sf::Color PANEL(31, 43, 62);
const sf::Color AZUL(48, 190, 245);
const sf::Color ROSADO(239, 111, 143);
const sf::Color BLANCO(240, 245, 250);
const sf::Color GRIS(52, 68, 88);

int tamano = 4;
int turno = 0;

int horizontales[6][5];
int verticales[5][6];
int cajas[5][5];

int puntos[2] = {0, 0};

string nombres[2] = {"Jugador 1", "Jugador 2"};

bool terminado = false;
int campoActivo = -1;

// ==========================================
// FUNCIONES AUXILIARES
// ==========================================

vector<string> separar(const string& texto, char separador) {

    vector<string> partes;
    string parte;
    stringstream flujo(texto);

    while (getline(flujo, parte, separador)) {
        partes.push_back(parte);
    }

    return partes;
}

vector<int> convertirNumeros(const string& texto) {

    vector<string> partes = separar(texto, ',');
    vector<int> numeros;

    for (const string& parte : partes) {
        numeros.push_back(stoi(parte));
    }

    return numeros;
}

// ==========================================
// RECIBIR ESTADO DESDE PYTHON
// ==========================================

bool actualizarEstado() {

    string respuesta;

    if (!recibirMensaje(respuesta)) {
        return false;
    }

    cout << "Respuesta recibida: " << respuesta << endl;

vector<string> datos = separar(respuesta, '|');

cout << "Cantidad de datos: " << datos.size() << endl;

if (datos.size() != 8) {
    cout << "Respuesta incorrecta desde Python." << endl;
    return false;
}

    try {

        tamano = stoi(datos[0]);
        turno = stoi(datos[1]);

        puntos[0] = stoi(datos[2]);
        puntos[1] = stoi(datos[3]);

        terminado = stoi(datos[4]) == 1;

        vector<int> h = convertirNumeros(datos[5]);
        vector<int> v = convertirNumeros(datos[6]);
        vector<int> b = convertirNumeros(datos[7]);

        if (h.size() != 30 || v.size() != 30 || b.size() != 25) {
            cout << "El tablero recibido tiene un tamano incorrecto." << endl;
            return false;
        }

        int indice = 0;

        for (int f = 0; f < 6; f++) {
            for (int c = 0; c < 5; c++) {
                horizontales[f][c] = h[indice++];
            }
        }

        indice = 0;

        for (int f = 0; f < 5; f++) {
            for (int c = 0; c < 6; c++) {
                verticales[f][c] = v[indice++];
            }
        }

        indice = 0;

        for (int f = 0; f < 5; f++) {
            for (int c = 0; c < 5; c++) {
                cajas[f][c] = b[indice++];
            }
        }

    } catch (...) {

        cout << "No se pudo interpretar el estado del juego." << endl;
        return false;
    }

    return true;
}

// ==========================================
// ENVIAR COMANDOS A PYTHON POR JAVA
// ==========================================

void iniciarPartida() {

    if (!conectado) {
        return;
    }

    // Evitar que el separador del protocolo aparezca en los nombres
    for (int i = 0; i < 2; i++) {
        for (char& caracter : nombres[i]) {
            if (caracter == '|') {
                caracter = ' ';
            }
        }
    }

    string mensaje =
        "INICIAR|" + to_string(tamano) + "|" +
        nombres[0] + "|" + nombres[1];

    if (enviarMensaje(mensaje)) {
        actualizarEstado();
    }
}

void enviarJugada(char tipo, int fila, int columna) {

    if (!conectado || terminado) {
        return;
    }

    string mensaje =
        "JUGAR|" + string(1, tipo) + "|" +
        to_string(fila) + "|" + to_string(columna);

    if (enviarMensaje(mensaje)) {
        actualizarEstado();
    }
}

// ==========================================
// DIBUJAR TEXTO CENTRADO
// ==========================================

void dibujarTexto(
    sf::RenderWindow& ventana,
    sf::Font& fuente,
    string contenido,
    unsigned int size,
    sf::Color color,
    float x,
    float y
) {

    sf::Text texto(fuente, contenido, size);

    texto.setFillColor(color);

    sf::FloatRect limites = texto.getLocalBounds();

    texto.setOrigin({
        limites.position.x + limites.size.x / 2,
        limites.position.y + limites.size.y / 2
    });

    texto.setPosition({x, y});

    ventana.draw(texto);
}

// ==========================================
// DIBUJAR RECTANGULOS
// ==========================================

void dibujarRectangulo(
    sf::RenderWindow& ventana,
    float x,
    float y,
    float ancho,
    float alto,
    sf::Color color
) {

    sf::RectangleShape rectangulo({ancho, alto});

    rectangulo.setPosition({x, y});
    rectangulo.setFillColor(color);

    ventana.draw(rectangulo);
}

// ==========================================
// COMPROBAR CLIC EN BOTONES
// ==========================================

bool dentro(
    sf::Vector2f mouse,
    float x,
    float y,
    float ancho,
    float alto
) {

    return mouse.x >= x &&
           mouse.x <= x + ancho &&
           mouse.y >= y &&
           mouse.y <= y + alto;
}

// ==========================================
// DIBUJAR TABLERO Y MARCADORES
// ==========================================

void dibujarJuego(
    sf::RenderWindow& ventana,
    sf::Font& fuente
) {

    ventana.clear(FONDO);

    dibujarTexto(
        ventana, fuente, "DOTS AND BOXES",
        31, BLANCO, 290, 85
    );

    dibujarTexto(
        ventana, fuente, "Algoritmia y Programacion",
        16, sf::Color(155, 174, 198), 290, 125
    );

    dibujarTexto(
        ventana, fuente, "Ingenieria Electrica (UTP)",
        16, sf::Color(155, 174, 198), 290, 150
    );

    // NOMBRES

    dibujarRectangulo(ventana, 60, 175, 460, 57, PANEL);

    dibujarTexto(
        ventana, fuente, "J1:",
        16, AZUL, 90, 195
    );

    dibujarRectangulo(
        ventana, 115, 183, 120, 30,
        campoActivo == 0
            ? sf::Color(38, 65, 95)
            : sf::Color(18, 29, 47)
    );

    dibujarTexto(
        ventana, fuente, nombres[0],
        14, BLANCO, 175, 198
    );

    dibujarTexto(
        ventana, fuente, "J2:",
        16, ROSADO, 265, 195
    );

    dibujarRectangulo(
        ventana, 290, 183, 120, 30,
        campoActivo == 1
            ? sf::Color(75, 48, 67)
            : sf::Color(18, 29, 47)
    );

    dibujarTexto(
        ventana, fuente, nombres[1],
        14, BLANCO, 350, 198
    );

    dibujarRectangulo(
        ventana, 430, 181, 80, 36,
        sf::Color(38, 105, 235)
    );

    dibujarTexto(
        ventana, fuente, "Aplicar",
        14, BLANCO, 470, 199
    );

    // MARCADORES

    dibujarRectangulo(ventana, 62, 250, 218, 100, PANEL);
    dibujarRectangulo(ventana, 302, 250, 216, 100, PANEL);

    sf::RectangleShape borde1({218, 100});
    borde1.setPosition({62, 250});
    borde1.setFillColor(sf::Color::Transparent);
    borde1.setOutlineThickness(turno == 0 ? 2 : 0);
    borde1.setOutlineColor(AZUL);
    ventana.draw(borde1);

    sf::RectangleShape borde2({216, 100});
    borde2.setPosition({302, 250});
    borde2.setFillColor(sf::Color::Transparent);
    borde2.setOutlineThickness(turno == 1 ? 2 : 0);
    borde2.setOutlineColor(ROSADO);
    ventana.draw(borde2);

    dibujarTexto(
        ventana, fuente, nombres[0],
        17, AZUL, 171, 277
    );

    dibujarTexto(
        ventana, fuente, to_string(puntos[0]),
        34, BLANCO, 171, 318
    );

    dibujarTexto(
        ventana, fuente, nombres[1],
        17, ROSADO, 410, 277
    );

    dibujarTexto(
        ventana, fuente, to_string(puntos[1]),
        34, BLANCO, 410, 318
    );

    // TURNO Y GANADOR

    if (!terminado) {

        dibujarTexto(
            ventana, fuente,
            "Turno actual: " + nombres[turno],
            21,
            turno == 0 ? AZUL : ROSADO,
            290, 370
        );

    } else {

        string ganador = "Empate";

        if (puntos[0] > puntos[1]) {
            ganador = "Ganador: " + nombres[0];
        }

        if (puntos[1] > puntos[0]) {
            ganador = "Ganador: " + nombres[1];
        }

        dibujarTexto(
            ventana, fuente, ganador,
            22, BLANCO, 290, 370
        );
    }

    // PANEL DEL TABLERO

    dibujarRectangulo(ventana, 60, 390, 460, 450, PANEL);

    float espacio = BOARD_SIZE / tamano;

    // CAJAS

    for (int f = 0; f < tamano; f++) {
        for (int c = 0; c < tamano; c++) {

            if (cajas[f][c] != -1) {

                sf::Color color = cajas[f][c] == 0
                    ? sf::Color(48, 190, 245, 65)
                    : sf::Color(239, 111, 143, 65);

                sf::RectangleShape caja({
                    espacio - 8, espacio - 8
                });

                caja.setPosition({
                    BOARD_X + c * espacio + 4,
                    BOARD_Y + f * espacio + 4
                });

                caja.setFillColor(color);

                ventana.draw(caja);
            }
        }
    }

    // LINEAS HORIZONTALES

    for (int f = 0; f <= tamano; f++) {
        for (int c = 0; c < tamano; c++) {

            sf::RectangleShape linea({espacio, 12});

            linea.setPosition({
                BOARD_X + c * espacio,
                BOARD_Y + f * espacio - 6
            });

            if (horizontales[f][c] == 0) {
                linea.setFillColor(AZUL);
            }
            else if (horizontales[f][c] == 1) {
                linea.setFillColor(ROSADO);
            }
            else {
                linea.setFillColor(GRIS);
            }

            ventana.draw(linea);
        }
    }

    // LINEAS VERTICALES

    for (int f = 0; f < tamano; f++) {
        for (int c = 0; c <= tamano; c++) {

            sf::RectangleShape linea({12, espacio});

            linea.setPosition({
                BOARD_X + c * espacio - 6,
                BOARD_Y + f * espacio
            });

            if (verticales[f][c] == 0) {
                linea.setFillColor(AZUL);
            }
            else if (verticales[f][c] == 1) {
                linea.setFillColor(ROSADO);
            }
            else {
                linea.setFillColor(GRIS);
            }

            ventana.draw(linea);
        }
    }

    // PUNTOS

    for (int f = 0; f <= tamano; f++) {
        for (int c = 0; c <= tamano; c++) {

            sf::RectangleShape punto({18, 18});

            punto.setOrigin({9, 9});

            punto.setPosition({
                BOARD_X + c * espacio,
                BOARD_Y + f * espacio
            });

            punto.setFillColor(BLANCO);

            ventana.draw(punto);
        }
    }

    // SELECCION DEL TABLERO

    dibujarTexto(
        ventana, fuente, "Tablero:",
        16, sf::Color(170, 185, 205),
        100, 890
    );

    int posiciones[] = {140, 210, 280};

    for (int i = 0; i < 3; i++) {

        int valor = i + 3;

        sf::Color color = tamano == valor
            ? sf::Color(38, 105, 235)
            : PANEL;

        dibujarRectangulo(
            ventana, posiciones[i], 870, 55, 42, color
        );

        dibujarTexto(
            ventana, fuente,
            to_string(valor) + "x" + to_string(valor),
            14, BLANCO,
            posiciones[i] + 27, 891
        );
    }

    // REINICIAR

    dibujarRectangulo(
        ventana, 350, 870, 168, 42, PANEL
    );

    dibujarTexto(
        ventana, fuente, "Reiniciar partida",
        14, BLANCO, 434, 891
    );

    // PIE DE PAGINA

    dibujarTexto(
        ventana, fuente,
        "Equipo: D. Zamora - J. Valencia - F. Utrera",
        13, sf::Color(150, 170, 195),
        290, 945
    );

    ventana.display();
}

// ==========================================
// PROGRAMA PRINCIPAL
// ==========================================

int main() {

    sf::RenderWindow ventana(
        sf::VideoMode({ANCHO, ALTO}),
        "Dots and Boxes - Proyecto Final UTP"
    );

    ventana.setFramerateLimit(60);

    sf::Font fuente;

    if (!fuente.openFromFile("C:/Windows/Fonts/arial.ttf")) {
        cout << "Error al cargar Arial." << endl;
        return 1;
    }

    // CONECTAR CON JAVA
    conectarJava();

    if (conectado) {
        iniciarPartida();
    } else {
        cout << "El juego se abrira sin conexion." << endl;
    }

    while (ventana.isOpen()) {

        while (const auto evento = ventana.pollEvent()) {

            if (evento->is<sf::Event::Closed>()) {
                ventana.close();
            }

            // ESCRIBIR NOMBRES

            if (const auto* texto =
                evento->getIf<sf::Event::TextEntered>()) {

                if (campoActivo != -1) {

                    if (texto->unicode == 8) {

                        if (!nombres[campoActivo].empty()) {
                            nombres[campoActivo].pop_back();
                        }
                    }
                    else if (
                        texto->unicode >= 32 &&
                        texto->unicode <= 126 &&
                        nombres[campoActivo].size() < 15
                    ) {

                        nombres[campoActivo] +=
                            static_cast<char>(texto->unicode);
                    }
                }
            }

            // TECLADO

            if (const auto* tecla =
                evento->getIf<sf::Event::KeyPressed>()) {

                if (tecla->code == sf::Keyboard::Key::Enter) {
                    campoActivo = -1;
                }
            }

            // CLIC DEL MOUSE

            if (const auto* clic =
                evento->getIf<sf::Event::MouseButtonPressed>()) {

                if (clic->button == sf::Mouse::Button::Left) {

                    sf::Vector2f mouse =
                        ventana.mapPixelToCoords(clic->position);

                    // NOMBRE JUGADOR 1

                    if (dentro(mouse, 115, 183, 120, 30)) {
                        campoActivo = 0;
                        continue;
                    }

                    // NOMBRE JUGADOR 2

                    if (dentro(mouse, 290, 183, 120, 30)) {
                        campoActivo = 1;
                        continue;
                    }

                    // APLICAR NOMBRES

                    if (dentro(mouse, 430, 181, 80, 36)) {
                        campoActivo = -1;
                        iniciarPartida();
                        continue;
                    }

                    campoActivo = -1;

                    // CAMBIAR TABLERO

                    if (dentro(mouse, 140, 870, 55, 42)) {
                        tamano = 3;
                        iniciarPartida();
                        continue;
                    }

                    if (dentro(mouse, 210, 870, 55, 42)) {
                        tamano = 4;
                        iniciarPartida();
                        continue;
                    }

                    if (dentro(mouse, 280, 870, 55, 42)) {
                        tamano = 5;
                        iniciarPartida();
                        continue;
                    }

                    // REINICIAR

                    if (dentro(mouse, 350, 870, 168, 42)) {
                        iniciarPartida();
                        continue;
                    }

                    if (terminado || !conectado) {
                        continue;
                    }

                    float espacio = BOARD_SIZE / tamano;
                    bool jugada = false;

                    // LINEAS HORIZONTALES

                    for (int f = 0; f <= tamano; f++) {
                        for (int c = 0; c < tamano; c++) {

                            float cx = BOARD_X + c * espacio
                                     + espacio / 2;

                            float cy = BOARD_Y + f * espacio;

                            if (
                                abs(mouse.x - cx) < espacio / 2 &&
                                abs(mouse.y - cy) < 20
                            ) {

                                if (horizontales[f][c] == -1) {
                                    enviarJugada('H', f, c);
                                    jugada = true;
                                }

                                break;
                            }
                        }

                        if (jugada) {
                            break;
                        }
                    }

                    if (jugada) {
                        continue;
                    }

                    // LINEAS VERTICALES

                    for (int f = 0; f < tamano; f++) {
                        for (int c = 0; c <= tamano; c++) {

                            float cx = BOARD_X + c * espacio;

                            float cy = BOARD_Y + f * espacio
                                     + espacio / 2;

                            if (
                                abs(mouse.x - cx) < 20 &&
                                abs(mouse.y - cy) < espacio / 2
                            ) {

                                if (verticales[f][c] == -1) {
                                    enviarJugada('V', f, c);
                                    jugada = true;
                                }

                                break;
                            }
                        }

                        if (jugada) {
                            break;
                        }
                    }
                }
            }
        }

        dibujarJuego(ventana, fuente);
    }

    // CERRAR CONEXION

    if (conectado) {
        closesocket(conexion);
        WSACleanup();
    }

    return 0;
}
