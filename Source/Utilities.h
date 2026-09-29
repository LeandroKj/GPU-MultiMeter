#pragma once

#define LOG2_GPU_BUFFER_SIZE (10u)

#define GPU_BUFFER_SIZE ( 1u << LOG2_GPU_BUFFER_SIZE)

#define GPU_BUFFER_SIZE_BYTES ((unsigned int)sizeof(float) * GPU_BUFFER_SIZE)

#define GPU_WARP (32u)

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
