/***************************************************************************************

    CarGL (Objects.h)

    Grado en Ingenier�a Multimedia.
    Pr�ctica de Gr�ficos por Computador.
    OpenGL con Shaders.
  --------------------------------------------------------------------------------------

    2012 - 2026 (C) Juan Antonio Puchol Garc�a (puchol@dccia.ua.es)

****************************************************************************************/

//---------------------------------------------------------------------------
#ifndef ObjectsH
#define ObjectsH
//---------------------------------------------------------------------------

#define GLEW_STATIC

#include "Shader.h"
#include "Program.h"

#include <GL/glui.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

// Identificadores internos de los objetos y el coche.
// Cada tipo de objeto modelado en Blender tiene aqui su identificador y una
// entrada en el catalogo de modelos (ver Objects.cpp: "catalogo").
#define CARRETERA_ID    10      // Calzada (Road.3ds + Lines.3ds, los del profesor)
#define CASA_GRANDE_ID  20      // Casa grande (casaGrande.3ds)
#define CASA_MEDIANA_ID 21      // Casa mediana (casaMediana.3ds)
#define CASA_PEQUENA_ID 22      // Casa diminuta (casaDiminuta.3ds)
#define TORRE_ID        30      // Torre del reloj (TorreReloj.3ds)
#define FAROLA_ID       40      // Farola (Farola.3ds)
#define ARBOL_ID        50      // Arbol (Arbol.3ds)
#define PIEDRA_ID       60      // Piedra (Piedra.3ds)
#define VALLA_ID        70      // Valla (Valla.3ds)
#define BANCO_ID        80      // Banco (banco.3ds)
#define TREN_ID         85      // Vias de tren (ViasTren.3ds)
#define ABREVADERO_ID   100     // Abrevadero (Abrevadero.3ds)
#define BUZON_ID        110     // Buzon (Buzon.3ds)
#define TABERNA_ID      120     // Taberna (Taberna.3ds)
#define TERRENO_ID      90      // Suelo de la escena (se genera por codigo)

#define COCHE_ID	    500     // Vehiculo (carruaje.3ds + RuedaDelantera.3ds + RuedaTrasera.3ds)

// Distancia de avance por paso al mantener pulsadas las flechas.
// Si tu coche va marcha atras al pulsar la flecha arriba, cambia el signo.
#define PASO_COCHE      0.05f

// IDs para los callbacks de TGui
#define LIGHT0_ENABLED_ID    200
#define LIGHT1_ENABLED_ID    201
#define LIGHT0_POSITION_ID   210
#define LIGHT1_POSITION_ID   211
#define LIGHT0_INTENSITY_ID  220
#define LIGHT1_INTENSITY_ID  221


#define ENABLE_ID            300
#define DISABLE_ID           301

#define RESET_ID             400

#define SEL_ID               500

// Datos del formato 3DS (x, y, z, A, B, C, u, v)
#define POSITION_COMPONENT_COUNT    3
#define NORMAL_COMPONENT_COUNT      3
#define UV_COMPONENT_COUNT          2
// C�lculo del stride (3+3+2)*4 = 8*4 = 32
#define STRIDE                      32

// Nombre de los attributes
#define A_POSITION  "a_Position"
#define A_NORMAL    "a_Normal"
#define A_UV        "a_UV"

// Nombre de los uniforms
#define U_PROJECTIONMATRIX      "u_ProjectionMatrix"
#define U_MVMATRIX              "u_MVMatrix"
#define U_VMATRIX               "u_VMatrix"
#define U_COLOR                 "u_Color"
#define U_LUZ0                  "u_Luz0"

// Identificadores de controles nuevos
#define CAMERA_ID               600
#define PROJECTION_ID           601
#define SHADING_ID              602
#define MATERIAL_ID             603
#define FRONT_FACE_ID           604
#define POLYGON_MODE_ID         605
#define OBLIQUE_ID              606
#define SHADOW_ID               607
#define TEXTURE_ID              608
#define AXES_ID                 609
#define STEERING_ID             610
#define CAR_COLOR_ID            611
#define LIGHT2_ENABLED_ID       202
#define LIGHT2_POSITION_ID      212
#define LIGHT2_INTENSITY_ID     222
 
