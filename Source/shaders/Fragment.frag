#version 430 core

uniform float u_Time;

//layout (binding = 2) buffer data3
//{
//  float[] audioBuffer;
//};

void main()
{
    //vec2 st = gl_FragCoord.xy/u_ScreenSize.xy;

    //uint x =  uint(floor(st.x * 512));
    //float value = (1 + audioBuffer[x]) / 2.0;
    //float color = 1;//value;//smoothstep(value - 0.01, value, st.y) - smoothstep(value, 0.01 + value, st.y);
    gl_FragColor = vec4(1.0);
}
