
/****************************************************************************************************

    CarGL (main.cpp)

    Grado en Ingenier�a Multimedia.
    Pr�ctica de Gr�ficos por Computador.
    OpenGL con Shaders.
  ------------------------------------------------------------------------------------------

    CarsGL, 2012 - 2026 (C) Juan Antonio Puchol Garc�a (puchol@dccia.ua.es)

    Changelog:

    Versi�n 1.0 (Noviembre 2012)
        - Versi�n inicial para Code::Blocks 10.05

    Versi�n 1.1 (Noviembre 2012)
        - Arreglado el bug de selecci�n incorrecta debido al panel inferior de controles

    Versi�n 1.2 (Octubre 2013 )
        - Adaptaci�n de la librer�a GLUI a Code::Blocks 12.11 y 13.12

    Versi�n 1.3 (Octubre 2014 )
        - Adaptaci�n de la librer�a GLUI a Code::Blocks 13.12

    Versi�n 2.0 (Octubre 2015 )
        - Adaptaci�n del c�digo empleando Shaders (Modern OpenGL Graphics)

    Versi�n 2.1 (Septiembre 2016 )
        - Modificaci�n de los scrollbars de las luces para manipular la posisi�n (compatible con Code::Blocks 16.01)

    Versi�n 2.2 (Octubre 2022 )
        - Correcci�n de peque�os bugs
        - A�adidos dos edificios de ejemplo (m�todo TEscena::CrearEscena)

    Versi�n 2.3 (Septiembre 2026)
        - Cambio de librer�a de texturas

    Pr�ctica 1 (Noviembre 2026)
        - Escenario con un cruce y cuatro manzanas formado por los objetos modelados en Blender
        - Cat�logo de modelos (Objects.cpp) y carga de los .3ds una sola vez
        - Veh�culo con las ruedas independientes (TPrimitiva::Mover)

    ----------------------------------------------------------------------------------------------------------------

    NOTA:   Para que esta aplicaci�n compile correctamente se necesita tener copiados los
            siguientes archivos desde la carpeta "Para Copiar":

            glut32.dll  -> C:\Windows\system

            Si es un Windows de 32 bits:
            glew32s.lib -> C:\Program Files\CodeBlocks\MinGW\lib
            glew32.lib  -> C:\Program Files\CodeBlocks\MinGW\lib
            libglui32.a -> C:\Program Files\CodeBlocks\MinGW\lib
            glut32.lib  -> C:\Program Files\CodeBlocks\MinGW\lib

            glui.h      -> C:\Program Files\CodeBlocks\MinGW\include\GL
            glut.h      -> C:\Program Files\CodeBlocks\MinGW\include\GL
            glew.h      -> C:\Program Files\CodeBlocks\MinGW\include\GL

            y la carpeta completa
            glm         -> C:\Program Files\CodeBlocks\MinGW\include

            Si es un Windows de 64 bits:
            glew32s.lib -> C:\Program Files (x86)\CodeBlocks\MinGW\lib
            glew32.lib  -> C:\Program Files (x86)\CodeBlocks\MinGW\lib
            libglui32.a -> C:\Program Files (x86)\CodeBlocks\MinGW\lib
            glut32.lib  -> C:\Program Files (x86)\CodeBlocks\MinGW\lib

            glui.h      -> C:\Program Files (x86)\CodeBlocks\MinGW\include\GL
            glut.h      -> C:\Program Files (x86)\CodeBlocks\MinGW\include\GL
            glew.h      -> C:\Program Files (x86)\CodeBlocks\MinGW\include\GL

            y la carpeta completa
            glm         -> C:\Program Files (x86)\CodeBlocks\MinGW\include


            ACLARACI�N:
                Hay varias librer�as libglui32.a en la carpeta "otros"
                - Renombrar libglui32.10.05.a a libglui32.a para usar Code::Blocks 10.05
                - Renombrar libglui32.12.11.a a libglui32.a para usar Code::Blocks 12.11
                - Renombrar libglui32.13.12.a a libglui32.a para usar Code::Blocks 13.12 a 17.12
                - De momento no funciona con la versi�n Code::Blocks 20.03

****************************************************************************************************/

#include "Objects.h"
#include <GL\glui.h>
#include <iostream>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

static const char *MAIN_WINDOW_TITLE = "CarGL - Practica 2 (Graficos por Computador)";

#ifdef _WIN32
static WNDPROC previousWindowProcedure = NULL;

static LRESULT CALLBACK MainWindowProcedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (message == WM_MOUSEWHEEL)
    {
        float notches = static_cast<short>(HIWORD(wParam)) / static_cast<float>(WHEEL_DELTA);
        POINT cursor;
        cursor.x = static_cast<short>(LOWORD(lParam));
        cursor.y = static_cast<short>(HIWORD(lParam));
        ScreenToClient(window, &cursor);

        int vx, vy, vw, vh;
        GLUI_Master.get_viewport_area(&vx, &vy, &vw, &vh);
        RECT client;
        GetClientRect(window, &client);
        int glY = client.bottom - cursor.y - 1;
        if (cursor.x >= vx + vw && cursor.x < client.right &&
            glY >= vy && glY < vy + vh)
        {
            gui.ScrollOptionsPanel(notches);
            return 0;
        }
    }

    return CallWindowProc(previousWindowProcedure, window, message, wParam, lParam);
}

