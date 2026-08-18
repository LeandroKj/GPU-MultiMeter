#version 430 core

uniform sampler2D u_Texture;
uniform float u_Time;
uniform bool u_shouldUpdate;
uniform vec2 u_ScreenSize;
in vec2 v_TexCoord;

layout (binding = 0) buffer data
{
  uint values[];
};

layout (binding = 1) buffer data2
{
  uint gridInfo[];
};

layout (binding = 2) buffer data3
{
  float test;
};

void main()
{
    vec2 st = gl_FragCoord.xy/u_ScreenSize.xy;

    uint x =  uint(floor(st.x * gridInfo[0]));
    uint y = uint(floor(st.y * gridInfo[1]));
    uint cell_idx = gridInfo[1] * x + y;
    gl_FragColor = vec4(vec3(values[cell_idx] * (1-distance(st, vec2(0.5)))), 1);
    if (st.x < 0.1) {gl_FragColor = vec4(sin(test));}
    //gl_FragColor += smoothstep(29.9, 30, st.x * gridInfo[2]) - smoothstep(30, 30.1, st.x * gridInfo[3]);
}
