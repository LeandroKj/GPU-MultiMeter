#pragma once

namespace ComputeSource
{
	const std::string PartialPeakFinder =			R"(	
			#pragma buffersize
			#pragma worksize 1 1 1

			#pragma ssbo audio
			#pragma ssbo features

			uniform bool u_Init;
			uniform uint u_SrcBufferIndex;
			uniform uint u_AuxBufferIndex;
			uniform uint u_MagnitudeIndex;
			uniform uint u_InverseMagnitudeIndex;

			void main()
			{
				//Servirebbe un'implementazione che sfrutti tutte le 32 invocations del warp
				uint i = gl_GlobalInvocationID.x;
				uint stride = gl_NumWorkGroups.x;
				//
				//	buffers[u_AuxBufferIndex][i] = max(abs(buffers[u_AuxBufferIndex][i]), abs(buffers[u_AuxBufferIndex][i + stride]));
				//
				//	if (i == 0)
				//	{ 
				//		feats[u_MagnitudeIndex] = buffers[u_AuxBufferIndex][0];
				//		feats[u_InverseMagnitudeIndex] = 1.0 / feats[u_MagnitudeIndex];
				//	}
			}
		)";


	const std::string GainApplier =					R"(
			#pragma buffersize
			#pragma worksize GPU_WARP

			#pragma ssbo audio write
			#pragma ssbo features

			uniform uint u_SrcBufferIndex;
			uniform uint u_Src2BufferIndex;
			uniform uint u_DestBufferIndex;
			uniform float u_Gain;
			uniform uint u_FeatureIndex;
			uniform uint u_Type;

			void main()
			{
				uint i = gl_GlobalInvocationID.x;
				uint ch = gl_GlobalInvocationID.y;

				float gain = 1.0;

				if ((u_Type & (1 << 0)) != 0)
				{
					gain *= u_Gain;

				} 
	
				if ((u_Type & (1 << 1)) != 0){

					gain *= feats[u_FeatureIndex][ch];

				}
	
				if ((u_Type & (1 << 2)) != 0){

					gain *= buffers[u_Src2BufferIndex][ch][i];

				}

				if ((u_Type & (1 << 3)) != 0){

					gain /= buffers[u_Src2BufferIndex][ch][i];

				}

				float sum = 0.0;

				if ((u_Type & (1 << 4)) != 0)
				{
					sum += buffers[u_Src2BufferIndex][ch][i];
				}

				buffers[u_DestBufferIndex][ch][i] = buffers[u_SrcBufferIndex][ch][i] * gain + sum;
	
			}
		)";


	const std::string HighPassFilter =				R"(
			#pragma buffersize
			#pragma worksize GPU_WARP

			#pragma ssbo audio write
			#pragma ssbo features write

			uniform uint u_SrcBufferIndex;
			uniform uint u_DestBufferIndex;
			uniform uint u_LastSampleIndex;

			void main()
			{
				uint i = gl_GlobalInvocationID.x;
				uint ch = gl_GlobalInvocationID.y;

				float s = buffers[u_SrcBufferIndex][ch][i];

				float prev;
				if (i==0)
				{
					prev = feats[u_LastSampleIndex][ch];
					feats[u_LastSampleIndex][ch] = buffers[u_SrcBufferIndex][ch][GPU_BUFFER_SIZE - 1];
				} else {
					prev = buffers[u_SrcBufferIndex][ch][i-1];
				}

				buffers[u_DestBufferIndex][ch][i] = s - prev;
	
			}
		)";


	const std::string ButterfliesComputer =			R"(

			#pragma buffersize
			#pragma worksize GPU_WARP

			#pragma ssbo fftaux write
			#pragma ssbo twiddles

			uniform uint u_Stride;

			dvec2 cmul(dvec2 a, dvec2 b) {
				return dvec2(a.x * b.x - a.y * b.y,
							a.x * b.y + a.y * b.x);
			}

			void main()
			{
	
				uint i = gl_GlobalInvocationID.x;
				uint ch = gl_GlobalInvocationID.y;

				i = 2 * u_Stride * (i / u_Stride ) + i % u_Stride;

				uint twiddleIndex = (i % u_Stride) * (GPU_BUFFER_SIZE / (2 * u_Stride));

				//Butterfly
				dvec2 wa1 = cmul(twidds[twiddleIndex], fftAuxBuffer[0][ch][i + u_Stride]);

				fftAuxBuffer[0][ch][i + u_Stride] = fftAuxBuffer[0][ch][i] - wa1;
				fftAuxBuffer[0][ch][i] += wa1;

			}
		)";


	const std::string FFTPreparation =				R"(
			#pragma buffersize
			#pragma PI
			#pragma worksize GPU_WARP

			#pragma ssbo audio
			#pragma ssbo fftaux write

			uniform uint u_SrcBufferIndex;

			uint bitReverse(uint x) {

				x = bitfieldReverse(x);
				x >>= 32 - LOG2_GPU_BUFFER_SIZE;

				return x;
			}

			void main()
			{
				uint i = gl_GlobalInvocationID.x;
				uint ch = gl_GlobalInvocationID.y;

				float phase = 2.0 * PI / float(GPU_BUFFER_SIZE);

				double signal = double(buffers[u_SrcBufferIndex][ch][i]);
				double window =  0.5 * (1.0 - cos(2.0 * PI * float(i) / GPU_BUFFER_SIZE));
				double windowed = signal * window;
				fftAuxBuffer[0][ch][bitReverse(i)] = dvec2(windowed, 0);
			}

		)";


	const std::string BMSComputer =					R"(
			#pragma buffersize
			#pragma PI
			#pragma worksize GPU_WARP

			#pragma ssbo audio write
			#pragma ssbo fftaux write

			uniform uint u_CorrAndSigmaBufferIndex;
			uniform uint u_MagnitudesBufferIndex;

			void main()
			{
				uint i = gl_GlobalInvocationID.x;

				float stx = float(i) / float(GPU_BUFFER_SIZE);
	
				dvec2 fft[2] = { fftAuxBuffer[0][0][i], fftAuxBuffer[0][1][i]};

				vec2 magnitudes = vec2(buffers[u_MagnitudesBufferIndex][0][i], buffers[u_MagnitudesBufferIndex][1][i]);

				float innerProduct = float(fft[0].x * fft[1].x + fft[0].y * fft[1].y);
				
				//correlation
				buffers[u_CorrAndSigmaBufferIndex][0][i] = innerProduct / (magnitudes.x * magnitudes.y);

				//sigma
				float sigma = 0.5 * atan(2 * innerProduct , (pow(magnitudes.x,2) - pow(magnitudes.y,2)));
				buffers[u_CorrAndSigmaBufferIndex][1][i] = sigma;

				//Principal spectral component
				fftAuxBuffer[1][0][i] = fft[0] * cos(sigma) +  fft[1] * sin(sigma);

			}

			)";


	const std::string ComplexMagnitudeComputer =	R"(
			#pragma buffersize
			#pragma worksize GPU_WARP

			#pragma ssbo audio write
			#pragma ssbo fftaux

			uniform uint u_SrcFFTBufferIndex;
			uniform uint u_DestBufferIndex;

			void main()
			{

				uint i = gl_GlobalInvocationID.x;
				uint ch = gl_GlobalInvocationID.y;
				buffers[u_DestBufferIndex][ch][i] = float(length(fftAuxBuffer[u_SrcFFTBufferIndex][ch][i]));

			}
		)";


	const std::string BufferSmoother =	R"(
			#pragma buffersize
			#pragma worksize GPU_WARP

			#pragma ssbo audio write

			uniform uint u_SrcBufferIndex;
			uniform uint u_DestBufferIndex;
			uniform bool u_Linear = false;
			uniform float u_Alpha = 0.9;
			uniform float u_Delta = 0.001;

			void main()
			{

				uint i = gl_GlobalInvocationID.x;
				uint ch = gl_GlobalInvocationID.y;
				
				float oldValue = u_Linear ? buffers[u_DestBufferIndex][ch][i] + u_Delta : buffers[u_DestBufferIndex][ch][i] * u_Alpha;

				buffers[u_DestBufferIndex][ch][i] = max(buffers[u_SrcBufferIndex][ch][i], oldValue);


			}
		)";


	const std::string DBNormaliser = R"(
			#pragma buffersize
			#pragma worksize GPU_WARP

			#pragma ssbo audio write

			uniform uint u_SrcBufferIndex;
			uniform uint u_DestBufferIndex;

			uniform float u_DBFloor;
			uniform float u_DBCeil;

			void main()
			{

				uint i = gl_GlobalInvocationID.x;
				uint ch = gl_GlobalInvocationID.y;
				
				float db = 20.0 * log((1.0 + float(i != 0 && i!= GPU_BUFFER_SIZE - 1)) * buffers[u_SrcBufferIndex][ch][i]  / float(GPU_BUFFER_SIZE)) / log(10.0);
				buffers[u_DestBufferIndex][ch][i] = 1 + (db - u_DBCeil) / (u_DBCeil - u_DBFloor);

			}
		)";


	const std::string BufferSummerStep =			R"(
			#pragma buffersize
			#pragma worksize GPU_WARP

			#pragma ssbo audio write
			#pragma ssbo features write

			uniform uint u_AuxBufferIndex;
			uniform uint u_RMSIndex;
			uniform uint u_Stride;
			uniform bool u_ShouldSmooth = true;
			uniform float u_Alpha = 0.9;

			void main()
			{
				uint i = gl_GlobalInvocationID.x;
				uint ch = gl_GlobalInvocationID.y;

				buffers[u_AuxBufferIndex][ch][i] += buffers[u_AuxBufferIndex][ch][i + u_Stride];

				//Quando è rimasto un solo workgroup, lavora da solo sugli ultimi warp (32) campioni
				if (gl_NumWorkGroups.x == 1)
				{
					for (uint str = 16; str > 0; str = str >> 1)
					{
						//Purtroppo c'è qualche thread che non fa nulla ma ha più senso così rispetto a dispatchare un altra shader
						if (i < str)
						{	
							buffers[u_AuxBufferIndex][ch][i] += buffers[u_AuxBufferIndex][ch][i + str];
						}

						memoryBarrier();
						barrier();
					}

					if (u_ShouldSmooth)
					{
						feats[u_RMSIndex][ch] = max(sqrt(buffers[u_AuxBufferIndex][ch][0]), feats[u_RMSIndex][ch] * u_Alpha);
					}
					else
					{
						feats[u_RMSIndex][ch] = sqrt(buffers[u_AuxBufferIndex][ch][0]);
					}
		
				}
			}
		)";


	const std::string MidSide =						R"(
			#pragma buffersize
			#pragma worksize GPU_WARP

			#pragma ssbo audio write

			uniform uint u_SrcBufferIndex;
			uniform uint u_DestBufferIndex;

			void main()
			{
				uint i = gl_GlobalInvocationID.x;
				int ch = int(gl_GlobalInvocationID.y);

				buffers[u_DestBufferIndex][ch][i] = (buffers[u_SrcBufferIndex][0][i] + (1 - 2 * ch) * buffers[u_SrcBufferIndex][1][i]) * 0.5;

			}
		)";


	const std::string GridUpdater =						R"(
			#pragma buffersize
			#pragma grid
			#pragma PI
			#pragma worksize GPU_WARP
			#pragma rdparamnames

			#pragma ssbo audio

			layout(binding = 0, rg32f) uniform image3D grid;

			uniform float u_TimeStep = 1.0;
			uniform uint u_PingPong;

			uniform uint u_CorrAndSigmaBufferIndex;
			uniform uint u_MagnitudesBufferIndex;

			uniform vec2 diffRates = vec2(1.0, 0.5);

			uniform mat3 weights = mat3(
								0.05,	0.2,	0.05,
								0.2,	-1.0,	0.2,
								0.05,	0.2,	0.05
								);

			vec2 getLaplacians(ivec3 coord)
			{
				vec2 sums = vec2(0.0); 

				for (int x = max(0, coord.x - 1); x <= min(W - 1, coord.x + 1); x++)
				{
					for (int y = max(0, coord.y - 1); y <= min(H - 1, coord.y + 1); y++)
					{
						sums += imageLoad(grid, ivec3(x, y, coord.z)).xy * weights[x - coord.x + 1][y - coord.y + 1];
					}
				}

				return sums;
			}

			void main()
			{

				ivec3 coord = ivec3(gl_GlobalInvocationID.xy, u_PingPong);

				vec2 st = vec2(coord.xy) / vec2(W,H);

				vec2 stFromCenter = st - vec2(0.5, 0.5);

				//uint bin = uint(W * pow(2, 4 + st.x * (14.29 - 4)) / 24000.0);
				//uint bin = uint(float(GPU_BUFFER_SIZE) * 2 * length(stFromCenter));
				uint bin = uint(clamp(float(GPU_BUFFER_SIZE) * pow(2, 4 + 2 * length(stFromCenter) * (14.29 - 4)) / 24000.0, 0, (GPU_BUFFER_SIZE / 2) - 1));

				float sigma = float(abs(atan(stFromCenter.y, stFromCenter.x)  -  (PI - 2 * buffers[u_CorrAndSigmaBufferIndex][1][bin])) < 0.025);

				float fftMag = float(buffers[u_MagnitudesBufferIndex][0][bin] > 0.5);
	
				float draw = sigma * fftMag;

				vec2 a_b = imageLoad(grid, coord).xy + draw;

				float ab2 = a_b[0] * a_b[1] * a_b[1];

				vec2 chem = clamp(a_b + (diffRates * RDSPEED * getLaplacians(coord) + vec2(- ab2, ab2) + vec2(RDF * (1.0 - a_b[0]), - (RDK + RDF) * a_b[1])) * u_TimeStep, vec2(0.0), vec2(1.0));

				imageStore(grid, ivec3(coord.xy, 1 - u_PingPong), vec4(chem, 0, 0));
			}
		)";


	const std::string GridInitializer = R"(
			#pragma grid
			#pragma buffersize
			#pragma worksize GPU_WARP

			layout(binding = 0, rg32f) uniform image3D grid;

			void main()
			{
				ivec2 coord = ivec2(gl_GlobalInvocationID.xy);

				float dist = distance(vec2(W, H) * 0.5, vec2(coord));

				vec4 chem = vec4(1.0, float(dist < 50), 0, 0);

				imageStore(grid, ivec3(coord , 0), chem);
				imageStore(grid, ivec3(coord, 1), vec4(0.0));
			}
		)";


	const std::string SpectrogramTextureUpdater = R"(
			#pragma buffersize
			#pragma worksize GPU_WARP
			#pragma ssbo audio
			#pragma PI

			layout(binding = 1, rgba32f) uniform image2D spectrogram;

			uniform uint u_CorrAndSigmaBufferIndex;
			uniform uint u_MagnitudesBufferIndex;
			uniform uint u_WriteHead;
			uniform float u_Gamma = 1.0;

			void main()
			{
				uint i = gl_GlobalInvocationID.x;
				ivec2 coord = ivec2(int(i), u_WriteHead);
				
				//Algoritmo hsv -> rgb da wikipedia
				float h = 6.0 * (buffers[u_CorrAndSigmaBufferIndex][1][i] * INV_PI + 0.5);
				float s = pow(abs(buffers[u_CorrAndSigmaBufferIndex][0][i]), u_Gamma);
				float v = buffers[u_MagnitudesBufferIndex][0][i];
				float c = s * v;
				float x = c * (1 - abs(mod(h, 2) - 1));

				vec3 rgb;
				
				rgb[(uint(h) + 2) % 3]			= 0;
				rgb[uint((h + 1.0) * 0.5) % 3]	= c;
				rgb[2 - (uint(h) + 1) % 3]		= x;
				
				rgb += v - c;

				imageStore(spectrogram, coord, vec4(rgb, 1.0));
				//imageStore(spectrogram, coord, vec4(vec3(h / 6.0), 1.0));
			}
		)";
}
