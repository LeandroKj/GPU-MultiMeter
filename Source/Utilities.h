#pragma once

constexpr unsigned int LOG2_GPU_BUFFER_SIZE = 10u;

constexpr unsigned int GPU_BUFFER_SIZE = 1u << LOG2_GPU_BUFFER_SIZE;

constexpr unsigned int GPU_BUFFER_SIZE_BYTES = sizeof(float) * GPU_BUFFER_SIZE;

constexpr unsigned int GPU_WARP = 32u;

constexpr unsigned int GRID_WIDTH =		512u;
constexpr unsigned int GRID_HEIGHT =	512u;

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
//  #pragma MultiMeter -> espande variabili comuni a tutti e 
//  #pragma SSBO (nome dell'ssbo) 
//  #pragma worksize x y z
//  #pragma compute
// 
// Creare la finestra a se stante per le grafiche
// Applicare una curva di ponderazione all'fft in modo che rappresenti meglio la percezione umana
// Usare le variabili statiche all'interno delle funzioni
//
