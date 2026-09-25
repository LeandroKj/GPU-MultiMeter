#version 430 core
#pragma MultiMeter

uniform float u_Time;
uniform mat3 u_NormalizationMatrix;

layout (std430, binding = 0) buffer audio
{
  float buffers[][2][GPU_BUFFER_SIZE];
};

layout (std430, binding = 1) buffer features
{
  readonly float feats[];
};

layout (std430, binding = 2) buffer twiddles
{
  readonly double twidds[];
};

void main()
{
    vec2 st = (u_NormalizationMatrix * vec3(gl_FragCoord.x, gl_FragCoord.y, 1.0)).xy;


    uint x =  uint(floor(st.x * GPU_BUFFER_SIZE));
    float normF = pow(2, 4 + st.x * (14.29 - 4)) / 24000;
    float bin = normF * GPU_BUFFER_SIZE / 2;
    uint bin1 = uint(floor(bin));
    uint bin2 = uint(ceil(bin));
    //gl_FragColor = vec4(buffers[1][bin1]); return;
    //float fftMag = (bin2-bin) * buffers[1][bin1]  + (bin-bin1) * buffers[1][bin2];
    float valueL = (1 + buffers[1][0][x]) / 2.0;
    float valueR = (1 + buffers[1][1][x]) / 2.0;

    //Per mostrare la fft serve calcolare la magnitudine dei vec2 salvati nel binding 3
    float peakValue = (feats[uint(floor(st.x * feats.length()))] + 1.0) / 2.0;
    float twidValue = float((twidds[x] + 1.0) / 2.0);
    float r = (smoothstep(valueL - 0.01, valueL, st.y) - smoothstep(valueL, 0.01 + valueL, st.y));
    float g = (smoothstep(valueR - 0.01, valueR, st.y) - smoothstep(valueR, 0.01 + valueR, st.y));//float(x % 50 == 0);//(smoothstep(peakValue - 0.01, peakValue, st.y) - smoothstep(peakValue, 0.01 + peakValue, st.y));
    float b = 0;//(smoothstep(twidValue - 0.01, twidValue, st.y) - smoothstep(twidValue, 0.01 + twidValue, st.y));
    gl_FragColor = vec4(r, g, b, 1.0);

}
