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

layout (binding = 2) buffer twiddles
{
  readonly float twidds[];
};

void main()
{
    vec2 st = (u_NormalizationMatrix * vec3(gl_FragCoord.x, gl_FragCoord.y, 1.0)).xy;

    uint x =  uint(floor(st.x * 512));
    float value = (buffers[2][x] + 1.0) / 2.0;
    float peakValue = (feats[uint(floor(st.x * feats.length()))] + 1.0) / 2.0;
    float twidValue = (twidds[x] + 1.0) / 2.0;
    float r = (smoothstep(value - 0.01, value, st.y) - smoothstep(value, 0.01 + value, st.y));
    float g = (smoothstep(peakValue - 0.01, peakValue, st.y) - smoothstep(peakValue, 0.01 + peakValue, st.y));
    float b = (smoothstep(twidValue - 0.01, twidValue, st.y) - smoothstep(twidValue, 0.01 + twidValue, st.y));
    gl_FragColor = vec4(r, g, b, 1.0);

}
