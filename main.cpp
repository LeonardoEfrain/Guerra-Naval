#include <windows.h>
#include <sstream>
#include <string>
#include <cstdlib>
#include <ctime>

// ============================================================================
// UTILIDADES GRAL's Y ESTADOS BASE

static std::string aTexto(long long n) {
    std::ostringstream oss;
    oss << n;
    return oss.str();
}

enum EstadoCelda {
    CELDA_AGUA    = 0,
    CELDA_BARCO   = 1,
    CELDA_FALLO   = 2,
    CELDA_IMPACTO = 3,
    CELDA_HUNDIDO = 4
};

// ====================================================================
// 1. ESTRUCTURA BASE: Matriz (recorridos iterativos y coordenadas 1-based)

class Matriz {
public:
    static const int MAX_DIM    = 30;
    static const int MAX_CELDAS = MAX_DIM * MAX_DIM;

private:
    int m[MAX_DIM][MAX_DIM];
    int filas;
    int columnas;

public:
    Matriz(int f = 10, int c = 10) {
        filas    = (f > 0 && f <= MAX_DIM) ? f : 10;
        columnas = (c > 0 && c <= MAX_DIM) ? c : 10;
        inicializar(0);
    }

    int getFilas() const    { return filas; }
    int getColumnas() const { return columnas; }

    bool coordenadaValida(int f, int c) const {
        return f >= 1 && f <= filas && c >= 1 && c <= columnas;
    }

    int obtenerCelda(int f, int c) const {
        if (!coordenadaValida(f, c)) {
            return -1;
        }
        return m[f - 1][c - 1];
    }

    bool asignarCelda(int f, int c, int v) {
        if (!coordenadaValida(f, c)) {
            return false;
        }
        m[f - 1][c - 1] = v;
        return true;
    }

    void inicializar(int valor) {
        for (int i = 0; i < filas; i++) {
            for (int j = 0; j < columnas; j++) {
                m[i][j] = valor;
            }
        }
    }
};

// =====================================================
// 2. DOMINIO: Barco, Tablero, Jugador y JuegoGuerraNaval

class Barco {
private:
    std::string nombre;
    int  longitud;
    int  impactos;
    int  filaInicio;
    int  colInicio;
    char orientacion;
    bool colocado;
    bool hundido;

public:
    Barco()
        : nombre(""),
          longitud(0),
          impactos(0),
          filaInicio(0),
          colInicio(0),
          orientacion('H'),
          colocado(false),
          hundido(false) {}

    void reiniciar(const std::string &nom, int len) {
        nombre      = nom;
        longitud    = len;
        impactos    = 0;
        filaInicio  = 0;
        colInicio   = 0;
        orientacion = 'H';
        colocado    = false;
        hundido     = false;
    }

    void colocar(int f, int c, char ori) {
        filaInicio  = f;
        colInicio   = c;
        orientacion = (ori == 'V' || ori == 'v') ? 'V' : 'H';
        colocado    = true;
        impactos    = 0;
        hundido     = false;
    }

    void quitar() {
        colocado   = false;
        impactos   = 0;
        hundido    = false;
        filaInicio = 0;
        colInicio  = 0;
    }

    bool contieneCelda(int f, int c) const {
        if (!colocado) {
            return false;
        }
        if (orientacion == 'H') {
            return f == filaInicio && c >= colInicio && c < colInicio + longitud;
        }
        return c == colInicio && f >= filaInicio && f < filaInicio + longitud;
    }

    bool registrarImpacto() {
        if (!colocado || hundido) {
            return false;
        }
        impactos++;
        if (impactos >= longitud) {
            impactos = longitud;
            hundido  = true;
            return true;
        }
        return false;
    }

    std::string getNombre() const       { return nombre; }
    int         getLongitud() const     { return longitud; }
    int         getImpactos() const     { return impactos; }
    int         getVidaRestante() const { return longitud - impactos; }
    int         getFilaInicio() const   { return filaInicio; }
    int         getColInicio() const    { return colInicio; }
    char        getOrientacion() const  { return orientacion; }
    bool        estaColocado() const    { return colocado; }
    bool        estaHundido() const     { return hundido; }
};

class Tablero {
public:
    static const int DIM          = 10;
    static const int TOTAL_BARCOS = 5;

private:
    Matriz cuadricula;
    Barco  flota[TOTAL_BARCOS];
    int    pilaColocados[TOTAL_BARCOS]; // historial LIFO pa deshacer ubicaciones
    int    topePila;

    void inicializarFlota() {
        flota[0].reiniciar("Portaaviones", 5);
        flota[1].reiniciar("Acorazado",    4);
        flota[2].reiniciar("Crucero",      3);
        flota[3].reiniciar("Submarino",    3);
        flota[4].reiniciar("Destructor",   2);
    }

    void registrarEnPila(int idx) {
        for (int i = 0; i < topePila; i++) {
            if (pilaColocados[i] == idx) {
                for (int j = i; j < topePila - 1; j++) {
                    pilaColocados[j] = pilaColocados[j + 1];
                }
                pilaColocados[topePila - 1] = idx;
                return;
            }
        }
        if (topePila < TOTAL_BARCOS) {
            pilaColocados[topePila++] = idx;
        }
    }

    void quitarBarco(int idx) {
        if (idx < 0 || idx >= TOTAL_BARCOS || !flota[idx].estaColocado()) {
            return;
        }
        int  f0  = flota[idx].getFilaInicio();
        int  c0  = flota[idx].getColInicio();
        int  len = flota[idx].getLongitud();
        char ori = flota[idx].getOrientacion();

        for (int k = 0; k < len; k++) {
            int f = (ori == 'H') ? f0 : (f0 + k);
            int c = (ori == 'H') ? (c0 + k) : c0;
            cuadricula.asignarCelda(f, c, CELDA_AGUA);
        }
        flota[idx].quitar();
    }

    void marcarBarcoHundido(const Barco &b) {
        int  f0  = b.getFilaInicio();
        int  c0  = b.getColInicio();
        int  len = b.getLongitud();
        char ori = b.getOrientacion();

        for (int k = 0; k < len; k++) {
            int f = (ori == 'H') ? f0 : (f0 + k);
            int c = (ori == 'H') ? (c0 + k) : c0;
            cuadricula.asignarCelda(f, c, CELDA_HUNDIDO);
        }
    }

public:
    Tablero() : cuadricula(DIM, DIM), topePila(0) {
        for (int i = 0; i < TOTAL_BARCOS; i++) {
            pilaColocados[i] = -1;
        }
        inicializarFlota();
    }

    void reiniciar() {
        cuadricula.inicializar(CELDA_AGUA);
        topePila = 0;
        for (int i = 0; i < TOTAL_BARCOS; i++) {
            pilaColocados[i] = -1;
        }
        inicializarFlota();
    }

    // Validaciones y colocación de flota

    bool validarCoordenada(int f, int c) const {
        return cuadricula.coordenadaValida(f, c);
    }

