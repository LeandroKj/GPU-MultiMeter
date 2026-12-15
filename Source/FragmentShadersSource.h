#pragma once

#include <JuceHeader.h>

namespace FragmentSource
{
	const std::string RMS = R"(	
			#pragma ssbo features
			#pragma basecolor

			#define TWO_OVER_PI float(2.0 / PI)

			in vec2 st;

			void main()
			{
				uint ch = uint(st.x * 4);
				vec4 rmsNormDB = vec4(feats[1], feats[5]);
				float brightness = vec4(feats[3], feats[7])[ch];
				float intensity = step(st.y, rmsNormDB[ch]);
				float centriness = 1.0 - pow(2.0 * (abs(fract(st.x * 4.0) - 0.5)), 4.0);

				if (intensity <= 0.0) {discard;}

				gl_FragColor = vec4(u_BaseColor * pow(st.y, 0.3) * brightness * centriness, 1.0);

			}
		)";


	const std::string Grid = R"(
			#pragma grid

			uniform sampler3D gridData;

			uniform uint u_PingPong;

			in vec2 st;

			void main()
			{
				vec2 chem = texture(gridData, vec3(st, 0)).xy;

				float intensity = chem.x / (chem.y + chem.x);

				vec3 deltas = vec3(- 0.1, -0.02, -0.3);
				vec3 coeff = vec3(1.0, 2.0, 30.0);

				vec3 color = sin(coeff * (vec3(intensity) + deltas));

				gl_FragColor = vec4(color, 1.0);

			}
		)";


	const std::string FFTDisplayer = R"(
			#pragma buffersize
			#pragma ssbo audio
			#pragma basecolor

			in vec2 st;

			uniform vec3 basecolor = vec3(0, 173, 118) / vec3(255);

			void main()
			{
				uint ch = uint(st.y > 0.5);
				float normF = pow(2, 4 + st.x * (14.29 - 4)) / 24000;
				float bin = normF * GPU_BUFFER_SIZE * 0.5;
				uint bin1 = uint(floor(bin));
				uint bin2 = uint(ceil(bin));
				float fftMag = mix(buffers[5][0][bin1],  buffers[5][0][bin2], bin - bin1);

				if (st.y > fftMag + 0.01) {discard;}

				float alpha = 1 - smoothstep(fftMag - 0.01, fftMag, st.y);
				float intensity = smoothstep(fftMag - 0.1, fftMag, st.y);

				gl_FragColor = vec4(u_BaseColor * intensity, alpha);

			}
		)";


	const std::string Debug = R"(

			#pragma buffersize
			#pragma ssbo audio
			#pragma ssbo features
			#pragma ssbo twiddles

			in vec2 st;

			void main()
			{
				uint x =  uint(floor(st.x * 2 * GPU_BUFFER_SIZE));
				uint i = x % GPU_BUFFER_SIZE;
			//    float fchan = 0.0;
			//    float normF = pow(2, 4 + modf(st.x * 2, fchan) * (14.29 - 4)) / 24000;
			//    uint ch = uint(fchan);
			//    float bin = normF * GPU_BUFFER_SIZE / 2;
			//    uint bin1 = uint(floor(bin));
			//    uint bin2 = uint(ceil(bin));
			//    //gl_FragColor = vec4(buffers[1][bin1]); return;
			//    float fftMag = (bin2-bin) * buffers[2][ch][bin1]  + (bin-bin1) * buffers[2][ch][bin2];
			//    float value = (1 + buffers[1][ch][i]) * 0.5;

				//Per mostrare la fft serve calcolare la magnitudine dei vec2 salvati nel binding 3
				uint spot = uint(floor(st.x * 2 * feats.length()));
				float peakValue = (feats[spot / 2][spot % 2] + 1.0) / 2.0;
				//float twidValue = float((twidds[x] + 1.0) / 2.0);
				float r = 0;//(smoothstep(value - 0.01, value, st.y) - smoothstep(value, 0.01 + value, st.y));
				float g = (smoothstep(peakValue - 0.01, peakValue, st.y) - smoothstep(peakValue, 0.01 + peakValue, st.y));
				float b = 0;//(smoothstep(fftMag - 0.01, fftMag, st.y) - smoothstep(fftMag, 0.01 + fftMag, st.y));
				gl_FragColor = vec4(r, g, b, 1.0);

			}
		)";


	const std::string Waveform = R"(
			#pragma buffersize
			#pragma ssbo audio
			#pragma ssbo features
			#pragma basecolor

			in vec2 st;

			void main()
			{
				uint x =  uint(floor(st.x * GPU_BUFFER_SIZE));
				uint ch = uint(st.y > 0.5);

				float value = buffers[0][ch][x];
				float placedOnScreen = (value * 0.25) + 0.25 + ch * 0.5;
				float intensity = abs(st.y - placedOnScreen);//smoothstep(placedOnScreen - 0.01, placedOnScreen, st.y) - smoothstep(placedOnScreen, 0.01 + placedOnScreen, st.y);

				if (intensity > 0.01) {discard;}

				gl_FragColor = vec4(u_BaseColor * (1 - abs(value)), 1.0);
			}
		)";


	const std::string Spectrogram = R"(
			#pragma buffersize

			uniform sampler2D spectrodata;

			in vec2 st;

			uniform float u_NormalizedWriteHead;

			void main()
			{

				float normF = pow(2, 4 + st.x * (14.29 - 4)) / 24000;

				vec4 rawspec = texture(spectrodata, vec2(normF, st.y + u_NormalizedWriteHead));

				vec3 color = rawspec.rgb;

				gl_FragColor = vec4(color.rgb, 1.0);

			}
		)";

	const File fragmentShadersDirectory = File::getSpecialLocation(File::SpecialLocationType::userDocumentsDirectory).getChildFile("Lim").getChildFile("GPU Metering Shaders");

	const std::map<const std::string, const std::string&> fragmentFilenames =
	{
		{ "RMS.frag",			RMS },
		{ "Grid.frag",			Grid },
		{ "Waveform.frag",		Waveform },
		{ "FFTDisplayer.frag",	FFTDisplayer },
		{ "Spectrogram.frag",	Spectrogram }
	};
}