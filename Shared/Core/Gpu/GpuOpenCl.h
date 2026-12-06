// GPU で音を作るための OpenCL の入口 (4.5.0)
//
// 使えるのは NVIDIA の RTX (compute capability 7.5 以上) を積んだマシンだけ。
// OpenCL.dll はドライバーが入れるものを実行時に読むだけで、リンクはしない。
// そのため NVIDIA の GPU が無いマシンでもプラグインはそのまま読み込め、
// GPU の欄は自動で使えない (Disabled) 扱いになる。開発キット (CUDA Toolkit など) は要らない。
//
// 調べるのは最初に status() を呼んだとき 1 回だけ。どのプラグインのどの音源からも同じものを使う。
#pragma once

#include <JuceHeader.h>

#include <cstdint>

namespace GpuCl
{
	// OpenCL の型 (要る分だけ。ヘッダーを持ち込まずに宣言する)
	using Int = std::int32_t;
	using UInt = std::uint32_t;
	using Bitfield = std::uint64_t;
	using Platform = struct _cl_platform_id*;
	using Device = struct _cl_device_id*;
	using Context = struct _cl_context*;
	using Queue = struct _cl_command_queue*;
	using Program = struct _cl_program*;
	using Kernel = struct _cl_kernel*;
	using Mem = struct _cl_mem*;
	using Event = struct _cl_event*;

	inline constexpr Int success = 0;
	inline constexpr UInt trueValue = 1;
	inline constexpr UInt falseValue = 0;
	inline constexpr Bitfield memReadWrite = 1 << 0;
	inline constexpr Bitfield memReadOnly = 1 << 2;
	inline constexpr Bitfield memAllocHostPtr = 1 << 4;
	inline constexpr Bitfield mapRead = 1 << 0;
	inline constexpr Bitfield mapWrite = 1 << 1;
	inline constexpr Int eventComplete = 0;

#if defined(_WIN32)
#define CY_CL_API __stdcall
#else
#define CY_CL_API
#endif

	// 使う関数の表
	struct Api
	{
		Int(CY_CL_API* getPlatformIDs)(UInt, Platform*, UInt*) = nullptr;
		Int(CY_CL_API* getPlatformInfo)(Platform, UInt, size_t, void*, size_t*) = nullptr;
		Int(CY_CL_API* getDeviceIDs)(Platform, Bitfield, UInt, Device*, UInt*) = nullptr;
		Int(CY_CL_API* getDeviceInfo)(Device, UInt, size_t, void*, size_t*) = nullptr;
		Context(CY_CL_API* createContext)(const intptr_t*, UInt, const Device*, void*, void*, Int*) = nullptr;
		Queue(CY_CL_API* createCommandQueue)(Context, Device, Bitfield, Int*) = nullptr;
		Program(CY_CL_API* createProgramWithSource)(Context, UInt, const char**, const size_t*, Int*) = nullptr;
		Int(CY_CL_API* buildProgram)(Program, UInt, const Device*, const char*, void*, void*) = nullptr;
		Int(CY_CL_API* getProgramBuildInfo)(Program, Device, UInt, size_t, void*, size_t*) = nullptr;
		Kernel(CY_CL_API* createKernel)(Program, const char*, Int*) = nullptr;
		Mem(CY_CL_API* createBuffer)(Context, Bitfield, size_t, void*, Int*) = nullptr;
		Int(CY_CL_API* setKernelArg)(Kernel, UInt, size_t, const void*) = nullptr;
		Int(CY_CL_API* enqueueNDRangeKernel)(Queue, Kernel, UInt, const size_t*, const size_t*, const size_t*, UInt, const Event*, Event*) = nullptr;
		Int(CY_CL_API* enqueueReadBuffer)(Queue, Mem, UInt, size_t, size_t, void*, UInt, const Event*, Event*) = nullptr;
		Int(CY_CL_API* enqueueWriteBuffer)(Queue, Mem, UInt, size_t, size_t, const void*, UInt, const Event*, Event*) = nullptr;
		void*(CY_CL_API* enqueueMapBuffer)(Queue, Mem, UInt, Bitfield, size_t, size_t, UInt, const Event*, Event*, Int*) = nullptr;
		Int(CY_CL_API* enqueueUnmapMemObject)(Queue, Mem, void*, UInt, const Event*, Event*) = nullptr;
		Int(CY_CL_API* flush)(Queue) = nullptr;
		Int(CY_CL_API* finish)(Queue) = nullptr;
		Int(CY_CL_API* waitForEvents)(UInt, const Event*) = nullptr;
		Int(CY_CL_API* getEventInfo)(Event, UInt, size_t, void*, size_t*) = nullptr;
		Int(CY_CL_API* releaseEvent)(Event) = nullptr;
		Int(CY_CL_API* releaseMemObject)(Mem) = nullptr;
		Int(CY_CL_API* releaseKernel)(Kernel) = nullptr;
		Int(CY_CL_API* releaseProgram)(Program) = nullptr;
		Int(CY_CL_API* releaseCommandQueue)(Queue) = nullptr;
		Int(CY_CL_API* releaseContext)(Context) = nullptr;
	};

	// 調べた結果
	struct Status
	{
		// 使えるか。false のときは GPU の欄を切ったまま押せなくする
		bool available = false;

		// 使う GPU の名前 (例: NVIDIA GeForce RTX 3070 Ti)
		juce::String deviceName;

		// 使えないわけ (画面に出す)。使えるときは空
		juce::String reason;

		// compute capability
		int ccMajor = 0;
		int ccMinor = 0;
	};

	// 求める compute capability の下限 (7.5 = Turing、RTX 20 世代以降)
	inline constexpr int minCcMajor = 7;
	inline constexpr int minCcMinor = 5;

	// 最初に呼んだときに 1 回だけ調べる。どのスレッドから呼んでもよい
	const Status& status();

	// 使えるときだけ意味を持つ
	const Api& api();
	Platform platform();
	Device device();
}