    static bool esOrientacionValida(char o) {
        return o == 'H' || o == 'h' || o == 'V' || o == 'v';
    }

    static char normalizarOrientacion(char o) {
        return (o == 'V' || o == 'v') ? 'V' : 'H';
    }

    bool puedeColocarBarco(int idx, int f0, int c0, char orientacion) const {
        if (idx < 0 || idx >= TOTAL_BARCOS || !esOrientacionValida(orientacion)) {
            return false;
        }

        int  len = flota[idx].getLongitud();
        char ori = normalizarOrientacion(orientacion);

        for (int k = 0; k < len; k++) {
            int f = (ori == 'H') ? f0 : (f0 + k);
            int c = (ori == 'H') ? (c0 + k) : c0;

            if (!validarCoordenada(f, c)) {
                return false;
            }
            int val = cuadricula.obtenerCelda(f, c);
            if (val != CELDA_AGUA && !flota[idx].contieneCelda(f, c)) {
                return false;
            }
        }
        return true;
    }

    bool colocarBarco(int idx, int f0, int c0, char orientacion, std::string &err) {
        if (idx < 0 || idx >= TOTAL_BARCOS) {
            err = "Indice de barco invalido.";
            return false;
        }
        if (!esOrientacionValida(orientacion)) {
            err = "Orientacion invalida. Solo se permite H, h, V o v.";
            return false;
        }
        if (!validarCoordenada(f0, c0)) {
            err = "Coordenada fuera de rango (1-" + aTexto(getDimension()) + ").";
            return false;
        }

        int  dim = getDimension();
        char ori = normalizarOrientacion(orientacion);
        int  len = flota[idx].getLongitud();
        if ((ori == 'H' && c0 + len - 1 > dim) || (ori == 'V' && f0 + len - 1 > dim)) {
            err = "El barco excede los limites del tablero.";
            return false;
        }
        if (!puedeColocarBarco(idx, f0, c0, ori)) {
            err = "La posicion se superpone con otro barco.";
            return false;
        }

        if (flota[idx].estaColocado()) {
            quitarBarco(idx);
        }

        flota[idx].colocar(f0, c0, ori);
        for (int k = 0; k < len; k++) {
            int f = (ori == 'H') ? f0 : (f0 + k);
            int c = (ori == 'H') ? (c0 + k) : c0;
            cuadricula.asignarCelda(f, c, CELDA_BARCO);
        }

        registrarEnPila(idx);
        err = "";
        return true;
    }

    bool deshacerUltimoBarco(std::string &nombreQuitado) {
        if (topePila <= 0) {
            nombreQuitado = "";
            return false;
        }
        int idx = pilaColocados[--topePila];
        nombreQuitado = flota[idx].getNombre();
        quitarBarco(idx);
        return true;
    }

    bool colocarFlotaAleatoria() {
        const int MAX_INTENTOS_GLOBALES = 20;
        const int MAX_INTENTOS_BARCO    = 500;
        int dim = getDimension();

        for (int intentoGlobal = 0; intentoGlobal < MAX_INTENTOS_GLOBALES; intentoGlobal++) {
            reiniciar();
            bool todosOk = true;

            for (int i = 0; i < TOTAL_BARCOS; i++) {
                bool ok = false;
                for (int t = 0; !ok && t < MAX_INTENTOS_BARCO; t++) {
                    int  f   = (std::rand() % dim) + 1;
                    int  c   = (std::rand() % dim) + 1;
                    char ori = (std::rand() % 2 == 0) ? 'H' : 'V';
                    std::string err;
                    ok = colocarBarco(i, f, c, ori, err);
                }
                if (!ok) {
                    todosOk = false;
                    break;
                }
            }

            if (todosOk) {
                return true;
            }
        }

        reiniciar();
        return false;
    }

    bool todosBarcosColocados() const {
        for (int i = 0; i < TOTAL_BARCOS; i++) {
            if (!flota[i].estaColocado()) {
                return false;
            }
        }
        return true;
    }

    bool algunBarcoColocado() const {
        return topePila > 0;
    }

    // Combate y ordenamiento de flota

    bool recibirDisparo(int f, int c, std::string &msg, bool &imp, bool &hund) {
        imp  = false;
        hund = false;

        if (!validarCoordenada(f, c)) {
            msg = "Coordenada fuera de rango (1-" + aTexto(getDimension()) + ").";
            return false;
        }

        // Validación O(1) directa sobre la matriz pa evitar disparos repetidos
        int celdaActual = cuadricula.obtenerCelda(f, c);
        if (celdaActual != CELDA_AGUA && celdaActual != CELDA_BARCO) {
            msg = "Ya se disparo a (" + aTexto(f) + ", " + aTexto(c) + ").";
            return false;
        }

        if (celdaActual == CELDA_BARCO) {
            imp = true;
            cuadricula.asignarCelda(f, c, CELDA_IMPACTO);

            for (int i = 0; i < TOTAL_BARCOS; i++) {
                if (flota[i].contieneCelda(f, c)) {
                    if (flota[i].registrarImpacto()) {
                        hund = true;
                        marcarBarcoHundido(flota[i]);
                        msg = "Hundido " + flota[i].getNombre() + " en (" + aTexto(f) + ", " + aTexto(c) + ")!";
                    } else {
                        msg = "Impacto en (" + aTexto(f) + ", " + aTexto(c) + ").";
                    }
                    break;
                }
            }
        } else {
            cuadricula.asignarCelda(f, c, CELDA_FALLO);
            msg = "Agua en (" + aTexto(f) + ", " + aTexto(c) + ").";
        }
        return true;
    }

    // Insertion Sort: ordena índices por vida restante  de forma descendente
    void obtenerIndicesOrdenados(int indices[], bool ordenarPorVida) const {
        for (int i = 0; i < TOTAL_BARCOS; i++) {
            indices[i] = i;
        }
        if (!ordenarPorVida) {
            return;
        }

        for (int i = 1; i < TOTAL_BARCOS; i++) {
            int clave     = indices[i];
            int vidaClave = flota[clave].getVidaRestante();
            int j         = i - 1;

            while (j >= 0 && flota[indices[j]].getVidaRestante() < vidaClave) {
                indices[j + 1] = indices[j];
                j--;
            }
            indices[j + 1] = clave;
        }
    }

    // Vistas y estado general del tablero

    int obtenerCeldaPropia(int f, int c) const {
        return cuadricula.obtenerCelda(f, c);
    }

    // Oculta los barcos intactos cuando el tablero se muestra como radar enemigo
    int obtenerCeldaPublica(int f, int c) const {
        int val = cuadricula.obtenerCelda(f, c);
        return (val == CELDA_BARCO) ? CELDA_AGUA : val;
    }

    int contarBarcosActivos() const {
        int vivos = 0;
        for (int i = 0; i < TOTAL_BARCOS; i++) {
            if (flota[i].estaColocado() && !flota[i].estaHundido()) {
                vivos++;
            }
        }
        return vivos;
    }

