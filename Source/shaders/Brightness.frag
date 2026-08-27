#version 430 core

uniform float u_Time;
uniform mat3 u_NormalizationMatrix;

layout (binding = 1) buffer features
{
  readonly float rms;
  readonly float envelope;
  readonly uint idx;
};

void main()
{
    vec2 st = (u_NormalizationMatrix * vec3(gl_FragCoord.x, gl_FragCoord.y, 1.0)).xy;

    uint x =  uint(floor(st.x * 512));
    float index = float(x == idx);
    //float value = float(peaks[x]) / 512.0;
    float color = 0;//(smoothstep(value - 0.01, value, st.y) - smoothstep(value, 0.01 + value, st.y));
    gl_FragColor = vec4(index, color, 0.0, 1.0);

    //debug
    //gl_FragColor = vec4(st.x, st.y, 0.0, 1.0);
    float linex = 0.5;
    float toll = 0.002;
    //if (abs(st.x - linex) < toll || abs(st.y - linex) < toll) {gl_FragColor = vec4(1.0);}

}
