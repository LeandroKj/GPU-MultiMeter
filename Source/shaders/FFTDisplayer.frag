#pragma buffersize
#pragma ssbo audio

in vec2 st;

vec3 sty3 = vec3(st.y);

void main()
{
    //uint x =  uint(floor(st.x * GPU_BUFFER_SIZE));
////    float fchan = 0.0;
    uint ch = uint(st.y > 0.5);
    float normF = pow(2, 4 + st.x * (14.29 - 4)) / 24000;
////    uint ch = uint(fchan);
    float bin = normF * GPU_BUFFER_SIZE * 0.5;
    uint bin1 = uint(floor(bin));
    uint bin2 = uint(ceil(bin));
    float fftMag = (bin2-bin) * buffers[1][0][bin1]  + (bin-bin1) * buffers[1][0][bin2];

    vec3 mags = vec3(fftMag);//, fftMag - 0.005, fftMag - 0.010);

    vec3 color = smoothstep(mags - 0.01, mags, sty3);// - smoothstep(mags, 0.01 + mags, sty3);

    gl_FragColor = vec4(color, 1.0);
    //gl_FragColor = vec4(st, 0.0, 1.0);

}
