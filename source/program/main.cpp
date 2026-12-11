#include "lib.hpp"
#include "nn/os.hpp"
#include <cmath>

nn::os::Tick lastFrameTick = nn::os::Tick(0);
typedef int (*nvnGetPresentInterval_0)(void* nvnWindow);
typedef int (*nvnSyncWait_0)(void* nvnSync, int64_t timeout);
typedef uint64_t (*GetGpuTimeInNS)(void* _this);
void* nvnSyncWait_ptr = 0;
void* nvnWindowGetPresentInterval_ptr = 0;
void* nvnWindowSync = 0;
void* GetGpuTimeInNS_ptr = 0;
bool cutsceneFlag = false;
float frameTime = (1.0/30);
float* windGrassFactorPtr = 0;
int presentInterval = 2;
float deltaMax = (1.0/30);

// This build keeps the game running with the plugin's "60 FPS" internal pacing
// (vSync stays tied to the nvn present interval, so the engine never enters the
// unstable double-vblank limiter), but caps the actual presentation to 30 FPS.
// The cap is enforced by the plugin itself so it doesn't depend on emulator
// frame-limit settings, which are unreliable on Android.
static constexpr bool LockTo30Fps = true;
// svcGetSystemTick runs at 19.2 MHz on Switch hardware and on the emulators
// that matter here. Keep the pacing grid in ticks so we never convert absolute
// ticks to nanoseconds (that helper is only meant for short durations).
static constexpr s64 FrameLimitTicks = 19200000LL / 30;

static nn::os::Tick nextFrameDeadline = nn::os::Tick(0);

static void LimitPresentationTo30Fps() {
	nn::os::Tick now = nn::os::GetSystemTick();

	// First frame, a frame that was already late (GPU bound), or a resume from
	// pause/loading: start a new pacing grid instead of trying to catch up.
	// This keeps the no-spiral behaviour of the dynamic game speed code.
	if (nextFrameDeadline == nn::os::Tick(0) || now >= nextFrameDeadline) {
		nextFrameDeadline = now + nn::os::Tick(FrameLimitTicks);
		return;
	}

	do {
		// At most one frame remains here, so converting this duration is safe.
		svcSleepThread(nn::os::ConvertToTimeSpan(nextFrameDeadline - now).GetNanoSeconds());
		now = nn::os::GetSystemTick();
	} while (now < nextFrameDeadline);

	// Advance on a fixed grid, so sleep overshoot is compensated by the next
	// frame and the average stays at 30 FPS. If the thread overslept by more
	// than a whole frame, restart the grid.
	nn::os::Tick nextDeadline = nextFrameDeadline + nn::os::Tick(FrameLimitTicks);
	if (now >= nextDeadline) {
		nextFrameDeadline = now + nn::os::Tick(FrameLimitTicks);
	}
	else {
		nextFrameDeadline = nextDeadline;
	}
}


HOOK_DEFINE_TRAMPOLINE(SetDRRes) {

	static void* Callback(uint64_t _this, void* _this2) {
		void* ret = Orig(_this, _this2);
		
		uint32_t* DRes_Scale = (uint32_t*)(_this+0x34);
		int32_t* taaFrameNumber = (int32_t*)(_this+0x38);
		static float DRes_Scale_factor = 6.0;
		
		void* struct_this = *(void**)exl::util::modules::GetTargetOffset(0xECCEC0);
		uint64_t GPUnanoseconds = ((GetGpuTimeInNS)(GetGpuTimeInNS_ptr))(struct_this);
		float GPUseconds = (float)GPUnanoseconds / 1000000000;
		if (!cutsceneFlag && (presentInterval < 2)) {
			if (frameTime > 1.003 * deltaMax) {
				DRes_Scale_factor += 0.05;
			}
			else if (GPUseconds < (0.86 * deltaMax) && DRes_Scale_factor > 0.0) {
				DRes_Scale_factor -= 0.01;
			}
			else if (DRes_Scale_factor > std::floor(DRes_Scale_factor)) {
				DRes_Scale_factor = std::floor(DRes_Scale_factor) + 0.5;
			}
			if (DRes_Scale_factor < 0.0) {
				DRes_Scale_factor = 0.0;
			}
			else if (DRes_Scale_factor > 6.99) {
				DRes_Scale_factor = 6.99;
			}
			*DRes_Scale = (uint32_t)std::floor(DRes_Scale_factor);
			*taaFrameNumber = -3;
		}
		return ret;
	}
};

HOOK_DEFINE_TRAMPOLINE(SyncWait) {

	static int Callback(uint64_t _this) {
		nvnWindowSync = (void*)(_this + 0xFD0);
		if (cutsceneFlag && nvnWindowSync) {
			return ((nvnSyncWait_0)(nvnSyncWait_ptr))(nvnWindowSync, -1);
		}
		return Orig(_this);
	}
};

