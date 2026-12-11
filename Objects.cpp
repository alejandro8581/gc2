/****************************************************************************************

    CarGL (Objects.cpp)

    Grado en Ingenier�a Multimedia.
    Pr�ctica de Gr�ficos por Computador.
    OpenGL con Shaders.
  ---------------------------------------------------------------------------------------

    2012 - 2026 (C) Juan Antonio Puchol Garc�a (puchol@dccia.ua.es)


*****************************************************************************************/

#include "Objects.h"
#include <GL/glui.h>

#include <map>
#include <string>
#include <iostream>
#include <cmath>
#include <cstring>
#include <vector>

#include "load3ds.c"

// Variable para inicializar los vectores correpondientes con los valores iniciales
GLfloat light0_ambient_c[4]  = {   0.2f,   0.2f,  0.2f, 1.0f };
GLfloat light0_diffuse_c[4]  = {   0.8f,   0.8f,  0.8f, 1.0f };
GLfloat light0_specular_c[4] = {   1.0f,   1.0f,  1.0f, 1.0f };
GLfloat light0_position_c[4] = {-100.0f, 100.0f, 50.0f, 1.0f };

GLfloat light1_ambient_c[4]  = {   0.2f,   0.2f,  0.2f, 1.0f };
GLfloat light1_diffuse_c[4]  = {   0.8f,   0.8f,  0.8f, 1.0f };
GLfloat light1_specular_c[4] = {   1.0f,   1.0f,  1.0f, 1.0f };
GLfloat light1_position_c[4] = {   0.0f, 100.0f,  0.0f, 1.0f };
GLfloat light2_position_c[4] = { 100.0f, 80.0f, -100.0f, 1.0f };

GLfloat mat_ambient_c[4]    = { 0.7f, 0.7f, 0.7f, 1.0f };
GLfloat mat_diffuse_c[4]    = { 0.8f, 0.8f, 0.8f, 1.0f };
GLfloat mat_specular_c[4]   = { 1.0f, 1.0f, 1.0f, 1.0f };
GLfloat mat_shininess_c[1] = { 100.0f };

// Matriz de 4x4 = (I)
float view_rotate_c[16] = { 1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1 };
float view_position_c[3] = { 0.0, -2.0, -9.0 };


//************************************************************** Catalogo de modelos
//
//  Todos los objetos del escenario se describen en esta tabla: que fichero .3ds
//  usan, de que color se pintan y a que tamano se escalan. Para anadir un objeto
//  nuevo basta con:
//      1) exportar el modelo desde Blender a la carpeta Modelos (formato .3ds),
//      2) definir su identificador (XXXX_ID) en Objects.h,
//      3) anadir una linea a esta tabla,
//      4) colocarlo en el escenario con NuevoObjeto(XXXX_ID, x, z) (ver CrearEscenario).
//
//  Los modelos se cargan una sola vez (aunque haya 20 arboles o 2 coches) y se
//  comparten entre todas las copias.
//
//  Ejes: el escenario usa Y hacia arriba. Blender usa Z hacia arriba, y los .3ds se han
//  exportado sin convertir los ejes, asi que el catalogo indica la orientacion de cada
//  modelo (ORIENT_Z_ARRIBA) y el programa los gira al cargarlos.

// Carpeta de los modelos, relativa al directorio de trabajo (bin/Debug o bin/Release)
#define RUTA_MODELOS    "../../Modelos/"

// Medidas del escenario (en unidades de escena)
#define ANCHO_CALLE     6.9f        // Ancho de la calzada (Road.3ds mide 6.86)
#define LARGO_TRAMO     16.0f       // Largo de cada tramo de calzada (Road.3ds mide 16.1)
#define MEDIA_CALLE     (ANCHO_CALLE / 2.0f)
#define MANZANA_ANCHO   16.0f       // Medidas de cada manzana (hueco entre calles)
#define MANZANA_LARGO   20.5f
#define TAM_TERRENO     70.0f       // Lado del suelo
#define LARGO_COCHE     4.5f        // Largo final del vehiculo

// Via de tren: el modulo de ViasTren.3ds (10 traviesas y 2 railes) se repite de un extremo a otro del suelo
#define NUM_MODULOS_TREN   12
#define PASO_TREN          (TAM_TERRENO / NUM_MODULOS_TREN)    // Distancia entre modulos: las traviesas siguen el mismo ritmo
#define LARGO_MODULO_TREN  (PASO_TREN / 0.979f)                // Largo del modulo (los railes se solapan un poco)
#define X_VIA_TREN         27.0f                               // Fuera de las calles y las manzanas: no atraviesa ningun objeto

// Modos de colocacion del modelo respecto al origen
#define SIN_AJUSTE      0           // Se deja tal como se exporto
#define APOYAR_SUELO    1           // Centrado en X,Z y con la base en y=0
#define APOYAR_TECHO    2           // Centrado en X,Z y con la cara superior en y=0

// Orientacion con la que se exportaron los modelos desde Blender
#define ORIENT_NINGUNA   0          // Ya vienen con Y hacia arriba
#define ORIENT_Z_ARRIBA  1          // Vienen con Z hacia arriba (lo habitual al exportar de Blender): (x,y,z) -> (x,z,-y)
#define ORIENT_CARRUAJE  2          // Carruaje: largo en X, ancho en Y, arriba en Z -> largo en Z, ancho en X, arriba en Y
#define ORIENT_BANCO     3          // Banco: giro de 90 grados antihorarios alrededor de Z y 180 alrededor de la vertical (Y)

struct TInfoModelo
{
    int         tipo;           // Identificador (XXXX_ID)
    const char *nombre;         // Nombre descriptivo (para mensajes por consola)
    const char *fichero0;       // Modelo principal (.3ds, sin ruta)
    const char *fichero1;       // Modelo secundario (NULL si no hay). En el coche: rueda delantera
    const char *fichero2;       // Solo coche: rueda trasera (NULL = se usa la delantera)
    float       color0[4];      // Color del modelo principal (RGBA)
    float       color1[4];      // Color del modelo secundario (RGBA)
    float       tam[3];         // Tamano final en X, Y, Z (0 = ese eje no se fija; se mantiene la proporcion)
    int         ajuste;         // SIN_AJUSTE, APOYAR_SUELO o APOYAR_TECHO
    int         orient;         // ORIENT_NINGUNA, ORIENT_Z_ARRIBA, ORIENT_CARRUAJE
    float       ruedas[4][3];   // Solo coche: centro de cada rueda en las coordenadas originales del modelo
                                // (0 y 1 = delanteras, 2 y 3 = traseras)
};

static const TInfoModelo catalogo[] =
{
//    tipo            nombre      fichero0            fichero1             fichero2           color0                        color1                      tam (x, y, z)                     ajuste        orientacion
    { CARRETERA_ID,    "Calzada",  "Road.3ds",         "Lines.3ds",         NULL,              {0.30f, 0.30f, 0.30f, 1.0f},  {1.0f, 1.0f, 1.0f, 1.0f},   {0.0f, 0.0f, 0.0f},               SIN_AJUSTE,   ORIENT_NINGUNA  },
    { CASA_GRANDE_ID,  "Casa grande",   "casaGrande.3ds",   NULL, NULL,    {0.75f, 0.45f, 0.30f, 1.0f},  {0.5f, 0.5f, 0.5f, 1.0f},    {0.0f, 7.5f, 0.0f},               APOYAR_SUELO, ORIENT_Z_ARRIBA },
    { CASA_MEDIANA_ID, "Casa mediana",  "casaMediana.3ds",  NULL, NULL,    {0.85f, 0.75f, 0.50f, 1.0f},  {0.5f, 0.5f, 0.5f, 1.0f},    {0.0f, 6.5f, 0.0f},               APOYAR_SUELO, ORIENT_Z_ARRIBA },
    { CASA_PEQUENA_ID, "Casa diminuta", "casaDiminuta.3ds", NULL, NULL,    {0.70f, 0.55f, 0.55f, 1.0f},  {0.5f, 0.5f, 0.5f, 1.0f},    {0.0f, 4.5f, 0.0f},               APOYAR_SUELO, ORIENT_Z_ARRIBA },
    { TORRE_ID,        "Torre",    "TorreReloj.3ds",   NULL,                NULL,              {0.80f, 0.75f, 0.60f, 1.0f},  {0.5f, 0.5f, 0.5f, 1.0f},   {0.0f, 14.0f, 0.0f},              APOYAR_SUELO, ORIENT_Z_ARRIBA },
    { FAROLA_ID,       "Farola",   "Farola.3ds",       NULL,                NULL,              {0.25f, 0.25f, 0.30f, 1.0f},  {0.5f, 0.5f, 0.5f, 1.0f},   {0.0f, 5.0f, 0.0f},               APOYAR_SUELO, ORIENT_Z_ARRIBA },
    { ARBOL_ID,        "Arbol",    "Arbol.3ds",        NULL,                NULL,              {0.10f, 0.55f, 0.15f, 1.0f},  {0.5f, 0.5f, 0.5f, 1.0f},   {0.0f, 6.0f, 0.0f},               APOYAR_SUELO, ORIENT_Z_ARRIBA },
    { PIEDRA_ID,       "Piedra",   "Piedra.3ds",       NULL,                NULL,              {0.50f, 0.50f, 0.50f, 1.0f},  {0.5f, 0.5f, 0.5f, 1.0f},   {0.0f, 1.0f, 0.0f},               APOYAR_SUELO, ORIENT_Z_ARRIBA },
    { VALLA_ID,        "Valla",    "Valla.3ds",        NULL,                NULL,              {0.45f, 0.30f, 0.15f, 1.0f},  {0.5f, 0.5f, 0.5f, 1.0f},   {0.0f, 3.5f, 0.0f},               APOYAR_SUELO, ORIENT_Z_ARRIBA },
    { BANCO_ID,        "Banco",    "banco.3ds",        NULL,                NULL,              {0.55f, 0.35f, 0.15f, 1.0f},  {0.5f, 0.5f, 0.5f, 1.0f},   {0.0f, 1.0f, 0.0f},               APOYAR_SUELO, ORIENT_BANCO    },
    { TREN_ID,         "Vias tren", "ViasTren.3ds",    NULL,                NULL,              {0.35f, 0.25f, 0.20f, 1.0f},  {0.5f, 0.5f, 0.5f, 1.0f},   {0.0f, 0.0f, LARGO_MODULO_TREN}, APOYAR_SUELO, ORIENT_Z_ARRIBA },
    { ABREVADERO_ID,   "Abrevadero","Abrevadero.3ds",  NULL,                NULL,              {0.50f, 0.35f, 0.20f, 1.0f},  {0.5f, 0.5f, 0.5f, 1.0f},   {0.0f, 1.1f, 0.0f},               APOYAR_SUELO, ORIENT_Z_ARRIBA },
    { BUZON_ID,        "Buzon",    "Buzon.3ds",        NULL,                NULL,              {0.80f, 0.10f, 0.10f, 1.0f},  {0.5f, 0.5f, 0.5f, 1.0f},   {0.0f, 2.0f, 0.0f},               APOYAR_SUELO, ORIENT_Z_ARRIBA },
    { TABERNA_ID,      "Taberna",  "Taberna.3ds",      NULL,                NULL,              {0.65f, 0.50f, 0.35f, 1.0f},  {0.5f, 0.5f, 0.5f, 1.0f},   {0.0f, 12.0f, 0.0f},              APOYAR_SUELO, ORIENT_Z_ARRIBA },
    { TERRENO_ID,      "Terreno",  NULL,               NULL,                NULL,              {0.20f, 0.55f, 0.15f, 1.0f},  {0.5f, 0.5f, 0.5f, 1.0f},   {0.0f, 0.0f, 0.0f},               SIN_AJUSTE,   ORIENT_NINGUNA  },

    // El vehiculo: carroceria + una rueda delantera y una trasera, cada una dibujada dos veces y con giro
    // independiente. Los centros de las ruedas son los del modelo original de Blender (antes de orientarlo).
    // Se escala para que mida LARGO_COCHE de largo. Las ruedas se escalan igual que la carroceria.
    { COCHE_ID,        "Carruaje", "carruaje.3ds",     "RuedaDelantera.3ds", "RuedaTrasera.3ds", {0.80f, 0.50f, 0.00f, 1.0f},  {0.5f, 0.5f, 0.5f, 1.0f},   {0.0f, 0.0f, LARGO_COCHE},       SIN_AJUSTE,   ORIENT_CARRUAJE,
        { { -4.166f,  2.399f, -2.257f },
          { -4.166f, -2.336f, -2.257f },
          {  3.834f,  2.793f, -2.257f },
          {  3.834f, -2.725f, -2.257f } } }

    // Ejemplo para anadir un objeto nuevo (hace falta el .3ds y el XXXX_ID en Objects.h):
    // { SEMAFORO_ID, "Semaforo", "Semaforo.3ds", NULL, NULL, {0.2f, 0.2f, 0.2f, 1.0f}, {0.5f, 0.5f, 0.5f, 1.0f}, {0.0f, 4.0f, 0.0f}, APOYAR_SUELO, ORIENT_Z_ARRIBA },
};

