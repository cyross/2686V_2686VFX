// SynthBench の簡単な標本採取プロファイラ (Windows だけ)
#include "./BenchProfiler.h"

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <map>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#ifdef _WIN32

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <dbghelp.h>
#include <timeapi.h>

#pragma comment(lib, "dbghelp.lib")
#pragma comment(lib, "winmm.lib")

namespace BenchProfiler
{
	struct Session::Impl
	{
		HANDLE target = nullptr;
		std::thread sampler;
		std::atomic<bool> running{ false };
		std::unordered_map<std::uint64_t, int> hits;
		int total = 0;
	};

	Session::Session() : impl(std::make_unique<Impl>()) {}

	Session::~Session()
	{
		stop();

		if (impl->target != nullptr) CloseHandle(impl->target);
	}

	void Session::start()
	{
		DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &impl->target, THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION, FALSE, 0);

		timeBeginPeriod(1);

		impl->running = true;
		impl->sampler = std::thread([this] {
			while (impl->running)
			{
				if (SuspendThread(impl->target) != (DWORD)-1)
				{
					CONTEXT ctx{};

					ctx.ContextFlags = CONTEXT_CONTROL;

					if (GetThreadContext(impl->target, &ctx))
					{
#if defined(_M_X64)
						++impl->hits[ctx.Rip];
#elif defined(_M_ARM64)
						++impl->hits[ctx.Pc];
#endif
						++impl->total;
					}

					ResumeThread(impl->target);
				}

				Sleep(1);
			}
		});
	}

	void Session::stop()
	{
		if (!impl->running) return;

		impl->running = false;

		if (impl->sampler.joinable()) impl->sampler.join();

		timeEndPeriod(1);
	}

	namespace
	{
		std::string functionAt(HANDLE process, std::uint64_t address)
		{
			alignas(SYMBOL_INFO) char buffer[sizeof(SYMBOL_INFO) + MAX_SYM_NAME];
			auto* symbol = reinterpret_cast<SYMBOL_INFO*>(buffer);

			symbol->SizeOfStruct = sizeof(SYMBOL_INFO);
			symbol->MaxNameLen = MAX_SYM_NAME;

			DWORD64 displacement = 0;

			// いちばん内側のインライン関数
			DWORD inlineContext = 0;
			DWORD frameIndex = 0;

			if (SymQueryInlineTrace(process, address, 0, address, address, &inlineContext, &frameIndex)
				&& SymFromInlineContext(process, address, inlineContext, &displacement, symbol))
				return symbol->Name;

			if (SymFromAddr(process, address, &displacement, symbol)) return symbol->Name;

			return "?";
		}

		std::string lineAt(HANDLE process, std::uint64_t address)
		{
			IMAGEHLP_LINE64 line{};
			DWORD displacement = 0;

			line.SizeOfStruct = sizeof(line);

			if (!SymGetLineFromAddr64(process, address, &displacement, &line)) return "?";

			std::string file = line.FileName;
			const auto slash = file.find_last_of("\\/");

			if (slash != std::string::npos) file = file.substr(slash + 1);

			return file + ":" + std::to_string(line.LineNumber);
		}

		void printTop(const char* title, const std::map<std::string, int>& counts, int total, int top)
		{
			std::vector<std::pair<std::string, int>> sorted(counts.begin(), counts.end());

			std::sort(sorted.begin(), sorted.end(), [](const auto& a, const auto& b) { return a.second > b.second; });

			std::printf("\n%s (標本 %d)\n", title, total);

			for (int i = 0; i < top && i < (int)sorted.size(); ++i)
				std::printf("  %5.1f%%  %s\n", 100.0 * sorted[(size_t)i].second / std::max(1, total), sorted[(size_t)i].first.c_str());
		}
	}

	void Session::report(int top) const
	{
		const HANDLE process = GetCurrentProcess();

		SymSetOptions(SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS | SYMOPT_LOAD_LINES);
		SymInitialize(process, nullptr, TRUE);

		std::map<std::string, int> byFunction;
		std::map<std::string, int> byLine;

		for (const auto& [address, count] : impl->hits)
		{
			byFunction[functionAt(process, address)] += count;
			byLine[lineAt(process, address)] += count;
		}

		SymCleanup(process);

		printTop("関数ごと (インラインは元の関数で数える)", byFunction, impl->total, top);
		printTop("行ごと", byLine, impl->total, top);
	}
}

#else

namespace BenchProfiler
{
	struct Session::Impl {};

	Session::Session() : impl(std::make_unique<Impl>()) {}
	Session::~Session() = default;
	void Session::start() {}
	void Session::stop() {}
	void Session::report(int) const { std::printf("プロファイラは Windows だけ\n"); }
}

#endif
