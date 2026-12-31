// 音を作る働き手のスレッドの優先度 (4.5.0)
//
// 音のスレッドは働き手が鳴らし終えるのを待つ。働き手がふつうの優先度のままだと、PC が混んだ
// ときに働き手だけが後回しにされ、音のスレッドまで遅れる。
#pragma once

// 呼んだスレッドの優先度を、作っているあいだだけ音のスレッド並みに上げる。
// 上げられなければ (権限が無いなど)、ふつうの優先度のまま動く
class AudioWorkerPriority
{
public:
	AudioWorkerPriority();
	~AudioWorkerPriority();

	AudioWorkerPriority(const AudioWorkerPriority&) = delete;
	AudioWorkerPriority& operator=(const AudioWorkerPriority&) = delete;

private:
	// Windows の MMCSS へ登録したときの取っ手
	void* m_task = nullptr;
};