static const int NUM_MODELOS = sizeof(catalogo) / sizeof(catalogo[0]);

static const TInfoModelo *BuscarInfo(int tipo)
{
    for (int i = 0; i < NUM_MODELOS; i++)
        if (catalogo[i].tipo == tipo)
            return &catalogo[i];
    return NULL;
}

//************************************************************** Carga y preparacion de modelos

// Modelos ya cargados y preparados para dibujar (uno por tipo de objeto)
struct TModeloCargado
{
    float  *datos0;             // vertices del modelo principal (8 floats por vertice)
    int     n0;
    float  *datos1;             // vertices del modelo secundario (rueda delantera en el coche)
    int     n1;
    float  *datos2;             // rueda trasera (solo coche)
    int     n2;
    float   radioRueda;         // Solo coches
    float   posRuedas[4][3];    // Solo coches

    TModeloCargado() : datos0(NULL), n0(0), datos1(NULL), n1(0), datos2(NULL), n2(0), radioRueda(0.0f)
    {
        memset(posRuedas, 0, sizeof(posRuedas));
    }
};

static std::map<int, TModeloCargado> cacheModelos;

// Caja que envuelve a un modelo
struct TCaja
{
    float min[3];
    float max[3];
};

// Transformacion que se aplica a los vertices:  v' = (v + d) * k
struct TAjuste
{
    float k[3];
    float d[3];
    float kUni;     // Factor de escala uniforme (el que se usa para las ruedas)
};

// Carga un fichero .3ds de la carpeta de modelos. Devuelve NULL (y n=0) si falla
static float *CargarFichero(const char *fichero, int *n)
{
    *n = 0;
    if (fichero == NULL)
        return NULL;

    std::string ruta = std::string(RUTA_MODELOS) + fichero;
    float *datos = Load3DS((char *) ruta.c_str(), n);

    if (datos == NULL || *n <= 0)
    {
        std::cerr << "ERROR: no se ha podido cargar el modelo " << ruta << std::endl;
        *n = 0;
        return NULL;
    }
    return datos;
}

static TCaja CalcularCaja(const float *v, int n)
{
    TCaja c;
    for (int i = 0; i < 3; i++) { c.min[i] = 0.0f; c.max[i] = 0.0f; }
    if (v == NULL || n <= 0)
        return c;

    for (int i = 0; i < 3; i++) { c.min[i] = v[i]; c.max[i] = v[i]; }
    for (int j = 1; j < n; j++)
        for (int i = 0; i < 3; i++)
        {
            float x = v[j*8 + i];
            if (x < c.min[i]) c.min[i] = x;
            if (x > c.max[i]) c.max[i] = x;
        }
    return c;
}

// Calcula el ajuste (escala y colocacion) para que el modelo tenga el tamano indicado en el catalogo
static TAjuste CalcularAjuste(const TCaja &c, const TInfoModelo *info)
{
    TAjuste a;
    // Para la escala uniforme se usa el primer eje fijado, por este orden: Y, X, Z
    static const int orden[3] = { 1, 0, 2 };

    a.kUni = 0.0f;
    for (int i = 0; i < 3; i++)
    {
        float ext = c.max[i] - c.min[i];
        a.k[i] = 0.0f;
        if (info->tam[i] > 0.0f && ext > 1e-6f)
            a.k[i] = info->tam[i] / ext;
    }
    for (int j = 0; j < 3 && a.kUni == 0.0f; j++)
        a.kUni = a.k[orden[j]];
    if (a.kUni == 0.0f)
        a.kUni = 1.0f;                  // Sin tamano objetivo: se deja como se exporto
    for (int i = 0; i < 3; i++)
        if (a.k[i] == 0.0f)
            a.k[i] = a.kUni;

    a.d[0] = a.d[1] = a.d[2] = 0.0f;
    if (info->ajuste == APOYAR_SUELO || info->ajuste == APOYAR_TECHO)
    {
        a.d[0] = -(c.min[0] + c.max[0]) * 0.5f;     // Centrado en X
        a.d[2] = -(c.min[2] + c.max[2]) * 0.5f;     // Centrado en Z
        if (info->ajuste == APOYAR_SUELO)
            a.d[1] = -c.min[1];                     // Base en y=0
        else
            a.d[1] = -c.max[1];                     // Cara superior en y=0
    }
    return a;
}

static void AplicarAjuste(float *v, int n, const TAjuste &a)
{
    if (v == NULL)
        return;
    for (int j = 0; j < n; j++)
        for (int i = 0; i < 3; i++)
            v[j*8 + i] = (v[j*8 + i] + a.d[i]) * a.k[i];
}

// Gira un vector (posicion o normal) de la orientacion de Blender (Z arriba) a la de la escena (Y arriba)
static void OrientarVector(float *p, int orient)
{
    float x = p[0], y = p[1], z = p[2];
    if (orient == ORIENT_Z_ARRIBA)
    {
        p[0] = x;  p[1] = z;  p[2] = -y;
    }
    else if (orient == ORIENT_CARRUAJE)
    {
        p[0] = -y; p[1] = z;  p[2] = -x;
    }
    else if (orient == ORIENT_BANCO)
    {
        // 90 grados antihorarios alrededor de Z:       (x, y) -> (-y, x)
        // 180 grados alrededor de la vertical (Y):     (x, z) -> (-x, -z)
        // Resultado combinado:                          (x, y, z) -> (y, x, -z)
        p[0] = y;  p[1] = x;  p[2] = -z;
    }
}

// Orienta todos los vertices (posicion y normal) de un modelo
static void OrientarModelo(float *v, int n, int orient)
{
    if (v == NULL || orient == ORIENT_NINGUNA)
        return;
    for (int j = 0; j < n; j++)
    {
        OrientarVector(v + j*8,     orient);     // posicion
        OrientarVector(v + j*8 + 3, orient);     // normal
    }
}

// Vehiculo: orienta carroceria y ruedas, escala todo con el mismo factor, apoya las ruedas
// en el suelo y calcula la posicion de las cuatro ruedas.
static void PrepararCoche(TModeloCargado &m, const TInfoModelo *info)
{
    if (m.datos0 == NULL)
        return;

    // Si falta alguna rueda se usa la otra; si faltan las dos, el coche se dibuja sin ruedas
    if (m.datos1 == NULL) { m.datos1 = m.datos2; m.n1 = m.n2; }
    if (m.datos2 == NULL) { m.datos2 = m.datos1; m.n2 = m.n1; }

    OrientarModelo(m.datos0, m.n0, info->orient);
    if (m.datos1 != NULL) OrientarModelo(m.datos1, m.n1, info->orient);
    if (m.datos2 != NULL && m.datos2 != m.datos1) OrientarModelo(m.datos2, m.n2, info->orient);

    // Cada rueda se centra en su propio origen (para que gire sobre su eje)
    TCaja cr[2];
    float *rueda[2] = { m.datos1, m.datos2 };
    int    nr[2]    = { m.n1, m.n2 };
    for (int r = 0; r < 2; r++)
    {
        cr[r] = CalcularCaja(rueda[r], nr[r]);
        if (rueda[r] == NULL || (r == 1 && rueda[1] == rueda[0]))
            continue;
        for (int j = 0; j < nr[r]; j++)
            for (int i = 0; i < 3; i++)
                rueda[r][j*8 + i] -= (cr[r].min[i] + cr[r].max[i]) * 0.5f;
    }

    // Centro de cada rueda en la orientacion de la escena
    float pos[4][3];
    memcpy(pos, info->ruedas, sizeof(pos));
    for (int w = 0; w < 4; w++)
        OrientarVector(pos[w], info->orient);

    // Caja que envuelve al coche completo (carroceria + ruedas) para escalarlo y apoyarlo en el suelo
    TCaja total = CalcularCaja(m.datos0, m.n0);
    for (int w = 0; w < 4; w++)
    {
        int r = (w < 2) ? 0 : 1;
        if (rueda[r] == NULL) continue;
        for (int i = 0; i < 3; i++)
        {
            float mitad = (cr[r].max[i] - cr[r].min[i]) * 0.5f;
            if (pos[w][i] - mitad < total.min[i]) total.min[i] = pos[w][i] - mitad;
            if (pos[w][i] + mitad > total.max[i]) total.max[i] = pos[w][i] + mitad;
        }
    }

    TInfoModelo infoCoche = *info;
    infoCoche.ajuste = APOYAR_SUELO;
    TAjuste aj = CalcularAjuste(total, &infoCoche);

    // El origen del coche en el suelo queda en el centro de sus cuatro ruedas (no en el centro de la carroceria)
    float mediaX = 0.0f, mediaZ = 0.0f;
    for (int w = 0; w < 4; w++) { mediaX += pos[w][0] * 0.25f; mediaZ += pos[w][2] * 0.25f; }
    aj.d[0] = -mediaX;
    aj.d[2] = -mediaZ;

    AplicarAjuste(m.datos0, m.n0, aj);
    for (int r = 0; r < 2; r++)
    {
        if (rueda[r] == NULL || (r == 1 && rueda[1] == rueda[0])) continue;
        for (int j = 0; j < nr[r]; j++)
            for (int i = 0; i < 3; i++)
                rueda[r][j*8 + i] *= aj.kUni;
    }

    for (int w = 0; w < 4; w++)
        for (int i = 0; i < 3; i++)
            m.posRuedas[w][i] = (pos[w][i] + aj.d[i]) * aj.k[i];

    // Radio de la rueda trasera (el que se usa para girar las ruedas al avanzar)
    int r = (m.datos2 != NULL) ? 1 : 0;
    float alto  = (cr[r].max[1] - cr[r].min[1]) * aj.kUni;
    float largo = (cr[r].max[2] - cr[r].min[2]) * aj.kUni;
    m.radioRueda = 0.5f * (alto > largo ? alto : largo);

    std::cout << "Coche cargado (escala " << aj.kUni << ", radio de rueda " << m.radioRueda << "). Posicion de las ruedas:" << std::endl;
    for (int w = 0; w < 4; w++)
        std::cout << "  rueda " << w << ": (" << m.posRuedas[w][0] << ", " << m.posRuedas[w][1] << ", " << m.posRuedas[w][2] << ")" << std::endl;
}

