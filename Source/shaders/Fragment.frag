#version 430 core

uniform float u_Time;
uniform vec2 u_ScreenSize;

layout (binding = 0) buffer audio
{
  float[] audioBuffer;
};

void main()
{
    vec2 st = gl_FragCoord.xy/u_ScreenSize;

    uint x =  uint(floor(st.x * 512));
    float value = (1 + audioBuffer[x]) / 2.0;
    float color = smoothstep(value - 0.01, value, st.y) - smoothstep(value, 0.01 + value, st.y);
    gl_FragColor = vec4(vec3(color), 1.0);

    float linex = 0.99;
    if (st.x > linex - 0.01 && st.x < linex + 0.01) {gl_FragColor = vec4(1.0);}
    if (st.y > linex - 0.01 && st.y < linex + 0.01) {gl_FragColor = vec4(1.0);}

    //gl_FragColor = vec4(st.x, st.y, 0.0, 1.0);
}
