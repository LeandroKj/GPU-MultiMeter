#pragma once

#include <JuceHeader.h>

#define LEA_DEBUG

constexpr unsigned int LOG2_GPU_BUFFER_SIZE = 10u;

constexpr unsigned int GPU_BUFFER_SIZE = 1u << LOG2_GPU_BUFFER_SIZE;

constexpr unsigned int GPU_BUFFER_SIZE_BYTES = sizeof(float) * GPU_BUFFER_SIZE;

constexpr unsigned int GPU_WARP = 32u;
constexpr unsigned int GPU_NUM_WORKGROUPS = GPU_BUFFER_SIZE / GPU_WARP;

constexpr unsigned int GRID_WIDTH =		25 * 32u;
constexpr unsigned int GRID_HEIGHT =	25 * 32u;

constexpr unsigned int MAX_FFT_HISTORY_STORED_BUFFERS = 1u << 9u;
constexpr float INV_MAX_FFT_HISTORY_STORED_BUFFERS = 1.0f / (float)MAX_FFT_HISTORY_STORED_BUFFERS;

constexpr double PI = 3.141592653589793115997963468544185161590576171875;

constexpr float FPS = 60.0f;
constexpr float RT = 0.25f;

const Colour BASECOLOR = Colour::fromRGBA(0, 173, 118, 255);
const Colour BACKGROUNDCOLOR = Colours::aqua;

/*
Migliorie

    COPIARE I FRAGMENT SHADER NEL FILE INTERNO PRIMA DI MANDARE A QUALCUNO I FILE!!!!!!!!!!!!!!!!!

    Parametri RD: f, k, velocità della reazione
    SMUTARE L'AUDIO DEL PLUGIN PROCESSOR
    Parametro RT
    Fare ordine su quali buffer index sono cosa con delle macro in modo da non fare confusione su quale buffer contiene quale stadio
    Aggiungere tacche per capire i dB di rms e fft
    Applicare una curva di ponderazione all'fft in modo che rappresenti meglio la percezione umana
    Controllare che JUCE_NON_COPYABLE_WITH_LEAK_DETECTOR sia ovunque
    Chiamare tutti i file con i nomi corretti e riorganizzare i file magari(?)
    Mettere const in tutte le funzioni che lo permettono
    Togliere tutti i commenti inutili
    Implementare una risposta al cambio di sampling rate anche nelle fragment che usano normF

Problemi per miglioramenti futuri
    Slegarsi dal framework di juce per quanto riguarda OpenGL
        1. Perchè la gestione nativa della sincronizzazione tra message thread e glthread impedisce
            il passaggio di audio alla VRAM quando il message thread è impegnato (ovvero per qualsiasi cosa tipo spostare l'editor,
            ridimensionarlo, aprire una finestra, qualsiasi cosa).
        2. Perchè questo permetterebbe di avere un render loop che gira costantemente (potenzialmente centinaia di fps)
            invece di limitarsi ai 60 fps forniti da juce. Questo permetterebbe di avere GPU_BUFFER_SIZE di 512 o addirittura 128 campioni (da rebufferare per la fft)
    Usare OpenCL o qualche altra API GPGPU per slegare il DSP dalla presenza di una finestra sullo schermo

*/
