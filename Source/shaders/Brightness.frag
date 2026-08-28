#version 430 core
#define GPU_BUFFER_SIZE 512

uniform float u_Time;
uniform mat3 u_NormalizationMatrix;

layout (binding = 0) buffer audio
{
  readonly float audioBuffer[];
};

layout (binding = 1) buffer features
{
  readonly float rms;
  readonly float envelope;
};

layout (binding = 2) buffer processedAudio
{
  readonly float processedBuffer1[GPU_BUFFER_SIZE];
  readonly float processedBuffer2[GPU_BUFFER_SIZE];
  readonly float processedBuffer3[GPU_BUFFER_SIZE];
};


void main()
{
    vec2 st = (u_NormalizationMatrix * vec3(gl_FragCoord.x, gl_FragCoord.y, 1.0)).xy;

    uint x =  uint(floor(st.x * 512));
    float value = (processedBuffer2[x] + 1.0) / 2.0;
    float peakValue = (envelope + 1.0) / 2.0;
    float r = (smoothstep(value - 0.01, value, st.y) - smoothstep(value, 0.01 + value, st.y));
    float g = (smoothstep(peakValue - 0.01, peakValue, st.y) - smoothstep(peakValue, 0.01 + peakValue, st.y));
    gl_FragColor = vec4(r, g, 0.0, 1.0);

    //debug
    //gl_FragColor = vec4(st.x, st.y, 0.0, 1.0);
    float linex = 0.5;
    float toll = 0.002;
    //if (abs(st.x - linex) < toll || abs(st.y - linex) < toll) {gl_FragColor = vec4(1.0);}

}