// Suelo: una rejilla de triangulos (varias celdas para que la iluminacion por vertice se vea bien)
static void CrearTerreno(TModeloCargado &m)
{
    const int   celdas = 14;
    const float lado   = TAM_TERRENO;
    const float y      = -0.05f;
    const int   n      = celdas * celdas * 6;

    float *v = (float *) malloc(sizeof(float) * n * 8);
    int j = 0;
    for (int i = 0; i < celdas; i++)
        for (int k = 0; k < celdas; k++)
        {
            float x0 = -lado / 2.0f + i * lado / celdas;
            float x1 = x0 + lado / celdas;
            float z0 = -lado / 2.0f + k * lado / celdas;
            float z1 = z0 + lado / celdas;
            float tri[6][2] = { {x0, z0}, {x0, z1}, {x1, z1},  {x0, z0}, {x1, z1}, {x1, z0} };

            for (int t = 0; t < 6; t++, j += 8)
            {
                v[j+0] = tri[t][0];  v[j+1] = y;  v[j+2] = tri[t][1];      // posicion
                v[j+3] = 0.0f;       v[j+4] = 1.0f; v[j+5] = 0.0f;         // normal (hacia arriba)
                v[j+6] = 0.0f;       v[j+7] = 0.0f;                        // uv (no se usa)
            }
        }
    m.datos0 = v;
    m.n0     = n;
}

// Devuelve el modelo de un tipo de objeto; la primera vez lo carga y lo prepara
static const TModeloCargado &ObtenerModelo(const TInfoModelo *info)
{
    std::map<int, TModeloCargado>::iterator it = cacheModelos.find(info->tipo);
    if (it != cacheModelos.end())
        return it->second;

    TModeloCargado m;

    if (info->tipo == TERRENO_ID)
    {
        CrearTerreno(m);
    }
    else
    {
        m.datos0 = CargarFichero(info->fichero0, &m.n0);
        m.datos1 = CargarFichero(info->fichero1, &m.n1);
        m.datos2 = CargarFichero(info->fichero2, &m.n2);

        if (info->tipo == COCHE_ID)
        {
            PrepararCoche(m, info);                     // Carroceria y ruedas tienen su propio tratamiento
        }
        else if (m.datos0 != NULL)
        {
            // 1) Orientar (Z arriba -> Y arriba)  2) escalar y colocar. La misma transformacion
            //    para el modelo principal y el secundario, para que sigan encajando.
            OrientarModelo(m.datos0, m.n0, info->orient);
            OrientarModelo(m.datos1, m.n1, info->orient);

            TAjuste aj = CalcularAjuste(CalcularCaja(m.datos0, m.n0), info);
            AplicarAjuste(m.datos0, m.n0, aj);
            AplicarAjuste(m.datos1, m.n1, aj);
        }
    }

    cacheModelos[info->tipo] = m;
    return cacheModelos[info->tipo];
}

//************************************************************** Variables de clase

TEscena escena;
TGui    gui;

struct TPanelControlPosition
{
    GLUI_Control *control;
    int y;
};

static std::vector<TPanelControlPosition> panelControlPositions;
static int panelScrollOffset = 0;

static void RecordPanelControls(GLUI_Node *parent)
{
    for (GLUI_Node *node = parent->first_child(); node != NULL; node = node->next())
    {
        GLUI_Control *control = dynamic_cast<GLUI_Control *>(node);
        if (control != NULL)
        {
            TPanelControlPosition position = { control, control->y_abs };
            panelControlPositions.push_back(position);
        }
        RecordPanelControls(node);
    }
}

static void CapturePanelLayout(GLUI *panel)
{
    panelControlPositions.clear();
    panelScrollOffset = 0;
    if (panel != NULL && panel->first_child() != NULL)
        RecordPanelControls(panel->first_child());
}

//************************************************************** Clase TPrimitiva

TPrimitiva::TPrimitiva(int DL, int t)
{
    ID   = DL;
    tipo = t;

    tx = ty = tz = 0;
    sx = sy = sz = 1;
    rx = ry = rz = 0;
    rr = 0;
    direccion = 0;

    modelo0 = modelo1 = modelo2 = NULL;
    num_vertices0 = num_vertices1 = num_vertices2 = 0;
    radioRueda = 0;
    memset(posRuedas, 0, sizeof(posRuedas));
    memset(colores, 0, sizeof(colores));

    const TInfoModelo *info = BuscarInfo(tipo);
    if (info == NULL)
    {
        std::cerr << "ERROR: tipo de objeto desconocido (" << tipo << "), falta en el catalogo" << std::endl;
        return;
    }

    memcpy(colores[0], info->color0, 4*sizeof(float));
    memcpy(colores[1], info->color1, 4*sizeof(float));

    //************************ Modelos 3ds (se cargan una sola vez y se comparten) ***********
    // formato 8 floats por v�rtice (x, y, z, A, B, C, u, v)
    const TModeloCargado &m = ObtenerModelo(info);

    modelo0       = m.datos0;
    num_vertices0 = m.n0;
    modelo1       = m.datos1;
    num_vertices1 = m.n1;
    modelo2       = m.datos2;
    num_vertices2 = m.n2;
    radioRueda    = m.radioRueda;
    memcpy(posRuedas, m.posRuedas, sizeof(posRuedas));
}

// Envia un modelo al pipeline: matriz ModelView, color, vertices y normales
void __fastcall TPrimitiva::Dibujar(float *modelo, int n, const float *color, const glm::mat4 &modelMatrix)
{
    if (modelo == NULL || n <= 0)       // Modelo que no se pudo cargar: no se dibuja
        return;

    glm::mat4 modelViewMatrix = escena.viewMatrix * modelMatrix;

    // Env�a nuestra ModelView al Vertex Shader
    glUniformMatrix4fv(escena.uMVMatrixLocation, 1, GL_FALSE, &modelViewMatrix[0][0]);

    glUniform4fv(escena.uColorLocation, 1, color);
    // Asociamos los v�rtices y sus normales
    glVertexAttribPointer(escena.aPositionLocation, POSITION_COMPONENT_COUNT, GL_FLOAT, false, STRIDE, modelo);
    glVertexAttribPointer(escena.aNormalLocation, NORMAL_COMPONENT_COUNT, GL_FLOAT, false, STRIDE, modelo+3);
    glVertexAttribPointer(escena.aUVLocation, UV_COMPONENT_COUNT, GL_FLOAT, false, STRIDE, modelo+6);

    glDrawArrays(GL_TRIANGLES, 0, n);
}

// Objetos fijos del escenario: se dibuja el modelo principal y, si lo hay, el secundario
void __fastcall TPrimitiva::RenderEstatico()
{
    bool visible = (tipo == CARRETERA_ID || tipo == TERRENO_ID) ? escena.show_road : escena.show_objects;
    if (!visible)
        return;

    // C�lculo de la matriz modelo
    glm::mat4 modelMatrix = glm::mat4(1.0f); // matriz identidad
    modelMatrix = glm::translate(modelMatrix, glm::vec3(tx, ty, tz));
    modelMatrix = glm::rotate(modelMatrix, (float) glm::radians(ry), glm::vec3(0,1,0)); // rotaci�n alrededor del eje y en radianes
    modelMatrix = glm::scale(modelMatrix, glm::vec3(sx, sy, sz));

    Dibujar(modelo0, num_vertices0, colores[0], modelMatrix);
    Dibujar(modelo1, num_vertices1, colores[1], modelMatrix);
}

// Coche: la carroceria y cuatro ruedas, cada una con su propia matriz para poder girar de forma independiente
void __fastcall TPrimitiva::RenderCoche()
{
    // Matriz base del coche (posicion, orientacion y escala)
    glm::mat4 base = glm::mat4(1.0f); // matriz identidad
    base = glm::translate(base, glm::vec3(tx, ty, tz));
    base = glm::rotate(base, (float) glm::radians(ry), glm::vec3(0,1,0));
    base = glm::scale(base, glm::vec3(sx, sy, sz));

    if (escena.shadow_enabled && escena.show_car)
    {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glm::mat4 shadowMatrix = glm::translate(base, glm::vec3(0.0f, -ty-0.10f, 0.0f));
        shadowMatrix = glm::scale(shadowMatrix, glm::vec3(1.0f, 0.02f, 1.0f));
        float shadowColor[4] = {0.05f, 0.05f, 0.05f, 0.45f};
        Dibujar(modelo0, num_vertices0, shadowColor, shadowMatrix);
        glDisable(GL_BLEND);
    }

    if (escena.show_car)
    {
        float color[4];
        memcpy(color, colores[0], sizeof(color));
        if (escena.seleccion == ID)
        {
            color[0] = escena.car_color[0];
            color[1] = escena.car_color[1];
            color[2] = escena.car_color[2];
        }
        Dibujar(modelo0, num_vertices0, color, base);
    }

    if (escena.show_wheels)
    {
        for (int i = 0; i < 4; i++)
        {
            // Cada rueda: se coloca en su sitio y gira alrededor de su eje (X)
            glm::mat4 m = glm::translate(base, glm::vec3(posRuedas[i][0], posRuedas[i][1], posRuedas[i][2]));
            if (i < 2)
                m = glm::rotate(m, (float) glm::radians(direccion), glm::vec3(0,1,0));
            m = glm::rotate(m, (float) glm::radians(rr), glm::vec3(1,0,0));      // en radianes

            if (posRuedas[i][0] > 0.0f)     // Las ruedas de un lado se dan la vuelta para que miren hacia fuera
                m = glm::rotate(m, (float) glm::radians(180.0f), glm::vec3(0,0,1));

            if (i < 2)      // Ruedas delanteras
                Dibujar(modelo1, num_vertices1, colores[1], m);
            else            // Ruedas traseras
                Dibujar(modelo2, num_vertices2, colores[1], m);
        }
    }
}