    bool estaDerrotado() const {
        return contarBarcosActivos() == 0;
    }

    const Barco& getBarco(int idx) const {
        static const Barco barcoInvalido;
        if (idx < 0 || idx >= TOTAL_BARCOS) {
            return barcoInvalido;
        }
        return flota[idx];
    }

    int getDimension() const   { return cuadricula.getFilas(); }
    int getTotalBarcos() const { return TOTAL_BARCOS; }
};

class Jugador {
private:
    static const int PUNTOS_IMPACTO   = 100;
    static const int BONO_RACHA       = 25;
    static const int BONO_HUNDIMIENTO = 250;

    Tablero tablero;
    int     disparosTotales;
    int     aciertos;
    int     rachaActual;
    int     puntaje;

    // estrategia de tiro de la compu

    bool seguirLineaImpactosRec(const Tablero &obj, int f, int c, int df, int dc, int &fOut, int &cOut) const {
        if (!obj.validarCoordenada(f, c)) {
            return false;
        }

        int estado = obj.obtenerCeldaPublica(f, c);
        if (estado == CELDA_AGUA) {
            fOut = f;
            cOut = c;
            return true;
        }
        if (estado == CELDA_IMPACTO) {
            return seguirLineaImpactosRec(obj, f + df, c + dc, df, dc, fOut, cOut);
        }
        return false;
    }

    bool buscarObjetivoEnLinea(const Tablero &obj, int &fOut, int &cOut) const {
        int dim = obj.getDimension();
        const int df[4] = {-1, 1,  0, 0};
        const int dc[4] = { 0, 0, -1, 1};

        // 1. Modo objetivo en linea: si hay +2 impactos alineados, que remate por ambos extremos
        for (int f = 1; f <= dim; f++) {
            for (int c = 1; c <= dim; c++) {
                if (obj.obtenerCeldaPublica(f, c) != CELDA_IMPACTO) {
                    continue;
                }
                for (int d = 0; d < 4; d++) {
                    int nf = f + df[d];
                    int nc = c + dc[d];
                    if (obj.validarCoordenada(nf, nc) && obj.obtenerCeldaPublica(nf, nc) == CELDA_IMPACTO) {
                        if (seguirLineaImpactosRec(obj, nf, nc, df[d], dc[d], fOut, cOut)) {
                            return true;
                        }
                        if (seguirLineaImpactosRec(obj, f, c, -df[d], -dc[d], fOut, cOut)) {
                            return true;
                        }
                    }
                }
            }
        }

        // 2. Impacto aislado: probar un vecino ortogonal sin explorar
        for (int f = 1; f <= dim; f++) {
            for (int c = 1; c <= dim; c++) {
                if (obj.obtenerCeldaPublica(f, c) != CELDA_IMPACTO) {
                    continue;
                }
                for (int d = 0; d < 4; d++) {
                    int nf = f + df[d];
                    int nc = c + dc[d];
                    if (obj.validarCoordenada(nf, nc) && obj.obtenerCeldaPublica(nf, nc) == CELDA_AGUA) {
                        fOut = nf;
                        cOut = nc;
                        return true;
                    }
                }
            }
        }
        return false;
    }

public:
    Jugador()
        : disparosTotales(0),
          aciertos(0),
          rachaActual(0),
          puntaje(0) {}

    void reiniciar() {
        tablero.reiniciar();
        disparosTotales = 0;
        aciertos        = 0;
        rachaActual     = 0;
        puntaje         = 0;
    }

    // Reglas de puntuacion y estadisticas

    void registrarResultadoAtaque(bool imp, bool hund) {
        disparosTotales++;
        if (imp) {
            aciertos++;
            rachaActual++;
            puntaje += PUNTOS_IMPACTO + (rachaActual - 1) * BONO_RACHA;
            if (hund) {
                puntaje += BONO_HUNDIMIENTO;
            }
        } else {
            rachaActual = 0;
        }
    }

    bool elegirDisparoComputadora(const Tablero &op, int &fOut, int &cOut) const {
        if (buscarObjetivoEnLinea(op, fOut, cOut)) {
            return true;
        }

        // busqueda por paridad pa optimizar la exploracion
        int dim = op.getDimension();
        int candF[Matriz::MAX_CELDAS];
        int candC[Matriz::MAX_CELDAS];
        int nCand = 0;

        for (int f = 1; f <= dim; f++) {
            for (int c = 1; c <= dim; c++) {
                if (op.obtenerCeldaPublica(f, c) == CELDA_AGUA && ((f + c) % 2 == 0)) {
                    if (nCand < Matriz::MAX_CELDAS) {
                        candF[nCand] = f;
                        candC[nCand] = c;
                        nCand++;
                    }
                }
            }
        }

        // en caso de que no quedan casillas pares disponibles, considerar cualquier agua libre
        if (nCand == 0) {
            for (int f = 1; f <= dim; f++) {
                for (int c = 1; c <= dim; c++) {
                    if (op.obtenerCeldaPublica(f, c) == CELDA_AGUA) {
                        if (nCand < Matriz::MAX_CELDAS) {
                            candF[nCand] = f;
                            candC[nCand] = c;
                            nCand++;
                        }
                    }
                }
            }
        }

        if (nCand == 0) {
            return false;
        }

        int idx = std::rand() % nCand;
        fOut = candF[idx];
        cOut = candC[idx];
        return true;
    }

    Tablero&       getTablero()               { return tablero; }
    const Tablero& getTableroConst() const    { return tablero; }
    int            getDisparosTotales() const { return disparosTotales; }
    int            getAciertos() const        { return aciertos; }
    int            getPuntaje() const         { return puntaje; }

    int getPrecisionPct() const {
        if (disparosTotales == 0) {
            return 0;
        }
        return (aciertos * 100) / disparosTotales;
    }
};

enum FaseJuego {
    FASE_COLOCACION = 0,
    FASE_EN_CURSO   = 1,
    FASE_FINALIZADO = 2
};

enum TurnoActual {
    TURNO_OPERADOR    = 0,
    TURNO_COMPUTADORA = 1
};

class JuegoGuerraNaval {
private:
    Jugador     operador;
    Jugador     computadora;
    FaseJuego   fase;
    TurnoActual turno;
    std::string ganador;
    std::string ultimoMensaje;
    int         numeroTurno;

    void verificarFinDePartida() {
        if (computadora.getTableroConst().estaDerrotado()) {
            fase          = FASE_FINALIZADO;
            ganador       = "Operador";
            ultimoMensaje = "VICTORIA DEL OPERADOR! Flota enemiga hundida.";
        } else if (operador.getTableroConst().estaDerrotado()) {
            fase          = FASE_FINALIZADO;
            ganador       = "Computadora";
            ultimoMensaje = "VICTORIA DE LA COMPUTADORA. Tu flota fue hundida.";
        }
    }

public:
    JuegoGuerraNaval()
        : fase(FASE_COLOCACION),
          turno(TURNO_OPERADOR),
          ganador(""),
          ultimoMensaje("Inicializando partida..."),
          numeroTurno(0) {}

