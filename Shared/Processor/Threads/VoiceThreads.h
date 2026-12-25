// 声を、いくつかの CPU スレッドで分けて鳴らす (SETTINGS の「声を CPU スレッドで分けて鳴らす」, 4.5.0)
//
// シンセ (juce::Synthesiser) が声を 1 つずつ順に鳴らすところ (renderVoices) を、
// 呼んだスレッド (オーディオスレッド) と、ここが持つ働き手のスレッドとで分けて鳴らす。
// どの音源のプラグインでも使う。OP24V で作ったもの (Op24VoiceThreads) を、音源を問わない形にした。
//
// - 声は空いた者から 1 つずつ取っていく。呼んだスレッドは出力へ直に、働き手は自分の板へ足し、
//   最後に板を出力へ足し合わせる。足す順が変わるので、1 スレッドのときと 1 ビットまでは一致しない
//   (差は浮動小数点の丸めの範囲)
// - 働き手のスレッドを作る・止めるのはメッセージスレッド (setThreads)。オーディオスレッドは
//   作らない。入れ替えのさなかに来たブロックは、これまでどおり 1 スレッドで鳴らす
// - 1 スレッド (既定) のときは働き手を作らず、これまでと同じに鳴る
// - 働き手は音のスレッド並みの優先度で動かす (AudioWorkerPriority)
// - 待つのは、声を取りに入った働き手だけ。まだ起きていない働き手は待たず、締め切る
//
// 分けてよいのは、声の描画 (renderNextBlock) が自分の持ち物だけを書くときだけ。
// 声どうしで書き合うもの (全声で 1 つの乱数など) があると、スレッドをまたいで壊れる。
#pragma once

#include <JuceHeader.h>

#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

#include "./AudioWorkerPriority.h"

class VoiceThreads
{
public:
	VoiceThreads() = default;
	~VoiceThreads() { stopWorkers(); }

	VoiceThreads(const VoiceThreads&) = delete;
	VoiceThreads& operator=(const VoiceThreads&) = delete;

	// これより短い区切りは分けない (起こして待つ手間のほうが大きい)。
	// MIDI のイベントでブロックが細かく区切られたときに効く
	static inline constexpr int minSplitSamples = 32;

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

		// 働き手が見た合図の番号は、ここで決めて渡す。スレッドが立ち上がってから読むと、
		// 立ち上がる前に来たブロックの合図を「もう見た」ことにしてしまい、そのブロックを
		// 鳴らさないまま呼んだ側が待ち続ける (OP24V の Op24VoiceThreads にあった取りこぼし)
		unsigned seen = 0;

		{
			std::lock_guard<std::mutex> lock(m_mutex);
			m_quit = false;
			seen = m_generation;
		}

		for (auto& w : m_workers) w->thread = std::thread([this, worker = w.get(), seen] { run(*worker, seen); });
	}

	// いま働いているスレッド数 (呼んだスレッドを含む)
	int threads() const { return (int)m_workers.size() + 1; }

	// 声を分けて鳴らす。鳴らしたら true。働き手が無い・入れ替え中・板に収まらない・区切りが短いときは false
	// (呼んだ側がこれまでどおり 1 スレッドで鳴らす)。
	// onCaller(voice) が true の声は、分けずに呼んだスレッドで先に鳴らす (OP24V の GPU で鳴らす声など)
	template <class OnCaller>
	bool render(juce::OwnedArray<juce::SynthesiserVoice>& voices, juce::AudioBuffer<float>& out,
		int startSample, int numSamples, OnCaller&& onCaller)
	{
		if (numSamples < minSplitSamples) return false;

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

		// 働き手を起こす。板はそれぞれが自分で 0 にしてから足す。
		// ここでは入口が閉まっていて中に誰もいないので、仕事を書き換えてよい
		m_start = startSample;
		m_count = numSamples;
		++m_block;
		m_next.store(0, std::memory_order_relaxed);
		m_gate.store(gateOpen, std::memory_order_release);

		{
			std::lock_guard<std::mutex> lock(m_mutex);
			++m_generation;
		}
		m_wake.notify_all();

		// 呼んだスレッドも、空いた声を取って出力へ直に足す
		takeVoices(out, startSample, [] {});

		// 声はもう残っていないので、入口を閉める。遅れて起きた働き手は入れず、待つこともない。
		// 中にいる働き手が鳴らし終えるのだけを待つ。ブロックは短いので、譲りながら回って待つ
		m_gate.fetch_and(~gateOpen, std::memory_order_acq_rel);

		while (m_gate.load(std::memory_order_acquire) != 0) std::this_thread::yield();

		for (auto& w : m_workers) {
			if (w->usedBlock != m_block) continue;

			for (int ch = 0; ch < 2; ++ch) out.addFrom(ch, startSample, w->board, ch, startSample, numSamples);
		}

		return true;
	}

	// どの声も分けてよいとき
	bool render(juce::OwnedArray<juce::SynthesiserVoice>& voices, juce::AudioBuffer<float>& out,
		int startSample, int numSamples)
	{
		return render(voices, out, startSample, numSamples, [](juce::SynthesiserVoice*) { return false; });
	}