void __fastcall TPrimitiva::Render(int seleccion, bool reflejo)
{
    if (tipo == COCHE_ID)
        RenderCoche();
    else
        RenderEstatico();
}

// Mueve el coche en la direccion en la que mira y hace girar las ruedas lo que corresponde al recorrido
void __fastcall TPrimitiva::Mover(float distancia)
{
    float ang = (float) glm::radians(ry);
    float zDelantero = (posRuedas[0][2] + posRuedas[1][2]) * 0.5f;
    float zTrasero = (posRuedas[2][2] + posRuedas[3][2]) * 0.5f;
    float batalla = (float) fabs(zDelantero - zTrasero);
    float giro = 0.0f;

    if (batalla > 1e-4f)
        giro = distancia / batalla * tan((float) glm::radians(direccion));

    float angMedio = ang + giro * 0.5f;
    tx += distancia * sin(angMedio);
    tz += distancia * cos(angMedio);
    ry += (float) glm::degrees(giro);

    if (radioRueda > 0.0f)
        rr += (distancia / radioRueda) * 180.0f / 3.14159265f;
}

//************************************************************** Clase TEscena

TEscena::TEscena() {

    seleccion = 1;
    num_objects = 0;
    num_cars = 0;

    show_car = 1;
    show_wheels = 1;
    show_road = 1;
    show_objects = 1;
    camera_mode = CAMERA_MANUAL;
    projection_mode = PROJECTION_PERSPECTIVE_1;
    shading_mode = SHADING_PHONG;
    polygon_mode = POLYGON_SOLID;
    front_ccw = 1;
    material_mode = 0;
    texture_enabled = 0;
    shadow_enabled = 1;
    axes_enabled = 1;
    ambient_intensity = 0.15f;
    oblique_angle = 45.0f;
    oblique_reduction = 0.5f;
    car_color[0] = 0.80f;
    car_color[1] = 0.50f;
    car_color[2] = 0.00f;
    light2_enabled = 1;
    light2_intensity = 0.8f;

    // live variables usadas por GLUI en TGui
    wireframe = 0;
    z_buffer = 1;
    culling = 0;

    scale = 100.0;
    xy_aspect = 1;
    last_x = 0;
    last_y = 0;

    memcpy(view_position, view_position_c, 3*sizeof(float));
    memcpy(view_rotate, view_rotate_c, 16*sizeof(float));

    memcpy(light0_ambient, light0_ambient_c, 4*sizeof(float));

    memcpy(light0_ambient, light0_ambient_c, 4*sizeof(float));
    memcpy(light0_diffuse, light0_diffuse_c, 4*sizeof(float));
    memcpy(light0_specular, light0_specular_c, 4*sizeof(float));
    memcpy(light0_position, light0_position_c, 4*sizeof(float));

    memcpy(light1_ambient, light1_ambient_c, 4*sizeof(float));
    memcpy(light1_diffuse, light1_diffuse_c, 4*sizeof(float));
    memcpy(light1_specular, light1_specular_c, 4*sizeof(float));
    memcpy(light1_position, light1_position_c, 4*sizeof(float));
    memcpy(light2_position, light2_position_c, 4*sizeof(float));

    memcpy(mat_ambient, mat_ambient_c, 4*sizeof(float));
    memcpy(mat_diffuse, mat_diffuse_c, 4*sizeof(float));
    memcpy(mat_specular, mat_specular_c, 4*sizeof(float));
    memcpy(mat_shininess, mat_shininess_c, 1*sizeof(float));
}

void __fastcall TEscena::InitGL()
{
    int tx, ty, tw, th;

    // Habilita el z_buffer
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);

    // Inicializaci�n de GLEW
    std::cout << "Inicializando GLEW" << std::endl << std::endl;
    if(glewInit() != GLEW_OK)
        throw std::runtime_error("glewInit failed");

    // print out some info about the graphics drivers
    std::cout << "OpenGL version: " << glGetString(GL_VERSION) << std::endl;
    std::cout << "GLSL version: " << glGetString(GL_SHADING_LANGUAGE_VERSION) << std::endl;
    std::cout << "Vendedor: " << glGetString(GL_VENDOR) << std::endl;
    std::cout << "Renderer: " << glGetString(GL_RENDERER) << std::endl;

    // Carga de los Shaders
    std::cout << std::endl << "Cargando Shaders" << std::endl;

    Shader shader;

    std::vector<GLuint> shaders;
    shaders.push_back(shader.LoadShader("../../Shaders/VertexShader.glsl", GL_VERTEX_SHADER));
    //std::cout << "Vertex Shader: " << shader.ReturnShaderID() << std::endl;
    shaders.push_back(shader.LoadShader("../../Shaders/FragmentShader.glsl", GL_FRAGMENT_SHADER));
    //std::cout << "Fragment Shader: " << shader.ReturnShaderID() << std::endl;
    shaderProgram = new Program(shaders);

    //std::cout << "Shader Program: " << shaderProgram->ReturnProgramID() << std::endl;

    glUseProgram(shaderProgram->ReturnProgramID());
    //glValidateProgram(shaderProgram->ReturnProgramID());

    aPositionLocation=shaderProgram->attrib(A_POSITION);
    aNormalLocation=shaderProgram->attrib(A_NORMAL);
    aUVLocation=shaderProgram->attrib(A_UV);

    uProjectionMatrixLocation=shaderProgram->uniform(U_PROJECTIONMATRIX);
    uMVMatrixLocation=shaderProgram->uniform(U_MVMATRIX);
    uVMatrixLocation=shaderProgram->uniform(U_VMATRIX);
    uColorLocation=shaderProgram->uniform(U_COLOR);
    uLuz0Location=shaderProgram->uniform(U_LUZ0);
    uTextureLocation=shaderProgram->uniform("u_Texture");
    uTextureEnabledLocation=shaderProgram->uniform("u_TextureEnabled");
    uShadingLocation=shaderProgram->uniform("u_Shading");
    uAmbientLocation=shaderProgram->uniform("u_Ambient");
    uMaterialLocation=1;

    /*
    std::cout << "a_Position Location: " << aPositionLocation << std::endl;
    std::cout << "a_Normal Location: " << aNormalLocation << std::endl;

    std::cout << "u_ProjectionMatrix Location: " << uProjectionMatrixLocation << std::endl;
    std::cout << "u_MVMatrix Location: " << uMVMatrixLocation << std::endl;
    std::cout << "u_VMatrix Location: " << uVMatrixLocation << std::endl;
    std::cout << "u_Color Location: " << uColorLocation << std::endl;
    std::cout << "u_Luz0 Location: " << uLuz0Location << std::endl;
    */

    // Habilitamos el paso de attributes
    glEnableVertexAttribArray(aPositionLocation);
    glEnableVertexAttribArray(aNormalLocation);
    glEnableVertexAttribArray(aUVLocation);

    unsigned char pixels[64*64*4];
    for (int y = 0; y < 64; y++)
        for (int x = 0; x < 64; x++)
        {
            int i = (y*64+x)*4;
            bool checker = ((x/8+y/8)%2)==0;
            pixels[i+0] = checker ? 240 : 40;
            pixels[i+1] = checker ? 240 : 40;
            pixels[i+2] = checker ? 220 : 180;
            pixels[i+3] = 255;
        }
    glGenTextures(1, &texture_id);
    glBindTexture(GL_TEXTURE_2D, texture_id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 64, 64, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    glGenerateMipmap(GL_TEXTURE_2D);

    // Estableciendo la matriz de proyecci�n perspectiva
    GLUI_Master.get_viewport_area( &tx, &ty, &tw, &th );
    xy_aspect = (float)tw / (float)th;
    projectionMatrix = glm::perspective(45.0f, xy_aspect, 0.1f, 1000.0f);
    glUniformMatrix4fv(uProjectionMatrixLocation, 1, GL_FALSE, glm::value_ptr(projectionMatrix));
}

void __fastcall TEscena::UpdateProjection()
{
    const float orthoHalfHeight = 55.0f;
    const float orthoDepth = 500.0f;

    switch (projection_mode)
    {
        case PROJECTION_PERSPECTIVE_1:
            projectionMatrix = glm::perspective(glm::radians(45.0f), xy_aspect, 0.1f, 1000.0f);
            break;
        case PROJECTION_PERSPECTIVE_2:
            projectionMatrix = glm::perspective(glm::radians(55.0f), xy_aspect, 0.1f, 1000.0f);
            break;
        case PROJECTION_PERSPECTIVE_3:
            projectionMatrix = glm::perspective(glm::radians(65.0f), xy_aspect, 0.1f, 1000.0f);
            break;
        case PROJECTION_PLAN:
            projectionMatrix = glm::ortho(-orthoHalfHeight*xy_aspect, orthoHalfHeight*xy_aspect,
                                          -orthoHalfHeight, orthoHalfHeight, -orthoDepth, orthoDepth);
            break;
        case PROJECTION_FRONT:
            projectionMatrix = glm::ortho(-orthoHalfHeight*xy_aspect, orthoHalfHeight*xy_aspect,
                                          -orthoHalfHeight, orthoHalfHeight, -orthoDepth, orthoDepth);
            break;
        case PROJECTION_SIDE:
            projectionMatrix = glm::ortho(-orthoHalfHeight*xy_aspect, orthoHalfHeight*xy_aspect,
                                          -orthoHalfHeight, orthoHalfHeight, -orthoDepth, orthoDepth);
            break;
        case PROJECTION_ISOMETRIC:
            projectionMatrix = glm::ortho(-orthoHalfHeight*xy_aspect, orthoHalfHeight*xy_aspect,
                                          -orthoHalfHeight, orthoHalfHeight, -orthoDepth, orthoDepth);
            break;
        case PROJECTION_DIMETRIC:
            projectionMatrix = glm::ortho(-orthoHalfHeight*xy_aspect, orthoHalfHeight*xy_aspect,
                                          -orthoHalfHeight, orthoHalfHeight, -orthoDepth, orthoDepth);
            break;
        case PROJECTION_TRIMETRIC:
            projectionMatrix = glm::ortho(-orthoHalfHeight*xy_aspect, orthoHalfHeight*xy_aspect,
                                          -orthoHalfHeight, orthoHalfHeight, -orthoDepth, orthoDepth);
            break;
        case PROJECTION_CAVALIER:
        case PROJECTION_CABINET:
        case PROJECTION_GENERAL_OBLIQUE:
        {
            projectionMatrix = glm::ortho(-orthoHalfHeight*xy_aspect, orthoHalfHeight*xy_aspect,
                                          -orthoHalfHeight, orthoHalfHeight, -orthoDepth, orthoDepth);
            float angle = glm::radians(oblique_angle);
            float reduction = (projection_mode == PROJECTION_CABINET) ? 0.5f :
                              (projection_mode == PROJECTION_CAVALIER) ? 1.0f : oblique_reduction;
            glm::mat4 shearMatrix(1.0f);
            shearMatrix[2][0] = cos(angle) * reduction;
            shearMatrix[2][1] = sin(angle) * reduction;
            projectionMatrix = projectionMatrix * shearMatrix;
            break;
        }
    }
    glUniformMatrix4fv(uProjectionMatrixLocation, 1, GL_FALSE, glm::value_ptr(projectionMatrix));
}

