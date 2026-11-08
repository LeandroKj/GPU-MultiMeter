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

constexpr double PI = 3.141592653589793115997963468544185161590576171875;

constexpr float FPS = 60.0f;
constexpr float RT = 0.25f;

const Colour BASECOLOR = Colour::fromRGBA(0, 173, 118, 255);
const Colour BACKGROUNDCOLOR = Colours::aqua;

/*
Migliorie
    Component doppio spettrogramma bms - fftdisplayer
    Parametri RD: f, k, velocità della reazione
    SMUTARE L'AUDIO DEL PLUGIN PROCESSOR
    Parametro RT
    Aggiungere tacche per capire i dB di rms e fft
    Applicare una curva di ponderazione all'fft in modo che rappresenti meglio la percezione umana
    Controllare che JUCE_NON_COPYABLE_WITH_LEAK_DETECTOR sia ovunque
    Chiamare tutti i file con i nomi corretti e riorganizzare i file magari(?)
    Mettere const in tutte le funzioni che lo permettono
    Togliere tutti i commenti inutili
*/
