#pragma once

constexpr unsigned int LOG2_GPU_BUFFER_SIZE = 10u;

constexpr unsigned int GPU_BUFFER_SIZE = 1u << LOG2_GPU_BUFFER_SIZE;

constexpr unsigned int GPU_BUFFER_SIZE_BYTES = sizeof(float) * GPU_BUFFER_SIZE;

constexpr unsigned int GPU_WARP = 32u;

constexpr unsigned int GRID_WIDTH =		512u;
constexpr unsigned int GRID_HEIGHT =	512u;

constexpr double PI = 3.141592653589793115997963468544185161590576171875;

constexpr float FPS = 60.0f;

constexpr auto SHADER_PATH = "../../Source/shaders/";

struct NormalizedCorners
{
    float L;
    float R;
    float U;
    float D;

    NormalizedCorners(float l = 0.0f, float u = 0.0f, float r = 0.0f, float d = 0.0f)
        : L(l)
        , U(u)
        , R(r)
        , D(d)
    {}
};

//Migliorie
// Aggiungere gli SSBO direttamente in bytes invece che in camponi, si fa prima
// Aggiungere pragma:
//  #pragma SSBO (nome dell'ssbo) 
// 
// Creare la finestra a se stante per le grafiche
// Applicare una curva di ponderazione all'fft in modo che rappresenti meglio la percezione umana
// Usare le variabili statiche all'interno delle funzioni
// Controllare che JUCE_NON_COPYABLE_WITH_LEAK_DETECTOR sia ovunque
// Non c'è bisogno di parsare e compilare vertex.vert ogni volta, tanto è sempre lo stesso. Andrebbe usato come caso speciale