/************************** TEscena::AddCar(TPrimitiva *car) *****************/

void __fastcall TEscena::AddCar(TPrimitiva *car)
{
    if (num_cars >= 10)
    {
        std::cerr << "ERROR: demasiados coches (maximo 10)" << std::endl;
        return;
    }
    cars[num_cars] = car;
    num_cars++;
}

/******************** TEscena::AddObject(TPrimitiva *object) *****************/

void __fastcall TEscena::AddObject(TPrimitiva *object)
{
    if (num_objects >= 100)
    {
        std::cerr << "ERROR: demasiados objetos (maximo 100, aumenta el array objects[] en Objects.h)" << std::endl;
        return;
    }
    objects[num_objects] = object;
    num_objects++;
}

/******************** TPrimitiva *TEscena::GetCar(int id) ********************/

TPrimitiva __fastcall *TEscena::GetCar(int id)
{
    TPrimitiva *p=NULL;

    for (int i=0; i<num_cars; i++)
    {
        if (cars[i]->ID==id)
        {
            p = cars[i];
        }

    }
    return(p);
}

/******************** TEscena::RenderCars() **********************************/

void __fastcall TEscena::RenderCars(bool reflejo) {

    for (int i=0; i<num_cars; i++)
    {
        cars[i]->Render(seleccion, reflejo);
    }
}

/******************** TEscena::RenderCars() **********************************/

void __fastcall TEscena::RenderObjects(bool reflejo) {

    for (int i=0; i<num_objects; i++)
    {
        objects[i]->Render(seleccion, reflejo);
    }
}

/***************************************** TEscena::Render() *****************/

void __fastcall TEscena::Render()
{
    glm::mat4 rotateMatrix;

    glClearColor(0.0, 0.7, 0.9, 1.0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

    if (z_buffer) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST);
    if (culling) glEnable(GL_CULL_FACE); else glDisable(GL_CULL_FACE);
    glFrontFace(front_ccw ? GL_CCW : GL_CW);

    if (polygon_mode == POLYGON_WIRE)
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    else if (polygon_mode == POLYGON_POINTS)
        glPolygonMode(GL_FRONT_AND_BACK, GL_POINT);
    else
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    // Camera
    if (projection_mode == PROJECTION_PLAN)
    {
        viewMatrix = glm::lookAt(glm::vec3(0.0f,60.0f,0.1f), glm::vec3(0.0f,0.0f,0.0f), glm::vec3(0.0f,0.0f,-1.0f));
    }
    else if (projection_mode == PROJECTION_FRONT)
    {
        viewMatrix = glm::lookAt(glm::vec3(0.0f,5.0f,60.0f), glm::vec3(0.0f,5.0f,0.0f), glm::vec3(0.0f,1.0f,0.0f));
    }
    else if (projection_mode == PROJECTION_SIDE)
    {
        viewMatrix = glm::lookAt(glm::vec3(60.0f,5.0f,0.0f), glm::vec3(0.0f,5.0f,0.0f), glm::vec3(0.0f,1.0f,0.0f));
    }
    else if (projection_mode == PROJECTION_ISOMETRIC ||
             projection_mode == PROJECTION_DIMETRIC ||
             projection_mode == PROJECTION_TRIMETRIC)
    {
        viewMatrix = glm::lookAt(glm::vec3(60.0f,60.0f,60.0f), glm::vec3(0.0f,0.0f,0.0f), glm::vec3(0.0f,1.0f,0.0f));
    }
    else if (camera_mode == CAMERA_TOP)
    {
        viewMatrix = glm::lookAt(glm::vec3(0.0f, 60.0f, 0.1f),
                                 glm::vec3(0.0f, 0.0f, 0.0f),
                                 glm::vec3(0.0f, 0.0f, -1.0f));
    }
    else if (camera_mode == CAMERA_FOLLOW && num_cars > 0)
    {
        TPrimitiva *car = GetCar(seleccion);
        if (car == NULL) car = cars[0];
        float ang = glm::radians(car->ry);
        glm::vec3 target(car->tx, 1.5f, car->tz);
        glm::vec3 eye(car->tx - 10.0f*sin(ang), 7.0f, car->tz - 10.0f*cos(ang));
        viewMatrix = glm::lookAt(eye, target, glm::vec3(0.0f, 1.0f, 0.0f));
    }
    else
    {
        viewMatrix      = glm::mat4(1.0f);
        rotateMatrix    = glm::make_mat4(view_rotate);
        viewMatrix      = glm::translate(viewMatrix,glm::vec3(view_position[0], view_position[1], view_position[2]));
        viewMatrix      = viewMatrix*rotateMatrix;
        viewMatrix      = glm::scale(viewMatrix,glm::vec3(scale/100.0, scale/100.0, scale/100.0));
    }

    if (camera_mode == CAMERA_MANUAL &&
        projection_mode >= PROJECTION_PLAN && projection_mode <= PROJECTION_TRIMETRIC)
        viewMatrix = viewMatrix * glm::make_mat4(view_rotate);

    glUniform1i(uLuz0Location, gui.light0_enabled);
    glUniform1i(uShadingLocation, shading_mode);
    glUniform1f(uAmbientLocation, ambient_intensity);
    glUniform1i(uTextureEnabledLocation, texture_enabled);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture_id);
    glUniform1i(uTextureLocation, 0);

    glm::vec3 lightPositions[3] = {
        glm::vec3(light0_position[0], light0_position[1], light0_position[2]),
        glm::vec3(light1_position[0], light1_position[1], light1_position[2]),
        glm::vec3(light2_position[0], light2_position[1], light2_position[2])
    };
    for (int i = 0; i < 3; i++)
    {
        glm::vec4 lp = viewMatrix * glm::vec4(lightPositions[i], 1.0f);
        lightPositions[i] = glm::vec3(lp);
    }
    int lightEnabled[3] = {gui.light0_enabled, gui.light1_enabled, light2_enabled};
    float lightIntensity[3] = {gui.light0_intensity, gui.light1_intensity, light2_intensity};
    glUniform3fv(shaderProgram->uniform("u_LightPos"), 3, glm::value_ptr(lightPositions[0]));
    glUniform1iv(shaderProgram->uniform("u_LightEnabled"), 3, lightEnabled);
    glUniform1fv(shaderProgram->uniform("u_LightIntensity"), 3, lightIntensity);

    glm::vec3 materialsAmbient[3] = {glm::vec3(0.20f,0.20f,0.20f), glm::vec3(0.05f,0.20f,0.05f), glm::vec3(0.20f,0.12f,0.05f)};
    glm::vec3 materialsDiffuse[3] = {glm::vec3(0.80f,0.80f,0.80f), glm::vec3(0.20f,0.70f,0.20f), glm::vec3(0.80f,0.35f,0.10f)};
    glm::vec3 materialsSpecular[3]= {glm::vec3(1.0f), glm::vec3(0.30f,0.90f,0.30f), glm::vec3(1.0f,0.70f,0.20f)};
    float shininess[3] = {32.0f, 80.0f, 12.0f};
    glUniform3fv(shaderProgram->uniform("u_MaterialAmbient"), 1, glm::value_ptr(materialsAmbient[material_mode]));
    glUniform3fv(shaderProgram->uniform("u_MaterialDiffuse"), 1, glm::value_ptr(materialsDiffuse[material_mode]));
    glUniform3fv(shaderProgram->uniform("u_MaterialSpecular"), 1, glm::value_ptr(materialsSpecular[material_mode]));
    glUniform1f(shaderProgram->uniform("u_MaterialShininess"), shininess[material_mode]);

    UpdateProjection();
    glUniformMatrix4fv(uVMatrixLocation, 1, GL_FALSE, glm::value_ptr(viewMatrix)); // Para la luz matrix view pero sin escalado!

    // Dibujar carretera y objetos
    RenderObjects(seleccion);

    // Dibujar coches
    RenderCars(seleccion);

    if (axes_enabled)
    {
        glLineWidth(3.0f);
        float axes[6][8];
        const float endpoints[6][3] = {
            {0.0f,0.1f,0.0f},{15.0f,0.1f,0.0f},
            {0.0f,0.1f,0.0f},{0.0f,15.0f,0.0f},
            {0.0f,0.1f,0.0f},{0.0f,0.1f,15.0f}
        };
        for (int i=0;i<6;i++)
        {
            axes[i][0]=endpoints[i][0]; axes[i][1]=endpoints[i][1]; axes[i][2]=endpoints[i][2];
            axes[i][3]=0.0f; axes[i][4]=1.0f; axes[i][5]=0.0f;
            axes[i][6]=0.0f; axes[i][7]=0.0f;
        }
        glUniformMatrix4fv(uMVMatrixLocation,1,GL_FALSE,glm::value_ptr(viewMatrix));
        glVertexAttribPointer(aPositionLocation,3,GL_FLOAT,false,32,axes);
        glVertexAttribPointer(aNormalLocation,3,GL_FLOAT,false,32,&axes[0][3]);
        glVertexAttribPointer(aUVLocation,2,GL_FLOAT,false,32,&axes[0][6]);
        for (int i=0;i<3;i++)
        {
            float color[4];
            if (i==0) {float c[4]={1,0,0,1}; memcpy(color,c,sizeof(c));}
            if (i==1) {float c[4]={0,1,0,1}; memcpy(color,c,sizeof(c));}
            if (i==2) {float c[4]={0,0,1,1}; memcpy(color,c,sizeof(c));}
            glUniform4fv(uColorLocation,1,color);
            glDrawArrays(GL_LINES,i*2,2);
        }
    }

    glutSwapBuffers();
}