    void nuevaPartida() {
        operador.reiniciar();
        computadora.reiniciar();

        if (!computadora.getTablero().colocarFlotaAleatoria()) {
            ultimoMensaje = "Error: los barcos actuales no caben en el tablero.";
        } else {
            ultimoMensaje = "Nueva partida. Selecciona un barco y haz clic en Tu Flota o usa las casillas.";
        }

        fase        = FASE_COLOCACION;
        turno       = TURNO_OPERADOR;
        ganador     = "";
        numeroTurno = 0;
    }

    // Acciones de la fase de colocacion

    bool colocarBarcoOperador(int idx, int f, int c, char ori, std::string &msg) {
        if (fase != FASE_COLOCACION) {
            msg = "Solo puedes ubicar barcos durante la colocacion.";
            ultimoMensaje = msg;
            return false;
        }
        if (!operador.getTablero().colocarBarco(idx, f, c, ori, msg)) {
            ultimoMensaje = msg;
            return false;
        }
        ultimoMensaje = "Barco " + operador.getTablero().getBarco(idx).getNombre() +
                        " ubicado en (" + aTexto(f) + ", " + aTexto(c) + ").";
        msg = ultimoMensaje;
        return true;
    }

    bool deshacerUltimoBarcoOperador(std::string &msg) {
        if (fase != FASE_COLOCACION) {
            msg = "Solo puedes deshacer barcos durante la colocacion.";
            ultimoMensaje = msg;
            return false;
        }
        std::string nom;
        if (!operador.getTablero().deshacerUltimoBarco(nom)) {
            msg = "No hay barcos ubicados para deshacer.";
            ultimoMensaje = msg;
            return false;
        }
        ultimoMensaje = "Barco " + nom + " retirado del tablero.";
        msg = ultimoMensaje;
        return true;
    }

    void limpiarFlotaOperador() {
        if (fase != FASE_COLOCACION) {
            return;
        }
        operador.getTablero().reiniciar();
        ultimoMensaje = "Ubicaciones revertidas. Coloca tus barcos nuevamente.";
    }

    void colocarFlotaAleatoriaOperador() {
        if (fase != FASE_COLOCACION) {
            return;
        }
        if (operador.getTablero().colocarFlotaAleatoria()) {
            ultimoMensaje = "Flota desplegada aleatoriamente.";
        } else {
            ultimoMensaje = "No se pudo acomodar toda la flota en este tablero.";
        }
    }

    // Acciones de la fase de batalla

    bool iniciarBatalla(std::string &msg) {
        if (fase != FASE_COLOCACION) {
            msg = "La batalla ya fue iniciada.";
            ultimoMensaje = msg;
            return false;
        }
        if (!operador.getTablero().todosBarcosColocados()) {
            msg = "Debes ubicar todos los barcos antes de iniciar la batalla.";
            ultimoMensaje = msg;
            return false;
        }
        if (!computadora.getTablero().todosBarcosColocados()) {
            if (!computadora.getTablero().colocarFlotaAleatoria()) {
                msg = "Error: la flota enemiga no cabe en el tablero actual.";
                ultimoMensaje = msg;
                return false;
            }
        }

        fase          = FASE_EN_CURSO;
        turno         = TURNO_OPERADOR;
        numeroTurno   = 1;
        ultimoMensaje = "Batalla iniciada! Tu turno: dispara en el tablero enemigo.";
        msg           = ultimoMensaje;
        return true;
    }

    bool dispararOperador(int f, int c, std::string &msg) {
        if (fase != FASE_EN_CURSO || turno != TURNO_OPERADOR) {
            msg = "No corresponde tu turno.";
            ultimoMensaje = msg;
            return false;
        }

        bool imp  = false;
        bool hund = false;
        if (!computadora.getTablero().recibirDisparo(f, c, msg, imp, hund)) {
            ultimoMensaje = msg;
            return false;
        }

        operador.registrarResultadoAtaque(imp, hund);
        ultimoMensaje = "Operador -> " + msg;
        verificarFinDePartida();
        if (fase == FASE_EN_CURSO) {
            turno = TURNO_COMPUTADORA;
        }
        return true;
    }

    bool turnoComputadora() {
        if (fase != FASE_EN_CURSO || turno != TURNO_COMPUTADORA) {
            return false;
        }

        int  f    = 1;
        int  c    = 1;
        bool imp  = false;
        bool hund = false;
        std::string msg;

        if (!computadora.elegirDisparoComputadora(operador.getTableroConst(), f, c) ||
            !operador.getTablero().recibirDisparo(f, c, msg, imp, hund)) {
            verificarFinDePartida();
            if (fase == FASE_EN_CURSO) {
                turno         = TURNO_OPERADOR;
                ultimoMensaje = "Turno devuelto al Operador.";
            }
            return false;
        }

        computadora.registrarResultadoAtaque(imp, hund);
        ultimoMensaje = "Computadora (" + aTexto(f) + ", " + aTexto(c) + ") -> " + msg;
        verificarFinDePartida();
        if (fase == FASE_EN_CURSO) {
            turno = TURNO_OPERADOR;
            numeroTurno++;
        }
        return true;
    }

    void setMensajeExterno(const std::string &m) { ultimoMensaje = m; }

    FaseJuego      getFase() const          { return fase; }
    TurnoActual    getTurno() const         { return turno; }
    std::string    getGanador() const       { return ganador; }
    std::string    getUltimoMensaje() const { return ultimoMensaje; }
    int            getNumeroTurno() const   { return numeroTurno; }
    const Jugador& getOperador() const      { return operador; }
    const Jugador& getComputadora() const   { return computadora; }
};

// ==========================
// 3. INTERFAZ GRÁFICA WIN32

#define IDC_BTN_NUEVA    101
#define IDC_BTN_ORI      102
#define IDC_BTN_RANDOM   103
#define IDC_BTN_UNDO     104
#define IDC_BTN_CLEAR    105
#define IDC_BTN_START    106
#define IDC_BTN_UBICAR   107
#define IDC_BTN_DISPARAR 108
#define IDC_BTN_ORDEN    109

#define IDC_EDIT_FILA    201
#define IDC_EDIT_COL     202
#define IDC_EDIT_ORI     203

#define TIMER_CPU        1

static const int WIN_W   = 1010;
static const int WIN_H   = 625;
static const int LEFT_X  = 45;
static const int RIGHT_X = 435;
static const int GRID_Y  = 135;
static const int GRID_PX = 320;
static const int PANEL_X = 780;
static const int PANEL_R = 985;

struct EstadoUI {
    JuegoGuerraNaval juego;
    int  barcoActual;
    char oriActual;
    bool ordenarPorVida;
    int  ordenOp[Tablero::TOTAL_BARCOS];

