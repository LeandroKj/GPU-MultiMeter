#version 430 core
#define GPU_BUFFER_SIZE 512

uniform float u_Time;
uniform mat3 u_NormalizationMatrix;

layout (binding = 0) buffer audio
{
  float buffers[][GPU_BUFFER_SIZE];
};

layout (binding = 1) buffer features
{
  readonly float feats[];
};

void main()
{
    vec2 st = (u_NormalizationMatrix * vec3(gl_FragCoord.x, gl_FragCoord.y, 1.0)).xy;

    uint x =  uint(floor(st.x * 512));
    float value = (buffers[2][x] + 1.0) / 2.0;
    float peakValue = (feats[uint(floor(st.x * feats.length()))] + 1.0) / 2.0;
    float r = (smoothstep(value - 0.01, value, st.y) - smoothstep(value, 0.01 + value, st.y));
    float g = (smoothstep(peakValue - 0.01, peakValue, st.y) - smoothstep(peakValue, 0.01 + peakValue, st.y));
    gl_FragColor = vec4(r, g, 0.0, 1.0);

    //debug
    //gl_FragColor = vec4(st.x, st.y, 0.0, 1.0);
    float linex = 0.5;
    float toll = 0.002;
    //if (abs(st.x - linex) < toll || abs(st.y - linex) < toll) {gl_FragColor = vec4(1.0);}

}
