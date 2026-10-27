#pragma ssbo features
#pragma PI

#define TWO_OVER_PI float(2.0 / PI)

in vec2 st;

void main()
{
    uint ch = uint(st.x > 0.5);
    vec2 rmsNormDB = 1.0 + 20.0 / 90.0 * (log(feats[0])/log(10));
    float brightness = 1.0;//pow(TWO_OVER_PI * asin(feats[1][ch] * 0.5 / feats[0][ch]), 0.3);
    float color = step(st.y, rmsNormDB[ch]) * brightness;

    gl_FragColor = vec4(0.0, color, 0.0, 1.0);//float(color > 0.0));
    //gl_FragColor = vec4(st, 0.0, 1.0);

}

