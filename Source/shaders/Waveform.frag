#version 430 core

uniform float u_Time;
uniform mat3 u_NormalizationMatrix;

layout (binding = 0) buffer audio
{
  readonly float[] audioBuffer;
};

layout (binding = 1) buffer features
{
  float extractedFeatures[];
};

void main()
{
    vec2 st = (u_NormalizationMatrix * vec3(gl_FragCoord.x, gl_FragCoord.y, 1.0)).xy;

    uint x =  uint(floor(st.x * 512));
    float value = (1 + audioBuffer[x]) * 0.5;
    float color = (smoothstep(value - 0.01, value, st.y) - smoothstep(value, 0.01 + value, st.y));
    gl_FragColor = vec4(vec3(color), 1.0);

    //debug
    //gl_FragColor = vec4(st.x, st.y, 0.0, 1.0);
    float linex = 0.5;
    float toll = 0.002;
    //if (abs(st.x - linex) < toll || abs(st.y - linex) < toll) {gl_FragColor = vec4(1.0);}

}