static bool InstallMouseWheelHandler()
{
    HWND window = FindWindowA(NULL, MAIN_WINDOW_TITLE);
    if (window == NULL)
        return false;

    SetLastError(0);
    previousWindowProcedure = reinterpret_cast<WNDPROC>(
        SetWindowLongPtr(window, GWLP_WNDPROC,
                         reinterpret_cast<LONG_PTR>(MainWindowProcedure)));
    return previousWindowProcedure != NULL;
}
#endif

/**************************************** myGlutKeyboard() **********/

void Keyboard(unsigned char Key, int x, int y)
{
    switch(Key)
    {
        case 27:
        case 'q':
        case 'Q':
            exit(0);
            break;

    }

    glutPostRedisplay();
}

/**************************************** mySpecialKey() *************/

static bool moveForward = false;
static bool moveBackward = false;
static bool steerLeft = false;
static bool steerRight = false;
static int lastControlTime = -1;

static void UpdateCarControls()
{
    int currentTime = glutGet(GLUT_ELAPSED_TIME);
    if (lastControlTime < 0)
    {
        lastControlTime = currentTime;
        return;
    }

    int elapsed = currentTime - lastControlTime;
    lastControlTime = currentTime;
    if (elapsed > 100)
        elapsed = 100;
    if (elapsed <= 0)
        return;

    TPrimitiva *car = escena.GetCar(escena.seleccion);
    if (car == NULL)
        return;

    float steps = elapsed / 30.0f;
    bool changed = false;
    if (steerLeft != steerRight)
    {
        float steeringStep = steerLeft ? 5.0f : -5.0f;
        car->direccion = glm::clamp(car->direccion + steeringStep * steps, -35.0f, 35.0f);
        changed = true;
    }

    float movement = (moveForward ? 1.0f : 0.0f) - (moveBackward ? 1.0f : 0.0f);
    if (movement != 0.0f)
    {
        car->Mover(PASO_COCHE * steps * movement);
        changed = true;
    }

    if (changed)
        glutPostRedisplay();
}

static void SpecialKey(int key, int x, int y)
{
    TPrimitiva *car = escena.GetCar(escena.seleccion);

    if (car == NULL)
        return;

    switch (key)
    {
        case GLUT_KEY_UP:
            if (!moveForward)
                car->Mover(PASO_COCHE);
            moveForward = true;
            break;
        case GLUT_KEY_DOWN:
            if (!moveBackward)
                car->Mover(-PASO_COCHE);
            moveBackward = true;
            break;
        case GLUT_KEY_LEFT:
            if (!steerLeft)
                car->direccion = glm::clamp(car->direccion + 5.0f, -35.0f, 35.0f);
            steerLeft = true;
            break;
        case GLUT_KEY_RIGHT:
            if (!steerRight)
                car->direccion = glm::clamp(car->direccion - 5.0f, -35.0f, 35.0f);
            steerRight = true;
            break;
    }

    glutPostRedisplay();
}

static void SpecialKeyUp(int key, int x, int y)
{
    switch (key)
    {
        case GLUT_KEY_UP:    moveForward = false;  break;
        case GLUT_KEY_DOWN:  moveBackward = false; break;
        case GLUT_KEY_LEFT:  steerLeft = false;     break;
        case GLUT_KEY_RIGHT: steerRight = false;    break;
        default: return;
    }
    glutPostRedisplay();
}

/***************************************** myGlutMenu() ***********/

void Menu( int value )
{
  Keyboard( value, 0, 0 );
}

void Mouse(int button, int button_state, int x, int y )
{
    gui.Mouse(button, button_state, x, y);
}

void Render()
{
    escena.Render();
}

void Idle()
{
    UpdateCarControls();
    gui.Idle();
}

void Reshape(int x, int y){
    gui.Reshape(x, y);
}

void Motion(int x, int y){
    gui.Motion(x, y);
}

/**************************************** main() ********************/

int main(int argc, char* argv[])
{
    // Inicializa GLUT and crea la ventana principal
    glutInit(&argc, argv);
    glutInitDisplayMode( GLUT_RGBA | GLUT_DOUBLE | GLUT_DEPTH | GLUT_STENCIL | GLUT_MULTISAMPLE );
    glutInitWindowPosition( 10, 10 );
    glutInitWindowSize( 1200, 800 );

    int main_window = glutCreateWindow( MAIN_WINDOW_TITLE );

    // Inicializa los valores de OpenGL para esta Aplicaci�n
    escena.InitGL();
    gui.Init(main_window);
#ifdef _WIN32
    if (!InstallMouseWheelHandler())
        std::cerr << "ERROR: no se pudo habilitar el desplazamiento del panel de opciones." << std::endl;
#endif

    glutDisplayFunc( Render );
    GLUI_Master.set_glutReshapeFunc( Reshape );
    GLUI_Master.set_glutKeyboardFunc( Keyboard );
    GLUI_Master.set_glutSpecialFunc( SpecialKey );
    glutSpecialUpFunc( SpecialKeyUp );
    GLUI_Master.set_glutMouseFunc( Mouse );
    glutMotionFunc( Motion );

    /**** We register the idle callback with GLUI, *not* with GLUT ****/
    GLUI_Master.set_glutIdleFunc( Idle );

    // Crea el escenario
    escena.CrearEscenario();

    /**** Regular GLUT main loop ****/
    glutMainLoop();

    return EXIT_SUCCESS;
}