    HWND btnNueva, btnOri, btnRandom, btnUndo, btnClear, btnStart;
    HWND btnUbicar, btnDisparar, btnOrden;
    HWND editFila, editCol, editOri;
    HFONT font;

    EstadoUI() : barcoActual(0), oriActual('H'), ordenarPorVida(false), font(NULL) {
        for (int i = 0; i < Tablero::TOTAL_BARCOS; i++) {
            ordenOp[i] = i;
        }
    }
};

static EstadoUI g_ui;

static int calcularPasoListaBarcos(int totalBarcos) {
    int pasoY = (totalBarcos > 0) ? (126 / totalBarcos) : 25;
    return (pasoY > 25) ? 25 : pasoY;
}

static void sincronizarIndiceSiguienteBarco() {
    const Tablero &t = g_ui.juego.getOperador().getTableroConst();
    int total = t.getTotalBarcos();

    for (int i = 0; i < total; i++) {
        if (!t.getBarco(i).estaColocado()) {
            g_ui.barcoActual = i;
            return;
        }
    }
}

static bool leerEnteroEdit(HWND hEdit, int &valorOut) {
    char buf[64];
    GetWindowTextA(hEdit, buf, sizeof(buf));

    char *p = buf;
    while (*p == ' ' || *p == '\t') {
        p++;
    }
    if (*p == '\0') {
        return false;
    }

    char *end = NULL;
    long val = std::strtol(p, &end, 10);
    while (*end == ' ' || *end == '\t') {
        end++;
    }
    if (*end != '\0') {
        return false;
    }

    valorOut = static_cast<int>(val);
    return true;
}

static char leerOrientacionEdit(HWND hEdit) {
    char buf[32];
    GetWindowTextA(hEdit, buf, sizeof(buf));

    std::string limpia;
    for (int i = 0; buf[i] != '\0'; i++) {
        if (buf[i] != ' ' && buf[i] != '\t') {
            limpia += buf[i];
        }
    }
    if (limpia.size() != 1) {
        return '?';
    }
    return limpia[0];
}

static void mostrarResumenFinal(HWND hwnd) {
    const Jugador &op  = g_ui.juego.getOperador();
    const Jugador &cpu = g_ui.juego.getComputadora();

    std::string fin = "Ganador: " + g_ui.juego.getGanador() +
                      "\n\nOperador:" +
                      "\n  Puntaje: " + aTexto(op.getPuntaje()) +
                      "\n  Aciertos: " + aTexto(op.getAciertos()) + "/" + aTexto(op.getDisparosTotales()) +
                      " (" + aTexto(op.getPrecisionPct()) + "%)" +
                      "\n\nComputadora:" +
                      "\n  Puntaje: " + aTexto(cpu.getPuntaje()) +
                      "\n  Aciertos: " + aTexto(cpu.getAciertos()) + "/" + aTexto(cpu.getDisparosTotales()) +
                      " (" + aTexto(cpu.getPrecisionPct()) + "%)";

    MessageBoxA(hwnd, fin.c_str(), "Fin de la Partida", MB_OK | MB_ICONINFORMATION);
}

static void actualizarControlesUI(HWND hwnd) {
    bool enColocacion = (g_ui.juego.getFase() == FASE_COLOCACION);
    bool turnoJugador = (g_ui.juego.getFase() == FASE_EN_CURSO && g_ui.juego.getTurno() == TURNO_OPERADOR);

    const Tablero &tOp = g_ui.juego.getOperador().getTableroConst();
    bool hayAlguno = tOp.algunBarcoColocado();
    bool todos     = tOp.todosBarcosColocados();

    tOp.obtenerIndicesOrdenados(g_ui.ordenOp, g_ui.ordenarPorVida);

    SetWindowTextA(g_ui.btnOri,   (g_ui.oriActual == 'H') ? "Modo: H" : "Modo: V");
    SetWindowTextA(g_ui.btnOrden, g_ui.ordenarPorVida ? "Orden: Vida" : "Orden: Base");

    EnableWindow(g_ui.btnOri,    enColocacion);
    EnableWindow(g_ui.btnRandom, enColocacion);
    EnableWindow(g_ui.btnUndo,   enColocacion && hayAlguno);
    EnableWindow(g_ui.btnClear,  enColocacion && hayAlguno);
    EnableWindow(g_ui.btnStart,  enColocacion && todos);
    EnableWindow(g_ui.btnUbicar, enColocacion);
    EnableWindow(g_ui.editOri,   enColocacion);

    EnableWindow(g_ui.btnDisparar, turnoJugador);
    EnableWindow(g_ui.editFila,    enColocacion || turnoJugador);
    EnableWindow(g_ui.editCol,     enColocacion || turnoJugador);

    InvalidateRect(hwnd, NULL, FALSE);
}