// Modos de camara
#define CAMERA_MANUAL   0
#define CAMERA_TOP      1
#define CAMERA_FOLLOW   2

// Tipos de proyeccion
#define PROJECTION_PERSPECTIVE_1  0
#define PROJECTION_PERSPECTIVE_2  1
#define PROJECTION_PERSPECTIVE_3  2
#define PROJECTION_PLAN           3
#define PROJECTION_FRONT          4
#define PROJECTION_SIDE           5
#define PROJECTION_ISOMETRIC      6
#define PROJECTION_DIMETRIC       7
#define PROJECTION_TRIMETRIC      8
#define PROJECTION_CAVALIER       9
#define PROJECTION_CABINET        10
#define PROJECTION_GENERAL_OBLIQUE 11

// Modos de sombreado y renderizado
#define SHADING_FLAT     0
#define SHADING_GOURAUD  1
#define SHADING_PHONG    2
#define POLYGON_SOLID    0
#define POLYGON_WIRE     1
#define POLYGON_POINTS   2

//************************************************************** Clase TPrimtiva

class TPrimitiva
{
public: // Atributos de la clase
		int ID;				    // DisplayLists del objeto
		int tipo;               // Tipo de Objeto
		float tx,ty,tz; 	    // Posici�n del objeto
		float sx,sy,sz; 	    // Escalado del objeto
		float rx,ry,rz;     	// Rotaci�n del objeto
		float rr;               // Rotaci�n de las ruedas
		float   direccion;        // Angulo de las ruedas delanteras
		float colores[2][4];    // Color RGB y canal Alfa

		float   *modelo0;        // modelo principal (carroceria en los coches)
		int     num_vertices0;   // n�mero de v�rtices

        float   *modelo1;        // modelo secundario (rueda delantera en los coches, NULL si no hay)
		int     num_vertices1;   // n�mero de v�rtices

        float   *modelo2;        // rueda trasera (solo coches)
        int     num_vertices2;   // n�mero de v�rtices

        // Solo para coches: radio de la rueda y posicion de las 4 ruedas
        // (relativa al origen del coche, en unidades de escena)
        float   radioRueda;
        float   posRuedas[4][3];

public: // M�todos
 		TPrimitiva(int DL, int tipo);
        void __fastcall Render(int seleccion, bool reflejo=false);
        void __fastcall Mover(float distancia);     // Avanza (o retrocede si es negativa) y gira las ruedas

private:
        void __fastcall RenderEstatico();           // Objetos del escenario (vias, casas, farolas...)
        void __fastcall RenderCoche();              // Carroceria + 4 ruedas independientes
        void __fastcall Dibujar(float *modelo, int n, const float *color, const glm::mat4 &modelMatrix);
};

//************************************************************** Clase TEscena

class TEscena
{
public: // Atributos de la clase
		int   	seleccion;   	// Objeto seleccionado, 0=ninguno
        int		num_objects;    // N�mero de objetos (excepto coches)
        int     num_cars;       // N�mero de coches

        TPrimitiva  *cars[10];
        TPrimitiva  *objects[100];

        // Handles de los attributes y uniforms
        int aPositionLocation;
        int aNormalLocation;
        int uProjectionMatrixLocation;
        int uMVMatrixLocation;
		int uVMatrixLocation;
		int uColorLocation;
		int uLuz0Location;
		int aUVLocation;
		int uTextureLocation;
		int uTextureEnabledLocation;
		int uShadingLocation;
		int uAmbientLocation;
		int uMaterialLocation;
		int uLightPosLocation;
		int uLightEnabledLocation;
		int uLightIntensityLocation;

		glm::mat4 projectionMatrix; // Almacena la matriz de proyecci�n
        glm::mat4 viewMatrix;       // Almacena la matriz de la vista (c�mara)

