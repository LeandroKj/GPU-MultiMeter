#include "RDSimulation.h"

#include "Utilities.h"
#include "ShaderPreprocessor.h"
#include "ComputeShadersSource.h"

RDSimulator::RDSimulator(AudioProcessorValueTreeState& apvts)
	: valueTree(apvts)
{
	updateJobs[Parameters::nameRDK] = UpdateJob{false, valueTree.getRawParameterValue(Parameters::nameRDK)->load() };
	updateJobs[Parameters::nameRDF] = UpdateJob{false, valueTree.getRawParameterValue(Parameters::nameRDSpeed)->load() };
	updateJobs[Parameters::nameRDSpeed] = UpdateJob{false, getDiffRateFromSpeedParameter(valueTree.getRawParameterValue(Parameters::nameRDSpeed)->load()) };
}

bool RDSimulator::initialize(unsigned int w, unsigned int h)
{
	try
	{
		gridUpdater = std::make_unique<ComputeShaderProgram>(ShaderPreprocessor::parseShader(ComputeSource::GridUpdater));
		gridUpdater->bind();
		gridUpdater->setUniform1ui("u_MagnitudesBufferIndex", 4);
		gridUpdater->setUniform1ui("u_CorrAndSigmaBufferIndex", 2);

		gridInitializer = std::make_unique<ComputeShaderProgram>(ShaderPreprocessor::parseShader(ComputeSource::GridInitializer));
		generateGrid(w, h);

	}
	catch (...)
	{
		return false;
	}

	valueTree.addParameterListener(Parameters::nameRDK, this);
	valueTree.addParameterListener(Parameters::nameRDF, this);
	valueTree.addParameterListener(Parameters::nameRDSpeed, this);

	return true;
}

void RDSimulator::updateGrid()
{
	if (gridUpdater == nullptr) { return; }

	gridUpdater->bind();

	for (auto& [paramID, job] : updateJobs)
	{
		if (job.shouldUpdate.compareAndSetBool(false, true))
		{
			gridUpdater->setUniform1f(paramID, job.value);
		}
	}

	for (int i = 0; i < numIterations; i++)
	{
		gridUpdater->setUniform1ui("u_PingPong", pingpong);
		gridUpdater->dispatchComputation(GRID_WIDTH / GPU_WARP, GRID_HEIGHT,1);
		pingpong = !pingpong;
	}

}

void RDSimulator::releaseResources()
{
	Parameters::removeListenerToAllParameters(valueTree, this);

	gridUpdater.reset();
	gridInitializer.reset();
	gl::glDeleteTextures(1, &gridTex);
}

void RDSimulator::parameterChanged(const String& paramID, float newValue)
{
	if (paramID == Parameters::nameRDSpeed)
	{
		numIterations = jmap(newValue, (float)Parameters::minRDIterationsPerTick, (float)Parameters::maxRDIterationsPerTick);
		newValue = getDiffRateFromSpeedParameter(newValue);
	}

	if (auto job = updateJobs.find(paramID);
		job != updateJobs.end())
	{
		job->second.value = newValue;
		job->second.shouldUpdate.set(true);
	}
}

unsigned int RDSimulator::getNumIterations(float speed)
{
	return jmap(jlimit(0.0f, 1.0f, speed), (float)Parameters::minRDIterationsPerTick, (float)Parameters::maxRDIterationsPerTick);
}

float RDSimulator::getDiffRateFromSpeedParameter(float speed)
{
	return 1.0f - speed;
}


void RDSimulator::generateGrid(unsigned int w, unsigned int h)
{
	using namespace juce::gl;

	//Serve una funzione di memoryManager per fare sta roba
	glCreateTextures(GL_TEXTURE_3D, 1, & gridTex);
	glTextureStorage3D(gridTex, 1, GL_RG32F, w, h, 2);
	glTextureParameteri(gridTex, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTextureParameteri(gridTex, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTextureParameteri(gridTex, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTextureParameteri(gridTex, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glBindImageTexture(0, gridTex, 0, GL_TRUE, 0, GL_READ_WRITE, GL_RG32F);
	glBindTextureUnit(0, gridTex);

	gridInitializer->bind();
	ComputeShaderProgram::dispatchComputation(GRID_WIDTH / GPU_WARP, GRID_HEIGHT,1);

}
