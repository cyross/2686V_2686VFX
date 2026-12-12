// SynthBench の簡単な標本採取プロファイラ (Windows だけ)。
//
// 測っているスレッドを 1ms ごとに止めて、いま走っている命令の番地を集める。
// 終わったら記号 (PDB) で関数名と行に引き直し、多い順に並べる。
// インライン展開された関数は、展開された先ではなく元の関数の名前で数える。
//
// 記号が要るので、/Zi と /DEBUG を付けて組んだもの (out/p) で使う。
#pragma once

#include <memory>

namespace BenchProfiler
{
	class Session
	{
	public:
		Session();
		~Session();

		// 呼んだスレッドを採取する
		void start();
		void stop();

		// 関数ごと・行ごとに、多い順に top 件
		void report(int top) const;

	private:
		struct Impl;
		std::unique_ptr<Impl> impl;
	};
}
