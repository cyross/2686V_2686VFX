// OP24 の声を、いくつかの CPU スレッドで分けて鳴らす (SETTINGS の「CPUスレッド数」, 4.5.0)
//
// シンセ (juce::Synthesiser) が声を 1 つずつ順に鳴らすところ (renderVoices) を、
// 呼んだスレッド (オーディオスレッド) と、ここが持つ働き手のスレッドとで分けて鳴らす。
//
// - 声は空いた者から 1 つずつ取っていく。呼んだスレッドは出力へ直に、働き手は自分の板へ足し、
//   最後に板を出力へ足し合わせる。足す順が変わるので、1 スレッドのときと 1 サンプルずつは一致しない
// - 働き手のスレッドを作る・止めるのはメッセージスレッド (setThreads)。オーディオスレッドは
//   作らない。入れ替えのさなかに来たブロックは、これまでどおり 1 スレッドで鳴らす
// - 1 スレッド (既定) のときは働き手を作らず、これまでと同じに鳴る
//
// OP24 だけのものなので、OP24 のディレクトリに置く。
#pragma once

#include <JuceHeader.h>

#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

class Op24VoiceThreads
{
public:
	Op24VoiceThreads() = default;
	~Op24VoiceThreads() { stopWorkers(); }

	Op24VoiceThreads(const Op24VoiceThreads&) = delete;
	Op24VoiceThreads& operator=(const Op24VoiceThreads&) = delete;

	// このマシンで選べるスレッド数の上限 (論理プロセッサーの数。少なくとも 1)
	static int hardwareThreads()
	{
		return std::max(1, (int)std::thread::hardware_concurrency());
	}

	// 声の数の上限を決めておく (オーディオスレッドで集めるときに取らないように)。メッセージスレッドから呼ぶ
	void reserveVoices(int voices)
	{
		const juce::SpinLock::ScopedLockType guard(m_swap);

		m_jobs.reserve((size_t)std::max(0, voices));
	}

	// 使うスレッド数 (呼んだスレッドを含む) と、1 ブロックの長さの上限。メッセージスレッドから呼ぶ
	void setThreads(int threads, int maxBlock)
	{
		threads = std::clamp(threads, 1, hardwareThreads());
		maxBlock = std::max(1, maxBlock);

		const juce::SpinLock::ScopedLockType guard(m_swap);

		if (threads == (int)m_workers.size() + 1 && maxBlock <= m_maxBlock) return;

		stopWorkers();

		m_maxBlock = maxBlock;

		for (int i = 1; i < threads; ++i) {
			auto w = std::make_unique<Worker>();

			w->board.setSize(2, m_maxBlock);
			m_workers.push_back(std::move(w));
		}

		m_quit = false;

		for (auto& w : m_workers) w->thread = std::thread([this, worker = w.get()] { run(*worker); });
	}

	// いま働いているスレッド数 (呼んだスレッドを含む)
	int threads() const { return (int)m_workers.size() + 1; }

	// 声を分けて鳴らす。鳴らしたら true。働き手が無い・入れ替え中・板に収まらないときは false
	// (呼んだ側がこれまでどおり 1 スレッドで鳴らす)。
	// onCaller(voice) が true の声 (GPU で鳴らす声など) は、分けずに呼んだスレッドで先に鳴らす
	template <class OnCaller>
	bool render(juce::OwnedArray<juce::SynthesiserVoice>& voices, juce::AudioBuffer<float>& out,
		int startSample, int numSamples, OnCaller&& onCaller)
	{
		const juce::SpinLock::ScopedTryLockType guard(m_swap);

		if (!guard.isLocked() || m_workers.empty() || numSamples > m_maxBlock || out.getNumChannels() < 2) return false;

		// 分ける声を集める。鳴っていない声は回さない
		m_jobs.clear();

		for (auto* v : voices) {
			if (!v->isVoiceActive()) continue;

			if (onCaller(v) || m_jobs.size() >= m_jobs.capacity()) v->renderNextBlock(out, startSample, numSamples);
			else m_jobs.push_back(v);
		}

		// 分けるほどの声が無ければ、呼んだスレッドで鳴らす
		if (m_jobs.size() <= 1) {
			for (auto* v : m_jobs) v->renderNextBlock(out, startSample, numSamples);

			return true;
		}

		// 働き手を起こす。板はそれぞれが自分で 0 にしてから足す
		m_start = startSample;
		m_count = numSamples;
		m_next.store(0, std::memory_order_relaxed);
		m_busy.store((int)m_workers.size(), std::memory_order_relaxed);

		{
			std::lock_guard<std::mutex> lock(m_mutex);
			++m_generation;
		}
		m_wake.notify_all();

		// 呼んだスレッドも、空いた声を取って出力へ直に足す
		takeVoices(out, startSample);

		// 働き手が鳴らし終えるのを待つ。ブロックは短いので、譲りながら回って待つ
		while (m_busy.load(std::memory_order_acquire) > 0) std::this_thread::yield();

		for (auto& w : m_workers) {
			for (int ch = 0; ch < 2; ++ch) out.addFrom(ch, startSample, w->board, ch, startSample, numSamples);
		}

		return true;
	}

private:
	struct Worker
	{
		std::thread thread;
		juce::AudioBuffer<float> board;
	};

	std::vector<std::unique_ptr<Worker>> m_workers;
	int m_maxBlock = 0;

	// 入れ替え (メッセージスレッド) と鳴らす (オーディオスレッド) のあいだの鍵
	juce::SpinLock m_swap;

	// 1 ブロックぶんの仕事
	std::vector<juce::SynthesiserVoice*> m_jobs;
	int m_start = 0;
	int m_count = 0;
	std::atomic<int> m_next{ 0 };
	std::atomic<int> m_busy{ 0 };

	// 働き手を起こす合図
	std::mutex m_mutex;
	std::condition_variable m_wake;
	unsigned m_generation = 0;
	bool m_quit = false;

	// 空いた声を 1 つずつ取って鳴らす
	void takeVoices(juce::AudioBuffer<float>& into, int startSample)
	{
		for (;;) {
			const int i = m_next.fetch_add(1, std::memory_order_relaxed);

			if (i >= (int)m_jobs.size()) return;

			m_jobs[(size_t)i]->renderNextBlock(into, startSample, m_count);
		}
	}

	void run(Worker& w)
	{
		// 非正規化数を 0 に寄せる設定は、スレッドごとに要る
		juce::ScopedNoDenormals noDenormals;

		unsigned seen = 0;

		{
			std::lock_guard<std::mutex> lock(m_mutex);
			seen = m_generation;
		}

		for (;;) {
			{
				std::unique_lock<std::mutex> lock(m_mutex);
				m_wake.wait(lock, [&] { return m_quit || m_generation != seen; });

				if (m_quit) return;

				seen = m_generation;
			}

			w.board.clear(m_start, m_count);
			takeVoices(w.board, m_start);

			m_busy.fetch_sub(1, std::memory_order_release);
		}
	}

	// 働き手を止めて片付ける。m_swap を持って呼ぶ (鳴らしているさなかには来ない)
	void stopWorkers()
	{
		{
			std::lock_guard<std::mutex> lock(m_mutex);
			m_quit = true;
		}
		m_wake.notify_all();

		for (auto& w : m_workers) {
			if (w->thread.joinable()) w->thread.join();
		}

		m_workers.clear();
	}
};