static void dibujarTablero(HDC hdc, const Tablero &t, int x0, int y0, bool ocultarBarcos, const char *titulo) {
    int dim  = t.getDimension();
    int cell = GRID_PX / dim;

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(230, 238, 248));
    RECT rTit = {x0, y0 - 42, x0 + dim * cell, y0 - 20};
    DrawTextA(hdc, titulo, -1, &rTit, DT_LEFT | DT_SINGLELINE);

    SetTextColor(hdc, RGB(155, 175, 200));
    for (int i = 1; i <= dim; i++) {
        std::string num = aTexto(i);

        RECT rc = {x0 + (i - 1) * cell, y0 - 20, x0 + i * cell, y0 - 2};
        DrawTextA(hdc, num.c_str(), -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        RECT rf = {x0 - 28, y0 + (i - 1) * cell, x0 - 4, y0 + i * cell};
        DrawTextA(hdc, num.c_str(), -1, &rf, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
    }

    HBRUSH brAgua    = CreateSolidBrush(RGB(18, 42, 72));
    HBRUSH brBarco   = CreateSolidBrush(RGB(56, 132, 210));
    HBRUSH brFallo   = CreateSolidBrush(RGB(75, 92, 114));
    HBRUSH brImpacto = CreateSolidBrush(RGB(220, 120, 35));
    HBRUSH brHundido = CreateSolidBrush(RGB(185, 42, 42));
    HBRUSH brBorde   = CreateSolidBrush(RGB(45, 76, 112));

    for (int f = 1; f <= dim; f++) {
        for (int c = 1; c <= dim; c++) {
            int val = ocultarBarcos ? t.obtenerCeldaPublica(f, c) : t.obtenerCeldaPropia(f, c);

            RECT rc = {x0 + (c - 1) * cell, y0 + (f - 1) * cell, x0 + c * cell, y0 + f * cell};
            HBRUSH br = brAgua;
            const char *simbolo = "";

            if (val == CELDA_BARCO)        { br = brBarco; }
            else if (val == CELDA_FALLO)   { br = brFallo;   simbolo = "o"; }
            else if (val == CELDA_IMPACTO) { br = brImpacto; simbolo = "X"; }
            else if (val == CELDA_HUNDIDO) { br = brHundido; simbolo = "#"; }

            FillRect(hdc, &rc, br);
            FrameRect(hdc, &rc, brBorde);

            if (simbolo[0] != '\0') {
                SetTextColor(hdc, RGB(248, 250, 252));
                DrawTextA(hdc, simbolo, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            }
        }
    }

    DeleteObject(brAgua);
    DeleteObject(brBarco);
    DeleteObject(brFallo);
    DeleteObject(brImpacto);
    DeleteObject(brHundido);
    DeleteObject(brBorde);
}

static void dibujarPantalla(HWND hwnd, HDC hdcReal) {
    RECT cli;
    GetClientRect(hwnd, &cli);
    int w = cli.right - cli.left;
    int h = cli.bottom - cli.top;

    HDC     hdc     = CreateCompatibleDC(hdcReal);
    HBITMAP bmp     = CreateCompatibleBitmap(hdcReal, w, h);
    HBITMAP oldBmp  = (HBITMAP)SelectObject(hdc, bmp);
    HFONT   oldFont = (HFONT)SelectObject(hdc, g_ui.font);

    HBRUSH brBg     = CreateSolidBrush(RGB(11, 21, 34));
    HBRUSH brCard   = CreateSolidBrush(RGB(19, 36, 58));
    HBRUSH brBanner = CreateSolidBrush(RGB(24, 48, 78));
    HBRUSH brSel    = CreateSolidBrush(RGB(36, 68, 108));
    HBRUSH brBorder = CreateSolidBrush(RGB(56, 84, 118));

    FillRect(hdc, &cli, brBg);
    SetBkMode(hdc, TRANSPARENT);

    const Tablero &tOp  = g_ui.juego.getOperador().getTableroConst();
    const Tablero &tCpu = g_ui.juego.getComputadora().getTableroConst();
    int totalBarcos = tOp.getTotalBarcos();

    SetTextColor(hdc, RGB(245, 190, 65));
    RECT rTitle = {45, 14, 800, 38};
    DrawTextA(hdc, "GUERRA NAVAL", -1, &rTitle, DT_LEFT | DT_SINGLELINE);

    std::string faseTxt;
    if (g_ui.juego.getFase() == FASE_COLOCACION) {
        faseTxt = "Fase: Ubicacion";
    } else if (g_ui.juego.getFase() == FASE_EN_CURSO) {
        faseTxt = (g_ui.juego.getTurno() == TURNO_OPERADOR) ? "Turno: Operador" : "Turno: Computadora";
    } else {
        faseTxt = "Finalizado - Ganador: " + g_ui.juego.getGanador();
    }

    std::string stats = faseTxt +
                        "  |  Turno #" + aTexto(g_ui.juego.getNumeroTurno()) +
                        "  |  Puntaje: " + aTexto(g_ui.juego.getOperador().getPuntaje()) +
                        "  |  Flota viva: " + aTexto(tOp.contarBarcosActivos()) + "/" + aTexto(totalBarcos) +
                        "  |  Enemigos: " + aTexto(tCpu.contarBarcosActivos()) + "/" + aTexto(totalBarcos);

    SetTextColor(hdc, RGB(210, 224, 240));
    RECT rStats = {45, 38, 825, 60};
    DrawTextA(hdc, stats.c_str(), -1, &rStats, DT_LEFT | DT_SINGLELINE);

    RECT rMsgBox = {45, 64, PANEL_R, 92};
    FillRect(hdc, &rMsgBox, brBanner);
    FrameRect(hdc, &rMsgBox, brBorder);

    SetTextColor(hdc, RGB(248, 250, 252));
    RECT rMsgTxt = {55, 68, PANEL_R - 10, 88};
    DrawTextA(hdc, g_ui.juego.getUltimoMensaje().c_str(), -1, &rMsgTxt, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    dibujarTablero(hdc, tOp, LEFT_X, GRID_Y, false, "TU FLOTA (Operador)");
    bool ocultarCpu = (g_ui.juego.getFase() != FASE_FINALIZADO);
    dibujarTablero(hdc, tCpu, RIGHT_X, GRID_Y, ocultarCpu, "FLOTA ENEMIGA (Computadora)");

    // Panel del op
    RECT rFleetOp = {PANEL_X, GRID_Y, PANEL_R, GRID_Y + 157};
    FillRect(hdc, &rFleetOp, brCard);
    FrameRect(hdc, &rFleetOp, brBorder);

    SetTextColor(hdc, RGB(245, 190, 65));
    RECT rFtOpTit = {PANEL_X + 10, GRID_Y + 6, PANEL_R - 8, GRID_Y + 24};
    DrawTextA(hdc, g_ui.ordenarPorVida ? "TU FLOTA (POR VIDA)" : "TU FLOTA", -1, &rFtOpTit, DT_LEFT | DT_SINGLELINE);

    int pasoY = calcularPasoListaBarcos(totalBarcos);
    for (int i = 0; i < totalBarcos; i++) {
        int idxReal    = g_ui.ordenOp[i];
        const Barco &b = tOp.getBarco(idxReal);
        RECT row = {PANEL_X + 8, GRID_Y + 27 + i * pasoY, PANEL_R - 8, GRID_Y + 27 + (i + 1) * pasoY - 2};

        if (g_ui.juego.getFase() == FASE_COLOCACION && idxReal == g_ui.barcoActual) {
            FillRect(hdc, &row, brSel);
        }
        FrameRect(hdc, &row, brBorder);

        std::string txt = b.getNombre() + " " + aTexto(b.getVidaRestante()) + "/" + aTexto(b.getLongitud()) + " ";
        if (b.estaHundido()) {
            txt += "HUNDIDO";
        } else if (b.estaColocado()) {
            txt += "(" + aTexto(b.getFilaInicio()) + "," + aTexto(b.getColInicio()) + ")" +
                   std::string(1, b.getOrientacion());
        } else {
            txt += "Pend.";
        }

        COLORREF colorTexto = RGB(220, 230, 240);
        if (b.estaHundido())       colorTexto = RGB(245, 110, 110);
        else if (b.estaColocado()) colorTexto = RGB(130, 230, 175);

        SetTextColor(hdc, colorTexto);
        RECT rt = {row.left + 6, row.top, row.right - 4, row.bottom};
        DrawTextA(hdc, txt.c_str(), -1, &rt, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    }

    // Panel de la compu
    int cpuY = GRID_Y + 163;
    RECT rFleetCpu = {PANEL_X, cpuY, PANEL_R, GRID_Y + GRID_PX};
    FillRect(hdc, &rFleetCpu, brCard);
    FrameRect(hdc, &rFleetCpu, brBorder);

    SetTextColor(hdc, RGB(245, 190, 65));
    RECT rFtCpuTit = {PANEL_X + 10, cpuY + 6, PANEL_R - 8, cpuY + 24};
    DrawTextA(hdc, "FLOTA ENEMIGA", -1, &rFtCpuTit, DT_LEFT | DT_SINGLELINE);

    for (int i = 0; i < totalBarcos; i++) {
        const Barco &b = tCpu.getBarco(i);
        RECT row = {PANEL_X + 8, cpuY + 27 + i * pasoY, PANEL_R - 8, cpuY + 27 + (i + 1) * pasoY - 2};
        FrameRect(hdc, &row, brBorder);

        std::string txt = b.getNombre() + " (" + aTexto(b.getLongitud()) + "): " +
                          (b.estaHundido() ? "HUNDIDO" : "ACTIVO");

        SetTextColor(hdc, b.estaHundido() ? RGB(245, 110, 110) : RGB(195, 215, 238));
        RECT rt = {row.left + 6, row.top, row.right - 4, row.bottom};
        DrawTextA(hdc, txt.c_str(), -1, &rt, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    }

    std::string rangoTxt = "(1-" + aTexto(tOp.getDimension()) + "):";
    std::string lblFila  = "Fil " + rangoTxt;
    std::string lblCol   = "Col " + rangoTxt;

    SetTextColor(hdc, RGB(210, 224, 240));
    RECT lF = {45,  526, 122, 548}; DrawTextA(hdc, lblFila.c_str(), -1, &lF, DT_LEFT | DT_SINGLELINE);
    RECT lC = {185, 526, 260, 548}; DrawTextA(hdc, lblCol.c_str(),  -1, &lC, DT_LEFT | DT_SINGLELINE);
    RECT lO = {322, 526, 422, 548}; DrawTextA(hdc, "Ori (H/h/V/v):",  -1, &lO, DT_LEFT | DT_SINGLELINE);

    SetTextColor(hdc, RGB(145, 165, 190));
    RECT lLey = {45, 566, PANEL_R, 588};
    DrawTextA(hdc, "Leyenda: Azul = Barco | Gris (o) = Agua | Naranja (X) = Impacto | Rojo (#) = Hundido",
              -1, &lLey, DT_LEFT | DT_SINGLELINE);

    BitBlt(hdcReal, 0, 0, w, h, hdc, 0, 0, SRCCOPY);

    SelectObject(hdc, oldFont);
    SelectObject(hdc, oldBmp);
    DeleteObject(bmp);
    DeleteDC(hdc);
    DeleteObject(brBg);
    DeleteObject(brCard);
    DeleteObject(brBanner);
    DeleteObject(brSel);
    DeleteObject(brBorder);
}

static void intentarDisparoFinal(HWND hwnd, int f, int c) {
    std::string msg;
    if (!g_ui.juego.dispararOperador(f, c, msg)) {
        actualizarControlesUI(hwnd);
        return;
    }

    actualizarControlesUI(hwnd);
    if (g_ui.juego.getFase() == FASE_FINALIZADO) {
        mostrarResumenFinal(hwnd);
    } else if (g_ui.juego.getTurno() == TURNO_COMPUTADORA) {
        SetTimer(hwnd, TIMER_CPU, 350, NULL);
    }
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            g_ui.font = CreateFontA(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                    ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                    CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

            g_ui.btnNueva    = CreateWindowExA(0, "BUTTON", "Nueva Partida", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                               845, 18, 140, 32, hwnd, (HMENU)(INT_PTR)IDC_BTN_NUEVA, NULL, NULL);
            g_ui.btnOri      = CreateWindowExA(0, "BUTTON", "Modo: H", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                               45, 475, 125, 32, hwnd, (HMENU)(INT_PTR)IDC_BTN_ORI, NULL, NULL);
            g_ui.btnRandom   = CreateWindowExA(0, "BUTTON", "Flota Aleatoria", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                               180, 475, 145, 32, hwnd, (HMENU)(INT_PTR)IDC_BTN_RANDOM, NULL, NULL);
            g_ui.btnUndo     = CreateWindowExA(0, "BUTTON", "Deshacer", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                               335, 475, 120, 32, hwnd, (HMENU)(INT_PTR)IDC_BTN_UNDO, NULL, NULL);
            g_ui.btnClear    = CreateWindowExA(0, "BUTTON", "Reiniciar", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                               465, 475, 120, 32, hwnd, (HMENU)(INT_PTR)IDC_BTN_CLEAR, NULL, NULL);
            g_ui.btnOrden    = CreateWindowExA(0, "BUTTON", "Orden: Base", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                               595, 475, 135, 32, hwnd, (HMENU)(INT_PTR)IDC_BTN_ORDEN, NULL, NULL);
            g_ui.btnStart    = CreateWindowExA(0, "BUTTON", "Iniciar Batalla", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                               740, 475, 245, 32, hwnd, (HMENU)(INT_PTR)IDC_BTN_START, NULL, NULL);

            g_ui.editFila    = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "1", WS_CHILD | WS_VISIBLE | ES_CENTER,
                                               125, 522, 48, 26, hwnd, (HMENU)(INT_PTR)IDC_EDIT_FILA, NULL, NULL);
            g_ui.editCol     = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "1", WS_CHILD | WS_VISIBLE | ES_CENTER,
                                               262, 522, 48, 26, hwnd, (HMENU)(INT_PTR)IDC_EDIT_COL, NULL, NULL);
            g_ui.editOri     = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "H", WS_CHILD | WS_VISIBLE | ES_CENTER,
                                               424, 522, 42, 26, hwnd, (HMENU)(INT_PTR)IDC_EDIT_ORI, NULL, NULL);

            g_ui.btnUbicar   = CreateWindowExA(0, "BUTTON", "Ubicar Barco", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                               480, 521, 130, 28, hwnd, (HMENU)(INT_PTR)IDC_BTN_UBICAR, NULL, NULL);
            g_ui.btnDisparar = CreateWindowExA(0, "BUTTON", "Disparar", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                               622, 521, 130, 28, hwnd, (HMENU)(INT_PTR)IDC_BTN_DISPARAR, NULL, NULL);

            HWND ctrls[] = {
                g_ui.btnNueva, g_ui.btnOri, g_ui.btnRandom, g_ui.btnUndo,
                g_ui.btnClear, g_ui.btnOrden, g_ui.btnStart, g_ui.btnUbicar,
                g_ui.btnDisparar, g_ui.editFila, g_ui.editCol, g_ui.editOri
            };
            int totalCtrls = sizeof(ctrls) / sizeof(ctrls[0]);
            for (int i = 0; i < totalCtrls; i++) {
                SendMessageA(ctrls[i], WM_SETFONT, (WPARAM)g_ui.font, TRUE);
            }

            g_ui.juego.nuevaPartida();
            actualizarControlesUI(hwnd);
            return 0;
        }

        case WM_ERASEBKGND:
            return 1;

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            dibujarPantalla(hwnd, hdc);
            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_LBUTTONDOWN: {
            int mx = (int)(short)LOWORD(lParam);
            int my = (int)(short)HIWORD(lParam);

            const Tablero &tOp = g_ui.juego.getOperador().getTableroConst();
            int dim         = tOp.getDimension();
            int cell        = GRID_PX / dim;
            int totalBarcos = tOp.getTotalBarcos();

            if (g_ui.juego.getFase() == FASE_COLOCACION) {
                if (mx >= LEFT_X && mx < LEFT_X + dim * cell &&
                    my >= GRID_Y && my < GRID_Y + dim * cell) {
                    int  c       = (mx - LEFT_X) / cell + 1;
                    int  f       = (my - GRID_Y) / cell + 1;
                    char oriCaja = leerOrientacionEdit(g_ui.editOri);
                    char oriUsar = g_ui.oriActual;

                    if (Tablero::esOrientacionValida(oriCaja)) {
                        g_ui.oriActual = Tablero::normalizarOrientacion(oriCaja);
                        oriUsar = oriCaja;
                    } else {
                        SetWindowTextA(g_ui.editOri, (g_ui.oriActual == 'H') ? "H" : "V");
                    }

                    std::string err;
                    if (g_ui.juego.colocarBarcoOperador(g_ui.barcoActual, f, c, oriUsar, err)) {
                        sincronizarIndiceSiguienteBarco();
                    }
                    actualizarControlesUI(hwnd);
                    return 0;
                }

                int pasoY = calcularPasoListaBarcos(totalBarcos);
                if (mx >= PANEL_X + 8 && mx <= PANEL_R - 8 &&
                    my >= GRID_Y + 27 && my < GRID_Y + 27 + totalBarcos * pasoY) {
                    int filaLista = (my - (GRID_Y + 27)) / pasoY;
                    if (filaLista >= 0 && filaLista < totalBarcos) {
                        g_ui.barcoActual = g_ui.ordenOp[filaLista];
                        actualizarControlesUI(hwnd);
                    }
                    return 0;
                }
            } else if (g_ui.juego.getFase() == FASE_EN_CURSO && g_ui.juego.getTurno() == TURNO_OPERADOR) {
                if (mx >= RIGHT_X && mx < RIGHT_X + dim * cell &&
                    my >= GRID_Y && my < GRID_Y + dim * cell) {
                    int c = (mx - RIGHT_X) / cell + 1;
                    int f = (my - GRID_Y) / cell + 1;
                    intentarDisparoFinal(hwnd, f, c);
                    return 0;
                }
            }
            return 0;
        }

        case WM_COMMAND: {
            int id = LOWORD(wParam);
            switch (id) {
                case IDC_BTN_NUEVA:
                    KillTimer(hwnd, TIMER_CPU);
                    g_ui.juego.nuevaPartida();
                    g_ui.barcoActual = 0;
                    g_ui.oriActual   = 'H';
                    SetWindowTextA(g_ui.editOri, "H");
                    actualizarControlesUI(hwnd);
                    break;

                case IDC_BTN_ORI:
                    g_ui.oriActual = (g_ui.oriActual == 'H') ? 'V' : 'H';
                    SetWindowTextA(g_ui.editOri, (g_ui.oriActual == 'H') ? "H" : "V");
                    actualizarControlesUI(hwnd);
                    break;

                case IDC_BTN_RANDOM:
                    g_ui.juego.colocarFlotaAleatoriaOperador();
                    sincronizarIndiceSiguienteBarco();
                    actualizarControlesUI(hwnd);
                    break;

                case IDC_BTN_UNDO: {
                    std::string msg;
                    if (g_ui.juego.deshacerUltimoBarcoOperador(msg)) {
                        sincronizarIndiceSiguienteBarco();
                    }
                    actualizarControlesUI(hwnd);
                    break;
                }

                case IDC_BTN_CLEAR:
                    g_ui.juego.limpiarFlotaOperador();
                    g_ui.barcoActual = 0;
                    actualizarControlesUI(hwnd);
                    break;

                case IDC_BTN_ORDEN:
                    g_ui.ordenarPorVida = !g_ui.ordenarPorVida;
                    actualizarControlesUI(hwnd);
                    break;

                case IDC_BTN_START: {
                    std::string msg;
                    g_ui.juego.iniciarBatalla(msg);
                    actualizarControlesUI(hwnd);
                    break;
                }

                case IDC_BTN_UBICAR: {
                    int f = 0;
                    int c = 0;
                    if (!leerEnteroEdit(g_ui.editFila, f) || !leerEnteroEdit(g_ui.editCol, c)) {
                        g_ui.juego.setMensajeExterno("Entrada invalida: ingresa enteros para Fila y Columna.");
                        actualizarControlesUI(hwnd);
                        return 0;
                    }

                    char ori = leerOrientacionEdit(g_ui.editOri);
                    if (Tablero::esOrientacionValida(ori)) {
                        g_ui.oriActual = Tablero::normalizarOrientacion(ori);
                    }

                    std::string msg;
                    if (g_ui.juego.colocarBarcoOperador(g_ui.barcoActual, f, c, ori, msg)) {
                        sincronizarIndiceSiguienteBarco();
                    }
                    actualizarControlesUI(hwnd);
                    break;
                }

                case IDC_BTN_DISPARAR: {
                    int f = 0;
                    int c = 0;
                    if (!leerEnteroEdit(g_ui.editFila, f) || !leerEnteroEdit(g_ui.editCol, c)) {
                        g_ui.juego.setMensajeExterno("Entrada invalida: ingresa enteros para Fila y Columna.");
                        actualizarControlesUI(hwnd);
                        return 0;
                    }
                    intentarDisparoFinal(hwnd, f, c);
                    break;
                }
            }
            return 0;
        }

        case WM_TIMER:
            if (wParam == TIMER_CPU) {
                KillTimer(hwnd, TIMER_CPU);
                g_ui.juego.turnoComputadora();
                actualizarControlesUI(hwnd);
                if (g_ui.juego.getFase() == FASE_FINALIZADO) {
                    mostrarResumenFinal(hwnd);
                }
            }
            return 0;

        case WM_DESTROY:
            KillTimer(hwnd, TIMER_CPU);
            if (g_ui.font) {
                DeleteObject(g_ui.font);
            }
            PostQuitMessage(0);
            return 0;
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

int main() {
    std::srand(static_cast<unsigned int>(std::time(NULL)));

    HINSTANCE hInst = GetModuleHandleA(NULL);
    WNDCLASSEXA wc = {};
    wc.cbSize        = sizeof(wc);
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hInst;
    wc.hCursor       = LoadCursorA(NULL, IDC_ARROW);
    wc.lpszClassName = "GuerraNavalWin32";
    RegisterClassExA(&wc);

    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT rc = {0, 0, WIN_W, WIN_H};
    AdjustWindowRect(&rc, style, FALSE);

    HWND hwnd = CreateWindowExA(0, "GuerraNavalWin32", "Guerra Naval - Programacion I", style,
                                CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top,
                                NULL, NULL, hInst, NULL);
    if (!hwnd) {
        return 1;
    }

    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageA(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return 0;
}