#version 430 core

uniform float u_Time;
uniform mat3 u_NormalizationMatrix;

layout (std430, binding = 1) buffer features
{
  vec2 feats[];
};

void main()
{
    vec2 st = (u_NormalizationMatrix * vec3(gl_FragCoord.x, gl_FragCoord.y, 1.0)).xy;

    vec2 rmsNormDB = 1.0 + 20.0 / 90.0 * (log(feats[0])/log(10));
    float color = step(st.x, 0.5) * step(st.y, rmsNormDB.x) + step(0.5, st.x) * step(st.y, rmsNormDB.y);

    gl_FragColor = vec4(color, 0.0, 0.0, 1.0);

    //debug
    //gl_FragColor = vec4(st.x, st.y, 0.0, 1.0);
    float linex = 0.5;
    float toll = 0.02;
    //if (abs(st.x - linex) < toll || abs(st.y - linex) < toll) {gl_FragColor = vec4(1.0);}

}

