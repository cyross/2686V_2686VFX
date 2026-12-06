#include "./GpuOpenCl.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#elif !defined(__APPLE__)
#include <dlfcn.h>
#endif

namespace GpuCl
{
	namespace
	{
		// OpenCL の情報の番号
		constexpr UInt platformVendor = 0x0903;
		constexpr Bitfield deviceTypeGpu = 1 << 2;
		constexpr UInt deviceName = 0x102B;

		// NVIDIA の拡張 (cl_nv_device_attribute_query)
		constexpr UInt deviceCcMajorNv = 0x4000;
		constexpr UInt deviceCcMinorNv = 0x4001;

		struct State
		{
			Api api;
			Platform platform = nullptr;
			Device device = nullptr;
			Status status;
		};

		void* openLibrary()
		{
#if defined(_WIN32)
			return (void*)LoadLibraryA("OpenCL.dll");
#elif defined(__APPLE__)
			return nullptr;
#else
			void* h = dlopen("libOpenCL.so.1", RTLD_NOW | RTLD_LOCAL);

			return h != nullptr ? h : dlopen("libOpenCL.so", RTLD_NOW | RTLD_LOCAL);
#endif
		}

		void* findSymbol(void* lib, const char* name)
		{
#if defined(_WIN32)
			return (void*)GetProcAddress((HMODULE)lib, name);
#elif defined(__APPLE__)
			juce::ignoreUnused(lib, name);
			return nullptr;
#else
			return dlsym(lib, name);
#endif
		}

		template <typename Fn>
		bool bind(void* lib, Fn& fn, const char* name)
		{
			fn = reinterpret_cast<Fn>(findSymbol(lib, name));

			return fn != nullptr;
		}

		bool bindAll(void* lib, Api& a)
		{
			return bind(lib, a.getPlatformIDs, "clGetPlatformIDs")
				&& bind(lib, a.getPlatformInfo, "clGetPlatformInfo")
				&& bind(lib, a.getDeviceIDs, "clGetDeviceIDs")
				&& bind(lib, a.getDeviceInfo, "clGetDeviceInfo")
				&& bind(lib, a.createContext, "clCreateContext")
				&& bind(lib, a.createCommandQueue, "clCreateCommandQueue")
				&& bind(lib, a.createProgramWithSource, "clCreateProgramWithSource")
				&& bind(lib, a.buildProgram, "clBuildProgram")
				&& bind(lib, a.getProgramBuildInfo, "clGetProgramBuildInfo")
				&& bind(lib, a.createKernel, "clCreateKernel")
				&& bind(lib, a.createBuffer, "clCreateBuffer")
				&& bind(lib, a.setKernelArg, "clSetKernelArg")
				&& bind(lib, a.enqueueNDRangeKernel, "clEnqueueNDRangeKernel")
				&& bind(lib, a.enqueueReadBuffer, "clEnqueueReadBuffer")
				&& bind(lib, a.enqueueWriteBuffer, "clEnqueueWriteBuffer")
				&& bind(lib, a.enqueueMapBuffer, "clEnqueueMapBuffer")
				&& bind(lib, a.enqueueUnmapMemObject, "clEnqueueUnmapMemObject")
				&& bind(lib, a.flush, "clFlush")
				&& bind(lib, a.finish, "clFinish")
				&& bind(lib, a.waitForEvents, "clWaitForEvents")
				&& bind(lib, a.getEventInfo, "clGetEventInfo")
				&& bind(lib, a.releaseEvent, "clReleaseEvent")
				&& bind(lib, a.releaseMemObject, "clReleaseMemObject")
				&& bind(lib, a.releaseKernel, "clReleaseKernel")
				&& bind(lib, a.releaseProgram, "clReleaseProgram")
				&& bind(lib, a.releaseCommandQueue, "clReleaseCommandQueue")
				&& bind(lib, a.releaseContext, "clReleaseContext");
		}

		juce::String platformString(const Api& a, Platform p, UInt what)
		{
			char text[256] = {};

			if (a.getPlatformInfo(p, what, sizeof(text) - 1, text, nullptr) != success) return {};

			return juce::String(text);
		}

		void detect(State& s)
		{
#if defined(__APPLE__)
			s.status.reason = "macOS has no NVIDIA GPU support";
			return;
#else
			void* lib = openLibrary();

			if (lib == nullptr) {
				s.status.reason = "OpenCL driver not found (NVIDIA driver is not installed)";
				return;
			}

			if (!bindAll(lib, s.api)) {
				s.status.reason = "OpenCL driver is too old";
				return;
			}

			Platform platforms[16] = {};
			UInt count = 0;

			if (s.api.getPlatformIDs(16, platforms, &count) != success || count == 0) {
				s.status.reason = "No OpenCL platform";
				return;
			}

			juce::String bestReason = "No NVIDIA GPU";

			for (UInt i = 0; i < juce::jmin<UInt>(count, 16); ++i) {
				if (!platformString(s.api, platforms[i], platformVendor).containsIgnoreCase("NVIDIA")) continue;

				Device devices[8] = {};
				UInt deviceCount = 0;

				if (s.api.getDeviceIDs(platforms[i], deviceTypeGpu, 8, devices, &deviceCount) != success) continue;

				for (UInt d = 0; d < juce::jmin<UInt>(deviceCount, 8); ++d) {
					char name[256] = {};
					UInt major = 0, minor = 0;

					s.api.getDeviceInfo(devices[d], deviceName, sizeof(name) - 1, name, nullptr);

					if (s.api.getDeviceInfo(devices[d], deviceCcMajorNv, sizeof(major), &major, nullptr) != success
						|| s.api.getDeviceInfo(devices[d], deviceCcMinorNv, sizeof(minor), &minor, nullptr) != success) {
						bestReason = juce::String(name) + ": compute capability unknown";
						continue;
					}

					const bool newEnough = (int)major > minCcMajor || ((int)major == minCcMajor && (int)minor >= minCcMinor);

					if (!newEnough) {
						bestReason = juce::String(name) + ": needs RTX (compute capability 7.5+)";
						continue;
					}

					s.platform = platforms[i];
					s.device = devices[d];
					s.status.available = true;
					s.status.deviceName = juce::String(name);
					s.status.ccMajor = (int)major;
					s.status.ccMinor = (int)minor;
					s.status.reason = {};
					return;
				}
			}

			s.status.reason = bestReason;
#endif
		}

		State& state()
		{
			static State s = [] {
				State st;
				detect(st);
				return st;
			}();

			return s;
		}
	}

	const Status& status() { return state().status; }
	const Api& api() { return state().api; }
	Platform platform() { return state().platform; }
	Device device() { return state().device; }
}