		Program  *shaderProgram;    // Almacena el programa de OpenGL (ShaderProgram)

        // Vectores de luces y materiales
        GLfloat light0_ambient[4];
        GLfloat light0_diffuse[4];
        GLfloat light0_specular[4];
        GLfloat light0_position[4];

        GLfloat light1_ambient[4];
        GLfloat light1_diffuse[4];
        GLfloat light1_specular[4];
        GLfloat light1_position[4];

        GLfloat mat_ambient[4];
        GLfloat mat_diffuse[4];
        GLfloat mat_specular[4];
        GLfloat mat_shininess[1];

        float   xy_aspect;
        int     last_x, last_y;

        // live variables usadas por GLUI en TGui
        int     wireframe;
        int     z_buffer;
        int     culling;

        int     show_car;
        int     show_wheels;
        int     show_road;
        int     show_objects;
        int     camera_mode;
        int     projection_mode;
        int     shading_mode;
        int     polygon_mode;
        int     front_ccw;
        int     material_mode;
        int     texture_enabled;
        int     shadow_enabled;
        int     axes_enabled;
        int     light2_enabled;
        float   ambient_intensity;
        float   oblique_angle;
        float   oblique_reduction;
        float   car_color[3];
        float   light2_intensity;
        GLfloat light2_position[4];
        GLuint  texture_id;

        GLfloat view_position[3];
        GLfloat view_rotate[16];
        float   scale;

public: // M�todos
		TEscena();

        void __fastcall InitGL();
		void __fastcall Render();
		void __fastcall RenderCars(bool reflejo=false);
		void __fastcall RenderObjects(bool reflejo=false);

		void __fastcall AddCar(TPrimitiva *car);
		void __fastcall AddObject(TPrimitiva *object);
        void __fastcall CrearEscenario();

        // Construccion del escenario por partes (ver Objects.cpp)
        TPrimitiva* __fastcall NuevoObjeto(int tipo, float x, float z, float ry=0.0f, float escala=1.0f);
        void __fastcall CrearTerrenoYVias();
        void __fastcall CrearManzanaCasas(float signoX, float signoZ, int casaA, int casaB);
        void __fastcall CrearManzanaPlaza(float signoX, float signoZ);
        void __fastcall CrearManzanaParque(float signoX, float signoZ);
        void __fastcall CrearViaTren();
        void __fastcall CrearFarolas();
        void __fastcall CrearCoches();

		TPrimitiva __fastcall *GetCar(int id);

		void __fastcall Pick3D(int mouse_x, int mouse_y);
		void __fastcall UpdateProjection();


};

//************************************************************** Clase TGui

class TGui
{
public:
        int             window_id;

        // live variables usadas por GLUI
        int             sel;
        int             enable_panel2;
        int             light0_enabled;
        int             light1_enabled;
        float           light0_intensity;
        float           light1_intensity;
        float           light0_position[4];
        float           light1_position[4];
        float           light2_position[4];
        int             light2_enabled;
        float           light2_intensity;
        int             camera_mode;
        int             projection_mode;
        int             shading_mode;
        int             polygon_mode;
        int             front_ccw;
        int             material_mode;
        int             texture_enabled;
        int             shadow_enabled;
        int             axes_enabled;

        GLUI            *glui, *glui2;
        GLUI_Spinner    *light0_spinner;
        GLUI_Spinner    *light1_spinner;
        GLUI_RadioGroup *radio;
        GLUI_Panel      *obj_panel;
        GLUI_Rotation   *view_rot;
        bool            dragging_scene;
        int             drag_x;
        int             drag_y;

public:
        TGui();
        void __fastcall Init(int main_window);
        void __fastcall ControlCallback(int control);
        void __fastcall Idle( void );
        void __fastcall Reshape( int x, int y  );
        void __fastcall Motion( int x, int y  );
        void __fastcall Mouse(int button, int button_state, int x, int y );
        void __fastcall ScrollOptionsPanel(float notches);
};

//************************************************************** Variables de clase

extern TEscena  escena;
extern TGui     gui;

#endif