HOOK_DEFINE_TRAMPOLINE(EndFramebuffer) {

	static void* Callback(uint64_t _this) {
		
		uint64_t RenderStruct = *(uint64_t*)(_this + 0x5028);

		void* nvnWindow = (void*)(RenderStruct + 0x21A0);

		presentInterval = ((nvnGetPresentInterval_0)(nvnWindowGetPresentInterval_ptr))(nvnWindow);
		int* vSync = (int*)exl::util::modules::GetTargetOffset(0xB74BF0);
		int* vSync_old = (int*)exl::util::modules::GetTargetOffset(0xB74BF4);

		cutsceneFlag = *(bool*)exl::util::modules::GetTargetOffset(0xBD7F40);

		//It doesn't catch bubble cutscenes, but some UI animations used in those cutscenes are not synced properly if they are not rendered at 30 FPS.
		// Float (1/30) is not used for those broken ones.
		//cutsceneFlag = *(bool*)exl::util::modules::GetTargetOffset(0xEA3B10);
		if (!cutsceneFlag) {
			*vSync = presentInterval;
			*vSync_old = presentInterval;
		}
		else {
			*vSync = 2;
			*vSync_old = 2;
			presentInterval = 2;
		}

		// The original game's 30 FPS limiter (vSync == 2) is what gets stuck at
		// 20/10 FPS on emulators until the game is paused and resumed. Keep the
		// plugin's internal vSync handling untouched so the engine stays on its
		// stable 1-vblank pacing, then enforce the 30 FPS limit here by delaying
		// the present to the next 30 FPS slot instead of asking the engine to
		// drop vblanks. Delaying before the present keeps presentations evenly
		// spaced even when frame work time varies.
		if (LockTo30Fps) {
			LimitPresentationTo30Fps();
		}

		return Orig(_this);

	}

};

HOOK_DEFINE_INLINE(GetCpuTime) {
	static void Callback(exl::hook::nx64::InlineCtx* ctx) {
		
		nn::os::Tick tick = nn::os::GetSystemTick();

		if (lastFrameTick != nn::os::Tick(0)) {
			uint64_t frameTimeTemp = nn::os::ConvertToTimeSpan(tick - lastFrameTick).GetNanoSeconds();
			if (frameTimeTemp > 50000000) {
				frameTime = (1.0/20);
			}
			else frameTime = (float)frameTimeTemp / 1000000000;
		}
		lastFrameTick = tick;

		deltaMax = 1.0/30;
		float deltaMin = 1.0/20;
		if (presentInterval == 1) {
			deltaMax = 1.0/60;
		}
		else if (presentInterval == 0) {
			deltaMax = 1.0/120;
		}
		
		float gameSpeed = deltaMax;
		if (!cutsceneFlag) {
			if (frameTime > deltaMin) {
				gameSpeed = deltaMin;
			}
			else if (frameTime > deltaMax) {
				gameSpeed = frameTime;
			}
		}

		uintptr_t gameStruct = *(uintptr_t*)exl::util::modules::GetTargetOffset(0xB8F0D0);
		uintptr_t uiStruct = *(uintptr_t*)exl::util::modules::GetTargetOffset(0xC222C8);
		if (gameStruct) {
			float* gameSpeedPtr1 = (float*)(gameStruct + 0x78);
			float* gameSpeedPtr2 = (float*)(gameStruct + 0x7C);
			*windGrassFactorPtr = gameSpeed;
			*gameSpeedPtr1 = gameSpeed;
			*gameSpeedPtr2 = gameSpeed;
			
		}
		if (uiStruct) {
			float* uiSpeedPtr = (float*)(uiStruct + 0x80);
			*uiSpeedPtr = gameSpeed;
		}
	}
};

extern "C" void exl_main(void* x0, void* x1) {
	/* Setup hooking enviroment. */
	exl::hook::Initialize();

	GetCpuTime::InstallAtOffset(0x700164);
	EndFramebuffer::InstallAtOffset(0x6F480C);
	nvnWindowGetPresentInterval_ptr = (void*)(exl::util::GetSdkModuleInfo().m_Total.m_Start + 0x2CAB68);

	// Wind speed factor from MAIN+0x15EC500
	exl::patch::CodePatcher p(0x747DD8);
	p.WriteInst(0xB0007528);
	p.WriteInst(0xBD450106);

	windGrassFactorPtr = (float*)exl::util::modules::GetTargetOffset(0x15EC500);
	*windGrassFactorPtr = (1.0/30);

	GetGpuTimeInNS_ptr = (void*)exl::util::modules::GetTargetOffset(0x6F489C);

	#ifndef CLEAN
	// The dynamic resolution hook replaces GPU frametime with CPU frametime,
	// which only makes sense when the game is running above 30 FPS. With the
	// 30 FPS lock the game's native 30 FPS dynamic resolution is correct, so
	// installing this hook would just continuously drop resolution.
	if constexpr (!LockTo30Fps) {
		SetDRRes::InstallAtOffset(0x7E2B84);
	}
	SyncWait::InstallAtOffset(0x7029F8);
	nvnSyncWait_ptr = (void*)(exl::util::GetSdkModuleInfo().m_Total.m_Start + 0x2C8360);
	#endif
}

extern "C" NORETURN void exl_exception_entry() {
	/* TODO: exception handling */
	EXL_ABORT(0x420);
}