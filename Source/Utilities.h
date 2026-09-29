#pragma once

constexpr unsigned int LOG2_GPU_BUFFER_SIZE = (10u);

constexpr unsigned int GPU_BUFFER_SIZE = (1u << LOG2_GPU_BUFFER_SIZE);

constexpr unsigned int GPU_BUFFER_SIZE_BYTES = ((unsigned int)sizeof(float)* GPU_BUFFER_SIZE);

constexpr unsigned int GPU_WARP = (32u);

constexpr unsigned int GRID_WIDTH = (5);
constexpr unsigned int GRID_HEIGHT = (5);

//Migliorie
// Aggiungere gli SSBO direttamente in bytes invece che in camponi, si fa prima
// Aggiungere pragma:
// #pragma MultiMeter -> espande variabili comuni a tutti e #version 430 core
// #pragma binding (nome dell'ssbo) 
// #pragma worksize x y z
// 
// 
// 
//
