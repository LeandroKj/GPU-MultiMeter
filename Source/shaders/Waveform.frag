#version 430 core
#pragma MultiMeter

layout (std430, binding = 0) buffer audio
{
  readonly float audioBuffer[][2 * GPU_BUFFER_SIZE];
};

uniform float u_Time;
uniform mat3 u_NormalizationMatrix;

float drawSample(float value, vec2 context)
{
    return (smoothstep(value - 0.0001, value, context.y) - smoothstep(value, 0.0001 + value, context.y));
}

void main()
{

    vec2 st = (u_NormalizationMatrix * vec3(gl_FragCoord.x, gl_FragCoord.y, 1.0)).xy;
    uint x =  uint(floor(st.x * 2 * GPU_BUFFER_SIZE));
    //vec2 samples = (vec2(audioBuffer[0][0][x], audioBuffer[0][1][x]) + 1) * 0.5;
    float value = (1 + audioBuffer[0][x]) * 0.5;
    float color = smoothstep(value - 0.003, value, st.y) - smoothstep(value, 0.003 + value, st.y);//drawSample(samples.x, vec2(st.x, (st.y - 0.5) * 2.0)) + drawSample(samples.y, st * vec2(1.0, 2.0));
    gl_FragColor = vec4(vec3(color), 1.0);

    //debug
    //gl_FragColor = vec4(st.x, st.y, 0.0, 1.0);
    float linex = 0.5;
    float toll = 0.002;
    //if (abs(st.x - linex) < toll || abs(st.y - linex) < toll) {gl_FragColor = vec4(1.0);}

}
