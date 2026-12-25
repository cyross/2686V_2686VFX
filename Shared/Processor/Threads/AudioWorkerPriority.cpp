#include "./AudioWorkerPriority.h"

#if defined(_WIN32)

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <windows.h>
#include <avrt.h>

#pragma comment(lib, "avrt.lib")

// juce::Thread の startRealtimeThread は、プロセス (DAW) まるごとの優先度まで上げるので使わない
AudioWorkerPriority::AudioWorkerPriority()
{
	DWORD index = 0;

	m_task = AvSetMmThreadCharacteristicsW(L"Pro Audio", &index);

	// 登録できなければ (サービスが止まっているなど)、スレッドの優先度だけを上げる
	if (m_task == nullptr) SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);
}

AudioWorkerPriority::~AudioWorkerPriority()
{
	if (m_task != nullptr) AvRevertMmThreadCharacteristics(m_task);
}

#else

#include <pthread.h>
#include <sched.h>

// 権限が無ければ断られる。そのときはふつうの優先度のまま動く
AudioWorkerPriority::AudioWorkerPriority()
{
	sched_param param{};
	param.sched_priority = sched_get_priority_min(SCHED_RR);

	pthread_setschedparam(pthread_self(), SCHED_RR, &param);
}

AudioWorkerPriority::~AudioWorkerPriority() = default;

#endif
