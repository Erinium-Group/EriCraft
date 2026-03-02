#pragma once

// Windows stub for ShutdownManager (originally a PS3/PSVita-specific class).
// On Windows, thread lifecycle is controlled by other flags (con->running, m_streamOpen, etc.).
// ShouldRun() always returns true so the existing loop conditions handle shutdown.
class ShutdownManager
{
public:
	enum EThreadType
	{
		eEventQueueThreads,
		eConnectionReadThreads,
		eConnectionWriteThreads,
		eRenderChunkUpdateThread,
		ePostProcessThread,
		eServerThread,
		eRunUpdateThread
	};

	static void HasStarted(EThreadType type) {}
	template<typename T>
	static void HasStarted(EThreadType type, T* event) {}
	static bool ShouldRun(EThreadType type) { return true; }
	static void HasFinished(EThreadType type) {}
};
