#version 430 core

uniform float u_Time;
uniform vec2 u_ScreenSize;

layout (binding = 0) buffer audio
{
  float[] audioBuffer;
};

void main()
{
    vec2 st = gl_FragCoord.xy/u_ScreenSize.xy;

    uint x =  uint(floor(st.x * 512));
    float value = (1 + audioBuffer[x]) / 2.0;
    float color = value;//smoothstep(value - 0.01, value, st.y) - smoothstep(value, 0.01 + value, st.y);
    gl_FragColor = vec4(vec3(color), 1.0);
}
