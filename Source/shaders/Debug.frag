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


    uint x =  uint(floor(st.x * 2 * GPU_BUFFER_SIZE));
    uint i = x % GPU_BUFFER_SIZE;
    float fchan = 0.0;
    float normF = pow(2, 4 + modf(st.x * 2, fchan) * (14.29 - 4)) / 24000;
    uint ch = uint(fchan);
    float bin = normF * GPU_BUFFER_SIZE / 2;
    uint bin1 = uint(floor(bin));
    uint bin2 = uint(ceil(bin));
    //gl_FragColor = vec4(buffers[1][bin1]); return;
    float fftMag = (bin2-bin) * buffers[2][ch][bin1]  + (bin-bin1) * buffers[2][ch][bin2];
    fftMag = (1 + fftMag ) / 2.0;
    float value = (1 + buffers[1][ch][i]) * 0.5;

    //Per mostrare la fft serve calcolare la magnitudine dei vec2 salvati nel binding 3
    float peakValue = (feats[uint(floor(st.x * feats.length()))] + 1.0) / 2.0;
    float twidValue = float((twidds[x] + 1.0) / 2.0);
    float r = 0;//(smoothstep(value - 0.01, value, st.y) - smoothstep(value, 0.01 + value, st.y));
    float g = 0;//(smoothstep(peakValue - 0.01, peakValue, st.y) - smoothstep(peakValue, 0.01 + peakValue, st.y));
    float b = (smoothstep(fftMag - 0.01, fftMag, st.y) - smoothstep(fftMag, 0.01 + fftMag, st.y));
    gl_FragColor = vec4(r, g, b, 1.0);

}
