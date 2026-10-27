#pragma once

constexpr unsigned int LOG2_GPU_BUFFER_SIZE = 10u;

constexpr unsigned int GPU_BUFFER_SIZE = 1u << LOG2_GPU_BUFFER_SIZE;

constexpr unsigned int GPU_BUFFER_SIZE_BYTES = sizeof(float) * GPU_BUFFER_SIZE;

constexpr unsigned int GPU_WARP = 32u;

constexpr unsigned int GRID_WIDTH =		25 * 32u;
constexpr unsigned int GRID_HEIGHT =	25 * 32u;

constexpr double PI = 3.141592653589793115997963468544185161590576171875;

constexpr float FPS = 60.0f;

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

/*
Migliorie
    Impianto dei file
    Meter FPS
    Release Time di RMS e Spettrogramma
    Component doppio spettrogramma bms - fftdisplayer
    Parametri RD: f, k, velocità della reazione
    Parametro RT
    Applicare una curva di ponderazione all'fft in modo che rappresenti meglio la percezione umana
    Controllare che JUCE_NON_COPYABLE_WITH_LEAK_DETECTOR sia ovunque
    Non c'è bisogno di parsare e compilare vertex.vert ogni volta, tanto è sempre lo stesso. Andrebbe usato come caso speciale
    Chiamare tutti i file con i nomi corretti e riorganizzare i file magari(?)
    Mettere const in tutte le funzioni che lo permettono
    SLEGARE IL MESSAGE THREAD DALLA COPIA DI BUFFER SU GPU PERCHè QUANDO IL MESSAGE THREAD è IMPEGNATO LA GRAFICA NON SI AGGIORNA CON IL NUOVO BUFFER 
    Il nome del lock in SharedOpenGLContextManager dovrebbe essere diverso per ogni istanza del plugin, trova il modo di renderlo univoco altrimenti le diverse istanze del plugin si bloccano a vicenda
*/
