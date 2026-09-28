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

    uint ch = uint(st.x > 0.5);
    vec2 rmsNormDB = 1.0 + 20.0 / 90.0 * (log(feats[0])/log(10));
    float brightness = feats[1][ch] / feats[0][ch];
    float color = step(st.y, rmsNormDB[ch]) * brightness;

    gl_FragColor = vec4(color, 0.0, 0.0, 1.0);

}