private:
	struct Worker
	{
		std::thread thread;
		juce::AudioBuffer<float> board;

		// 板へ足した最後のブロック (m_block)。今のブロックでなければ、板は出力へ足さない
		std::uint64_t usedBlock = 0;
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
	std::uint64_t m_block = 0;

	// 声を取りに入る入口。いちばん上の桁が立っているあいだだけ入れ、残りの桁で中にいる働き手を数える
	static inline constexpr unsigned gateOpen = 1u << 31;
	std::atomic<unsigned> m_gate{ 0 };

	// 入れたら true。入ったら必ず leave を呼ぶ
	bool enter()
	{
		unsigned gate = m_gate.load(std::memory_order_relaxed);

		while ((gate & gateOpen) != 0) {
			if (m_gate.compare_exchange_weak(gate, gate + 1, std::memory_order_acquire, std::memory_order_relaxed)) return true;
		}

		return false;
	}

	void leave() { m_gate.fetch_sub(1, std::memory_order_release); }

	// 働き手を起こす合図
	std::mutex m_mutex;
	std::condition_variable m_wake;
	unsigned m_generation = 0;
	bool m_quit = false;

	// 空いた声を 1 つずつ取って鳴らす。beforeFirst は、1 つ目を鳴らす前に 1 回だけ呼ぶ
	template <class BeforeFirst>
	void takeVoices(juce::AudioBuffer<float>& into, int startSample, BeforeFirst&& beforeFirst)
	{
		bool first = true;

		for (;;) {
			const int i = m_next.fetch_add(1, std::memory_order_relaxed);

			if (i >= (int)m_jobs.size()) return;

			if (first) beforeFirst();
			first = false;

			m_jobs[(size_t)i]->renderNextBlock(into, startSample, m_count);
		}
	}

	// seen は、働き手を作ったときの合図の番号。これより後の合図で起きる
	void run(Worker& w, unsigned seen)
	{
		// 非正規化数を 0 に寄せる設定は、スレッドごとに要る
		juce::ScopedNoDenormals noDenormals;

		const AudioWorkerPriority priority;

		for (;;) {
			{
				std::unique_lock<std::mutex> lock(m_mutex);
				m_wake.wait(lock, [&] { return m_quit || m_generation != seen; });

				if (m_quit) return;

				seen = m_generation;
			}

			if (!enter()) continue;

			// 遅れて起きると、次のブロックへ入ってからもう一度起きて、同じブロックへ 2 度入ることがある。
			// 板を 0 にするのは、そのブロックで初めて足すときだけ
			takeVoices(w.board, m_start, [&] {
				if (w.usedBlock == m_block) return;

				w.board.clear(m_start, m_count);
				w.usedBlock = m_block;
			});

			leave();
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

// ----------------------------------------------------------------------------
// 環境設定に持つ値 (SETTINGS)。パッチには入れない。マシンの重さに合わせるもので、
// 同じパッチを別の PC で開けば、その PC の設定で鳴る。
//
// 既定は切。切っているあいだは、これまでと同じくオーディオスレッドだけで鳴らす。
// MONO でも分ける (MONO でもユニゾンの声は何声もある)
// ----------------------------------------------------------------------------
struct VoiceThreadsSetting
{
	// 分けて鳴らすか
	bool use = false;

	// 使うスレッド数 (オーディオスレッドを含む)。2 から、このマシンの論理プロセッサーの数まで
	int count = 4;

	// 選べるスレッド数の上限 (このマシンの論理プロセッサーの数が少なければ、そこまで)
	static inline constexpr int countMax = 32;

	// このマシンで選べるスレッド数の上限
	static int countLimit(int hardwareThreads) { return std::clamp(hardwareThreads, 1, countMax); }

	// 実際に使うスレッド数。切っているときは 1
	int threads(int hardwareThreads) const
	{
		return use ? std::clamp(count, 1, countLimit(hardwareThreads)) : 1;
	}

	// 読み込んだ値が選べるものでなければ、選べる範囲へ寄せる
	void clamp(int hardwareThreads)
	{
		count = std::clamp(count, std::min(2, countLimit(hardwareThreads)), countLimit(hardwareThreads));
	}
};