// Selecciona un objeto a trav�s del rat�n
void __fastcall TEscena::Pick3D(int mouse_x, int mouse_y)
{
    int vx, vy, vw, vh;
    GLUI_Master.get_viewport_area(&vx, &vy, &vw, &vh);
    int gl_y = vy + vh - (mouse_y - vy);
    if (mouse_x < vx || mouse_x >= vx+vw || mouse_y < vy || mouse_y >= vy+vh)
        return;

    glClear(GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_STENCIL_TEST);
    glStencilMask(0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
    glStencilFunc(GL_ALWAYS, 0, 0xFF);

    for (int i = 0; i < num_cars; i++)
    {
        glStencilFunc(GL_ALWAYS, i+1, 0xFF);
        glStencilMask(0xFF);
        cars[i]->Render(0, false);
    }

    unsigned char id = 0;
    glReadPixels(mouse_x - vx, gl_y - vy, 1, 1, GL_STENCIL_INDEX, GL_UNSIGNED_BYTE, &id);
    glDisable(GL_STENCIL_TEST);

    seleccion = (id >= 1 && id <= num_cars) ? cars[id-1]->ID : 0;
    gui.sel = seleccion;
    glutPostRedisplay();
}

//************************************************************** Construccion del escenario
//
//  El mundo es un cruce de dos calles con cuatro manzanas, centrado en el origen:
//
//                         +Z
//                          |
//          manzana (-,+)   |   manzana (+,+)
//          plaza           |   casas
//        ------------------+------------------  +X
//          manzana (-,-)   |   manzana (+,-)
//          casas           |   parque
//                          |
//
//  La calle principal va a lo largo de Z (x = 0) y la transversal a lo largo de X (z = 0).
//  Las posiciones se indican en unidades de escena; x, z = posicion en el suelo, ry = giro en grados.

// Crea un objeto del catalogo, lo coloca en el suelo en (x, z) y lo anade a la escena
TPrimitiva* __fastcall TEscena::NuevoObjeto(int tipo, float x, float z, float ry, float escala)
{
    TPrimitiva *p = new TPrimitiva(tipo, tipo);
    p->tx = x;
    p->tz = z;
    p->ry = ry;
    p->sx = p->sy = p->sz = escala;
    AddObject(p);
    return p;
}

// Suelo y calzada: calle principal (3 tramos a lo largo de Z) y calle transversal (2 tramos a lo largo de X)
void __fastcall TEscena::CrearTerrenoYVias()
{
    NuevoObjeto(TERRENO_ID, 0.0f, 0.0f);

    // Calle principal: el tramo central cubre el cruce
    for (int i = -1; i <= 1; i++)
        NuevoObjeto(CARRETERA_ID, 0.0f, i * LARGO_TRAMO);

    // Calle transversal: a cada lado del cruce, girada 90 grados
    float x = MEDIA_CALLE + LARGO_TRAMO / 2.0f;
    NuevoObjeto(CARRETERA_ID,  x, 0.0f, 90.0f);
    NuevoObjeto(CARRETERA_ID, -x, 0.0f, 90.0f);
}

// Manzana de casas: dos casas (casaA y casaB) de cara a la calle principal, arboles en el patio
// trasero, una valla en el borde exterior y alguna piedra
void __fastcall TEscena::CrearManzanaCasas(float signoX, float signoZ, int casaA, int casaB)
{
    float cx = signoX * (MEDIA_CALLE + MANZANA_ANCHO / 2.0f);       // Centro de la manzana
    float cz = signoZ * (MEDIA_CALLE + MANZANA_LARGO / 2.0f);
    float giro = (signoX > 0.0f) ? 90.0f : -90.0f;                  // Fachada hacia la calle principal (ajustar si la fachada del modelo mira a otro lado)

    NuevoObjeto(casaA, cx - signoX * 3.0f, cz - 5.0f, giro);
    NuevoObjeto(casaB, cx - signoX * 3.0f, cz + 5.0f, giro);

    for (int i = -1; i <= 1; i++)
        NuevoObjeto(ARBOL_ID, cx + signoX * 5.0f, cz + i * 7.0f);

    for (int i = -2; i <= 2; i++)       // Valla a lo largo del borde exterior
        NuevoObjeto(VALLA_ID, cx + signoX * 7.8f, cz + i * 4.0f, 90.0f);

    NuevoObjeto(PIEDRA_ID, cx + signoX * 4.0f, cz - 3.0f, 30.0f);
    NuevoObjeto(PIEDRA_ID, cx + signoX * 4.5f, cz + 3.5f, 110.0f, 0.8f);
}

// Plaza con la torre del reloj en el centro, cuatro bancos mirandola y arboles en las esquinas
void __fastcall TEscena::CrearManzanaPlaza(float signoX, float signoZ)
{
    float cx = signoX * (MEDIA_CALLE + MANZANA_ANCHO / 2.0f);
    float cz = signoZ * (MEDIA_CALLE + MANZANA_LARGO / 2.0f);

    NuevoObjeto(TORRE_ID, cx, cz);

    NuevoObjeto(BANCO_ID, cx + 4.5f, cz,         90.0f);
    NuevoObjeto(BANCO_ID, cx - 4.5f, cz,        -90.0f);
    NuevoObjeto(BANCO_ID, cx,        cz + 4.5f, 180.0f);
    NuevoObjeto(BANCO_ID, cx,        cz - 4.5f,   0.0f);

    for (int i = -1; i <= 1; i += 2)
        for (int j = -1; j <= 1; j += 2)
            NuevoObjeto(ARBOL_ID, cx + i * 6.0f, cz + j * 7.0f);

    NuevoObjeto(PIEDRA_ID, cx + 6.0f, cz,  45.0f, 1.2f);
    NuevoObjeto(PIEDRA_ID, cx - 6.0f, cz, 200.0f);
}

// Via de tren: el modulo (10 traviesas y 2 railes) se repite a lo largo de Z, de un extremo a otro del suelo.
// Va a X_VIA_TREN, mas alla del final de la calle transversal y de las manzanas, para no atravesar nada.
void __fastcall TEscena::CrearViaTren()
{
    for (int i = 0; i < NUM_MODULOS_TREN; i++)
    {
        float z = -TAM_TERRENO / 2.0f + PASO_TREN * (i + 0.5f);
        NuevoObjeto(TREN_ID, X_VIA_TREN, z);
    }
}

// Parque con la taberna al fondo, el abrevadero delante, un buzon en la esquina del cruce,
// arboles, bancos y piedras
void __fastcall TEscena::CrearManzanaParque(float signoX, float signoZ)
{
    float cx = signoX * (MEDIA_CALLE + MANZANA_ANCHO / 2.0f);
    float cz = signoZ * (MEDIA_CALLE + MANZANA_LARGO / 2.0f);
    float giro = (signoX > 0.0f) ? 90.0f : -90.0f;                  // Fachada hacia la calle principal (ajustar si no coincide)

    NuevoObjeto(TABERNA_ID,    cx + signoX * 3.0f, cz - 3.0f, giro);
    NuevoObjeto(ABREVADERO_ID, cx - signoX * 2.5f, cz + 2.0f, 90.0f);
    NuevoObjeto(BUZON_ID,      signoX * (MEDIA_CALLE + 1.3f), signoZ * (MEDIA_CALLE + 1.3f));   // Esquina del cruce

    // Arboles
    const float arboles[5][2] = { {-5.0f, -8.0f}, {-5.0f, 0.5f}, {-1.0f, 6.5f}, {6.5f, 6.5f}, {7.0f, -8.0f} };
    for (int i = 0; i < 5; i++)
        NuevoObjeto(ARBOL_ID, cx + signoX * arboles[i][0], cz + arboles[i][1], i * 70.0f, 0.9f + 0.1f * (i % 3));

    // Bancos junto a la calle
    NuevoObjeto(BANCO_ID, cx - signoX * 7.0f, cz - 4.0f,  90.0f);
    NuevoObjeto(BANCO_ID, cx - signoX * 7.0f, cz + 3.5f,  90.0f);

    // Piedras
    NuevoObjeto(PIEDRA_ID, cx - signoX * 1.0f, cz - 5.5f,  20.0f);
    NuevoObjeto(PIEDRA_ID, cx + signoX * 2.0f, cz + 4.0f, 140.0f, 0.7f);
    NuevoObjeto(PIEDRA_ID, cx + signoX * 0.5f, cz + 0.5f,  75.0f, 1.3f);
}

// Farolas a ambos lados de las dos calles, a intervalos regulares (sin invadir el cruce)
void __fastcall TEscena::CrearFarolas()
{
    float borde = MEDIA_CALLE + 0.8f;                   // Junto al borde de la calzada
    const float distancias[2] = { 8.0f, 16.0f };

    for (int i = 0; i < 2; i++)
        for (int lado = -1; lado <= 1; lado += 2)
            for (int sentido = -1; sentido <= 1; sentido += 2)
            {
                float d = sentido * distancias[i];
                NuevoObjeto(FAROLA_ID, lado * borde, d);                        // Calle principal (a lo largo de Z)
                NuevoObjeto(FAROLA_ID, d, lado * borde);                        // Calle transversal (a lo largo de X)
            }
}

// Dos copias del vehiculo, cada una en su carril
void __fastcall TEscena::CrearCoches()
{
    TPrimitiva *car1 = new TPrimitiva(1, COCHE_ID);
    TPrimitiva *car2 = new TPrimitiva(2, COCHE_ID);

    car1->tx = -1.75f;
    car1->tz = -12.0f;

    car2->tx = 1.75f;
    car2->tz = 14.0f;
    car2->ry = 180.0f;                  // Va en sentido contrario
    car2->colores[0][0] = 0.1;
    car2->colores[0][1] = 0.4;
    car2->colores[0][2] = 0.9;
    car2->colores[0][3] = 1.0;

    AddCar(car1);
    AddCar(car2);
}

// Crea todo el escenario
void __fastcall TEscena::CrearEscenario()
{
    CrearTerrenoYVias();

    // Las cuatro manzanas del cruce
    CrearManzanaCasas ( 1.0f,  1.0f, CASA_GRANDE_ID, CASA_MEDIANA_ID);
    CrearManzanaPlaza (-1.0f,  1.0f);
    CrearManzanaCasas (-1.0f, -1.0f, CASA_PEQUENA_ID, CASA_MEDIANA_ID);
    CrearManzanaParque( 1.0f, -1.0f);

    CrearViaTren();
    CrearFarolas();
    CrearCoches();
}

//************************************************************** Clase TGui

TGui::TGui()
{
    sel = 1;
    enable_panel2 = 1;
    light0_enabled = 1;
    light1_enabled = 1;
    light0_intensity = 0.8;
    light1_intensity = 0.8;
    memcpy(light0_position, light0_position_c, 4*sizeof(float));
    memcpy(light1_position, light1_position_c, 4*sizeof(float));
    memcpy(light2_position, light2_position_c, 4*sizeof(float));
    camera_mode = CAMERA_MANUAL;
    projection_mode = PROJECTION_PERSPECTIVE_1;
    shading_mode = SHADING_PHONG;
    polygon_mode = POLYGON_SOLID;
    front_ccw = 1;
    material_mode = 0;
    texture_enabled = 0;
    shadow_enabled = 1;
    axes_enabled = 1;
    dragging_scene = false;
    drag_x = 0;
    drag_y = 0;
}

void controlCallback(int control)
{
    gui.ControlCallback(control);
}

void __fastcall TGui::Init(int main_window) {

    /****************************************************/
    /*        C�digo con el interfaz Gr�fico GLUI       */
    /****************************************************/
    printf( "GLUI version: %3.2f\n", GLUI_Master.get_version() );

    window_id = main_window;

    /*** Crea a ventana lateral ***/
    glui = GLUI_Master.create_glui_subwindow( window_id, GLUI_SUBWINDOW_RIGHT );

    // A�ade una separaci�n
    new GLUI_StaticText( glui, "" );

    // A�ade un panel con texto con el valor de la selecci�n
    GLUI_Panel *panel0 = new GLUI_Panel(glui, "Seleccion");
    GLUI_RadioGroup *radioGroup = new GLUI_RadioGroup(panel0, &sel, SEL_ID, controlCallback);
    glui->add_radiobutton_to_group(radioGroup, "NINGUNO");


    glui->add_radiobutton_to_group(radioGroup, "COCHE 1");
    glui->add_radiobutton_to_group(radioGroup, "COCHE 2");


    // A�ade una separaci�n
    new GLUI_StaticText( glui, "" );

    obj_panel = new GLUI_Rollout(glui, "Propiedades", true );

    /***** Control para las propiedades de escena *****/

    new GLUI_Checkbox( obj_panel, "Modo Alambrico", &escena.wireframe, 1, controlCallback );
    glui->add_column_to_panel(obj_panel, true);
    new GLUI_Checkbox( obj_panel, "Culling", &escena.culling, 1, controlCallback );
    new GLUI_Checkbox( obj_panel, "Z Buffer", &escena.z_buffer, 1, controlCallback );
    GLUI_Spinner *red = new GLUI_Spinner(obj_panel, "Color rojo", &escena.car_color[0], CAR_COLOR_ID, controlCallback);
    red->set_float_limits(0.0f, 1.0f);
    GLUI_Spinner *green = new GLUI_Spinner(obj_panel, "Color verde", &escena.car_color[1], CAR_COLOR_ID, controlCallback);
    green->set_float_limits(0.0f, 1.0f);
    GLUI_Spinner *blue = new GLUI_Spinner(obj_panel, "Color azul", &escena.car_color[2], CAR_COLOR_ID, controlCallback);
    blue->set_float_limits(0.0f, 1.0f);

    GLUI_Rollout *camera = new GLUI_Rollout(glui, "Camara y proyeccion", true);
    GLUI_RadioGroup *cameraGroup = new GLUI_RadioGroup(camera, &camera_mode, CAMERA_ID, controlCallback);
    glui->add_radiobutton_to_group(cameraGroup, "Manual");
    glui->add_radiobutton_to_group(cameraGroup, "Aerea");
    glui->add_radiobutton_to_group(cameraGroup, "Seguimiento");

    GLUI_RadioGroup *projectionGroup = new GLUI_RadioGroup(camera, &projection_mode, PROJECTION_ID, controlCallback);
    glui->add_radiobutton_to_group(projectionGroup, "Perspectiva 1 punto");
    glui->add_radiobutton_to_group(projectionGroup, "Perspectiva 2 puntos");
    glui->add_radiobutton_to_group(projectionGroup, "Perspectiva 3 puntos");
    glui->add_radiobutton_to_group(projectionGroup, "Planta");
    glui->add_radiobutton_to_group(projectionGroup, "Alzado");
    glui->add_radiobutton_to_group(projectionGroup, "Perfil");
    glui->add_radiobutton_to_group(projectionGroup, "Isometrica");
    glui->add_radiobutton_to_group(projectionGroup, "Dimetrica");
    glui->add_radiobutton_to_group(projectionGroup, "Trimetrica");
    glui->add_radiobutton_to_group(projectionGroup, "Caballera");
    glui->add_radiobutton_to_group(projectionGroup, "Cabinet");
    glui->add_radiobutton_to_group(projectionGroup, "Oblicua general");
    (new GLUI_Spinner(camera, "Angulo oblicuo", &escena.oblique_angle, OBLIQUE_ID, controlCallback))->set_float_limits(0.0f, 90.0f);
    (new GLUI_Spinner(camera, "Reduccion profundidad", &escena.oblique_reduction, OBLIQUE_ID, controlCallback))->set_float_limits(0.1f, 1.0f);

    GLUI_Rollout *render = new GLUI_Rollout(glui, "Renderizado y sombreado", true);
    GLUI_RadioGroup *modeGroup = new GLUI_RadioGroup(render, &polygon_mode, POLYGON_MODE_ID, controlCallback);
    glui->add_radiobutton_to_group(modeGroup, "Solido");
    glui->add_radiobutton_to_group(modeGroup, "Alambrico");
    glui->add_radiobutton_to_group(modeGroup, "Puntos");
    GLUI_RadioGroup *frontGroup = new GLUI_RadioGroup(render, &front_ccw, FRONT_FACE_ID, controlCallback);
    glui->add_radiobutton_to_group(frontGroup, "Frontal CCW");
    glui->add_radiobutton_to_group(frontGroup, "Frontal CW");
    GLUI_RadioGroup *shadeGroup = new GLUI_RadioGroup(render, &shading_mode, SHADING_ID, controlCallback);
    glui->add_radiobutton_to_group(shadeGroup, "Plano");
    glui->add_radiobutton_to_group(shadeGroup, "Gouraud");
    glui->add_radiobutton_to_group(shadeGroup, "Phong");
    GLUI_RadioGroup *matGroup = new GLUI_RadioGroup(render, &material_mode, MATERIAL_ID, controlCallback);
    glui->add_radiobutton_to_group(matGroup, "Material claro");
    glui->add_radiobutton_to_group(matGroup, "Material verde");
    glui->add_radiobutton_to_group(matGroup, "Material cobre");
    new GLUI_Checkbox(render, "Textura procedimental", &texture_enabled, TEXTURE_ID, controlCallback);
    new GLUI_Checkbox(render, "Sombras", &shadow_enabled, SHADOW_ID, controlCallback);
    new GLUI_Checkbox(render, "Ejes globales", &axes_enabled, AXES_ID, controlCallback);

    /******** A�ade controles para las luces ********/

    // A�ade una separaci�n
    new GLUI_StaticText( glui, "" );

    GLUI_Rollout *roll_lights = new GLUI_Rollout(glui, "Luces", true );

    GLUI_Panel *light0 = new GLUI_Panel( roll_lights, "Luz 1" );
    GLUI_Panel *light1 = new GLUI_Panel( roll_lights, "Luz 2" );

    new GLUI_Checkbox( light0, "Encendida", &light0_enabled, LIGHT0_ENABLED_ID, controlCallback );
    light0_spinner = new GLUI_Spinner( light0, "Intensidad:", &light0_intensity,
                            LIGHT0_INTENSITY_ID, controlCallback );
    light0_spinner->set_float_limits( 0.0, 1.0 );
    GLUI_Scrollbar *sb;
    sb = new GLUI_Scrollbar( light0, "X",GLUI_SCROLL_HORIZONTAL,
                            &escena.light0_position[0],LIGHT0_POSITION_ID,controlCallback);
    sb->set_float_limits(-100,100);
    sb = new GLUI_Scrollbar( light0, "Y",GLUI_SCROLL_HORIZONTAL,
                            &escena.light0_position[1],LIGHT0_POSITION_ID,controlCallback);
    sb->set_float_limits(-100,100);
    sb = new GLUI_Scrollbar( light0, "Z",GLUI_SCROLL_HORIZONTAL,
                            &escena.light0_position[2],LIGHT0_POSITION_ID,controlCallback);
    sb->set_float_limits(-100,100);

    new GLUI_Checkbox( light1, "Encendida", &light1_enabled, LIGHT1_ENABLED_ID, controlCallback );
    light1_spinner = new GLUI_Spinner( light1, "Intensidad:", &light1_intensity,
                            LIGHT1_INTENSITY_ID, controlCallback );
    light1_spinner->set_float_limits( 0.0, 1.0 );
    sb = new GLUI_Scrollbar( light1, "X",GLUI_SCROLL_HORIZONTAL,
                            &escena.light1_position[0],LIGHT1_POSITION_ID,controlCallback);
    sb->set_float_limits(-100,100);
    sb = new GLUI_Scrollbar( light1, "Y",GLUI_SCROLL_HORIZONTAL,
                            &escena.light1_position[1],LIGHT1_POSITION_ID,controlCallback);
    sb->set_float_limits(-100,100);
    sb = new GLUI_Scrollbar( light1, "Z",GLUI_SCROLL_HORIZONTAL,
                            &escena.light1_position[2],LIGHT1_POSITION_ID,controlCallback);
    sb->set_float_limits(-100,100);
    GLUI_Panel *light2 = new GLUI_Panel( roll_lights, "Luz 3" );
    new GLUI_Checkbox( light2, "Encendida", &light2_enabled, LIGHT2_ENABLED_ID, controlCallback );
    (new GLUI_Spinner(light2, "Intensidad:", &light2_intensity, LIGHT2_INTENSITY_ID, controlCallback))->set_float_limits(0.0, 1.0);
    sb = new GLUI_Scrollbar(light2, "X", GLUI_SCROLL_HORIZONTAL, &escena.light2_position[0], LIGHT2_POSITION_ID, controlCallback);
    sb->set_float_limits(-100,100);
    sb = new GLUI_Scrollbar(light2, "Y", GLUI_SCROLL_HORIZONTAL, &escena.light2_position[1], LIGHT2_POSITION_ID, controlCallback);
    sb->set_float_limits(-100,100);
    sb = new GLUI_Scrollbar(light2, "Z", GLUI_SCROLL_HORIZONTAL, &escena.light2_position[2], LIGHT2_POSITION_ID, controlCallback);
    sb->set_float_limits(-100,100);
    (new GLUI_Spinner(roll_lights, "Ambiental:", &escena.ambient_intensity, 0, controlCallback))->set_float_limits(0.0, 1.0);


    // A�ade una separaci�n
    new GLUI_StaticText( glui, "" );

    /***  Rollout de Opciones ***/
    GLUI_Rollout *options = new GLUI_Rollout(glui, "Opciones", false );
    new GLUI_Checkbox( options, "Dibujar Coche", &escena.show_car );
    new GLUI_Checkbox( options, "Dibujar Ruedas", &escena.show_wheels );
    new GLUI_Checkbox( options, "Dibujar Carretera", &escena.show_road );
    new GLUI_Checkbox( options, "Dibujar Objetos", &escena.show_objects );


    /*** Disable/Enable botones ***/
    // A�ade una separaci�n
    new GLUI_StaticText( glui, "" );
    new GLUI_Checkbox( glui, "Permitir Movimiento", &enable_panel2 );
    // A�ade una separaci�n
    new GLUI_StaticText( glui, "" );
    new GLUI_Button( glui, "Resetear Posicion", RESET_ID, controlCallback );

    // A�ade una separaci�n
    new GLUI_StaticText( glui, "" );

    new GLUI_Separator( glui );

     // A�ade una separaci�n
    new GLUI_StaticText( glui, "" );

    new GLUI_StaticText( glui, "  Autor:" );
    new GLUI_StaticText( glui, "  2012-2022 (C) Juan Antonio Puchol  " );

    // A�ade una separaci�n
    new GLUI_StaticText( glui, "" );

    new GLUI_Separator( glui );

    // A�ade una separaci�n
    new GLUI_StaticText( glui, "" );

    /****** A 'quit' button *****/
    new GLUI_Button( glui, "Salir", 0,(GLUI_Update_CB)exit );

    // Crea la subventana inferior
    glui2 = GLUI_Master.create_glui_subwindow( window_id, GLUI_SUBWINDOW_BOTTOM );

    /**** Link windows to GLUI, and register idle callback ******/
    glui->set_main_gfx_window( window_id );
    glui2->set_main_gfx_window( window_id );

    view_rot = new GLUI_Rotation(glui2, "Rotacion Escena", escena.view_rotate );
    view_rot->set_spin( 1.0 );
    new GLUI_Column( glui2, false );
    GLUI_Translation *trans_xy = new GLUI_Translation(glui2, "Traslacion Escena XY", GLUI_TRANSLATION_XY, escena.view_position );
    trans_xy->set_speed( .005 );
    new GLUI_Column( glui2, false );
    GLUI_Translation *trans_x =  new GLUI_Translation(glui2, "Traslacion Escena X", GLUI_TRANSLATION_X, escena.view_position );
    trans_x->set_speed( .005 );
    new GLUI_Column( glui2, false );
    GLUI_Translation *trans_y = new GLUI_Translation( glui2, "Traslacion Escena Y", GLUI_TRANSLATION_Y, &escena.view_position[1] );
    trans_y->set_speed( .005 );
    new GLUI_Column( glui2, false );
    GLUI_Translation *trans_z = new GLUI_Translation( glui2, "Traslacion Escena Z", GLUI_TRANSLATION_Z, &escena.scale );
    trans_z->set_speed( .005 );

    CapturePanelLayout(glui);
}

/**************************************** TGui::ControlCallback() *******************/

void __fastcall TGui::ControlCallback( int control )
{
    switch (control) {
        case LIGHT0_ENABLED_ID: {
            if ( light0_enabled )
                light0_spinner->enable();
            else
                light0_spinner->disable();
            break;
        }
        case LIGHT1_ENABLED_ID: {
            if ( light1_enabled )
                light1_spinner->enable();
            else
                light1_spinner->disable();
            break;
        }
        case LIGHT0_INTENSITY_ID: {

            float v[] = {
                escena.light0_diffuse[0],  escena.light0_diffuse[1],
                escena.light0_diffuse[2],  escena.light0_diffuse[3] };

            v[0] *= light0_intensity;
            v[1] *= light0_intensity;
            v[2] *= light0_intensity;
            break;
        }
        case LIGHT1_INTENSITY_ID: {

            float v[] = {
                escena.light1_diffuse[0],  escena.light1_diffuse[1],
                escena.light1_diffuse[2],  escena.light1_diffuse[3] };

            v[0] *= light1_intensity;
            v[1] *= light1_intensity;
            v[2] *= light1_intensity;
            break;
        }
        case ENABLE_ID: {
            glui2->enable();
            break;
        }
        case DISABLE_ID: {
            glui2->disable();
            break;
        }
        case RESET_ID: {
            memcpy(escena.view_position,view_position_c,3*sizeof(float));
            view_rot->reset();
            escena.scale = 100.0;
            break;
        }
        case SEL_ID: {
            escena.seleccion = sel;
            //GLUI_Master.SetFocus(true);
            glutSetWindow( glui->get_glut_window_id() );
            break;
        }
        case CAMERA_ID:
            escena.camera_mode = camera_mode;
            break;
        case PROJECTION_ID:
            escena.projection_mode = projection_mode;
            break;
        case SHADING_ID:
            escena.shading_mode = shading_mode;
            break;
        case POLYGON_MODE_ID:
            escena.polygon_mode = polygon_mode;
            break;
        case FRONT_FACE_ID:
            escena.front_ccw = (front_ccw == 0);
            break;
        case MATERIAL_ID:
            escena.material_mode = material_mode;
            break;
        case TEXTURE_ID:
            escena.texture_enabled = texture_enabled;
            break;
        case SHADOW_ID:
            escena.shadow_enabled = shadow_enabled;
            break;
        case AXES_ID:
            escena.axes_enabled = axes_enabled;
            break;
        case LIGHT2_ENABLED_ID:
            escena.light2_enabled = light2_enabled;
            break;
        case LIGHT2_INTENSITY_ID:
            escena.light2_intensity = light2_intensity;
            break;
  } // switch
}

/***************************************** TGui::Idle() ***********/

void __fastcall TGui::Idle( void )
{
  /* According to the GLUT specification, the current window is
     undefined during an idle callback.  So we need to explicitly change
     it if necessary */
  if ( glutGetWindow() != window_id )
    glutSetWindow(window_id);

  /*  GLUI_Master.sync_live_all();  -- not needed - nothing to sync in this
                                       application  */
    if (enable_panel2)

        glui2->enable();
    else
        glui2->disable();

  glutPostRedisplay();
}

/**************************************** TGui::reshape() *************/

void __fastcall TGui::Reshape( int xx, int yy )
{
    int x, y, ancho, alto;
    GLUI_Master.get_viewport_area( &x, &y, &ancho, &alto );
    glViewport( x, y, ancho, alto );

    // !!!!! ATENCI�N: comprobar que alto no sea 0, sino divisi�n por 0 !!!!!!
    escena.xy_aspect = (float)ancho / (float)alto;
    escena.UpdateProjection();

    //std::cout << "xy aspect: " << escena.xy_aspect << std::endl;

    glutPostRedisplay();
}

/***************************************** gui::motion() **********/

void __fastcall TGui::Motion(int x, int y )
{
    if (dragging_scene)
    {
        int dx = x - drag_x;
        int dy = y - drag_y;
        if (escena.camera_mode == CAMERA_MANUAL)
        {
            glm::mat4 rotation = glm::make_mat4(escena.view_rotate);
            rotation = glm::rotate(rotation, glm::radians(dx * 0.5f), glm::vec3(0, 1, 0));
            rotation = glm::rotate(rotation, glm::radians(dy * 0.5f), glm::vec3(1, 0, 0));
            memcpy(escena.view_rotate, glm::value_ptr(rotation), 16 * sizeof(float));
        }
        drag_x = x;
        drag_y = y;
    }
    glutPostRedisplay();
}

/***************************************** gui::Mouse() **********/

void __fastcall TGui::Mouse(int button, int button_state, int x, int y )
{
    if (button != GLUT_LEFT_BUTTON)
        return;

    if (button_state == GLUT_DOWN)
    {
        int vx, vy, vw, vh;
        GLUI_Master.get_viewport_area(&vx, &vy, &vw, &vh);
        int glY = glutGet(GLUT_WINDOW_HEIGHT) - y - 1;
        dragging_scene = (x >= vx && x < vx + vw && glY >= vy && glY < vy + vh);
        drag_x = x;
        drag_y = y;
        if (dragging_scene)
            escena.Pick3D(x, y);
    }
    else
    {
        dragging_scene = false;
    }
}

void __fastcall TGui::ScrollOptionsPanel(float notches)
{
    if (glui == NULL || notches == 0.0f || panelControlPositions.empty())
        return;

    bool layoutChanged = false;
    for (size_t i = 0; i < panelControlPositions.size(); i++)
    {
        if (panelControlPositions[i].control->y_abs !=
            panelControlPositions[i].y + panelScrollOffset)
        {
            layoutChanged = true;
            break;
        }
    }
    if (layoutChanged)
        CapturePanelLayout(glui);

    int previousWindow = glutGetWindow();
    int panelWindow = glui->get_glut_window_id();
    glutSetWindow(panelWindow);
    int panelHeight = glutGet(GLUT_WINDOW_HEIGHT);

    int minY = 0;
    int maxY = 0;
    bool hasVisibleControl = false;
    for (size_t i = 0; i < panelControlPositions.size(); i++)
    {
        GLUI_Control *control = panelControlPositions[i].control;
        if (control->hidden)
            continue;
        int y = panelControlPositions[i].y;
        if (!hasVisibleControl || y < minY)
            minY = y;
        if (!hasVisibleControl || y + control->h > maxY)
            maxY = y + control->h;
        hasVisibleControl = true;
    }

    int maxOffset = hasVisibleControl ? maxY - minY - panelHeight + 12 : 0;
    if (maxOffset < 0)
        maxOffset = 0;
    int nextOffset = panelScrollOffset - (int) (notches * 60.0f);
    if (nextOffset < 0)
        nextOffset = 0;
    if (nextOffset > maxOffset)
        nextOffset = maxOffset;

    if (nextOffset != panelScrollOffset)
    {
        panelScrollOffset = nextOffset;
        for (size_t i = 0; i < panelControlPositions.size(); i++)
            panelControlPositions[i].control->y_abs =
                panelControlPositions[i].y + panelScrollOffset;
        glutPostRedisplay();
    }

    if (previousWindow != 0 && previousWindow != panelWindow)
        glutSetWindow(previousWindow);
}

