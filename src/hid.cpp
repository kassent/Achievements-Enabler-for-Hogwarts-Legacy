#include "HookUtils.h"
#include <cstdint>
#include <mutex>
#include <windows.h>
#include <string>
#include <string_view>
#include <ShlObj.h>
#include <LogUtils.h>
#include <FileUtils.h>
#include <HookUtils.h>
#include <BranchTrampoline.h>
typedef __success(return >= 0) LONG NTSTATUS;

#ifndef NT_STATUS_OK
#define NT_STATUS_OK 0
#endif

#define STATUS_SUCCESS ((NTSTATUS)0)
#define STATUS_UNSUCCESSFUL ((NTSTATUS)0xC0000001)
#define STATUS_PROCEDURE_NOT_FOUND ((NTSTATUS)0xC000007A)
#define STATUS_INFO_LENGTH_MISMATCH ((NTSTATUS)0xC0000004)
#define STATUS_NOT_FOUND ((NTSTATUS)0xC0000225)
#define STATUS_THREAD_IS_TERMINATING ((NTSTATUS)0xc000004b)
#define STATUS_NOT_SUPPORTED ((NTSTATUS)0xC00000BB)

namespace ntdll {
	enum LDR_DLL_NOTIFICATION_REASON {
		LDR_DLL_NOTIFICATION_REASON_LOADED = 1,
		LDR_DLL_NOTIFICATION_REASON_UNLOADED = 2,
	};

	typedef struct tag_UNICODE_STRING {
		USHORT Length;
		USHORT MaximumLength;
		PWSTR Buffer;
	} __UNICODE_STRING, * PCUNICODE_STRING; // Removed * PUNICODE_STRING to avoid conflicts with PLH's PEB.hpp

	typedef struct _LDR_DLL_LOADED_NOTIFICATION_DATA {
		ULONG Flags;                    //Reserved.
		PCUNICODE_STRING FullDllName;   //The full path name of the DLL module.
		PCUNICODE_STRING BaseDllName;   //The base file name of the DLL module.
		PVOID DllBase;                  //A pointer to the base address for the DLL in memory.
		ULONG SizeOfImage;              //The size of the DLL image, in bytes.
	} LDR_DLL_LOADED_NOTIFICATION_DATA, * PLDR_DLL_LOADED_NOTIFICATION_DATA;

	typedef struct _LDR_DLL_UNLOADED_NOTIFICATION_DATA {
		ULONG Flags;                    //Reserved.
		PCUNICODE_STRING FullDllName;   //The full path name of the DLL module.
		PCUNICODE_STRING BaseDllName;   //The base file name of the DLL module.
		PVOID DllBase;                  //A pointer to the base address for the DLL in memory.
		ULONG SizeOfImage;              //The size of the DLL image, in bytes.
	} LDR_DLL_UNLOADED_NOTIFICATION_DATA, * PLDR_DLL_UNLOADED_NOTIFICATION_DATA;

	typedef union _LDR_DLL_NOTIFICATION_DATA {
		LDR_DLL_LOADED_NOTIFICATION_DATA Loaded;
		LDR_DLL_UNLOADED_NOTIFICATION_DATA Unloaded;
	} LDR_DLL_NOTIFICATION_DATA, * PLDR_DLL_NOTIFICATION_DATA;
	typedef const LDR_DLL_NOTIFICATION_DATA* PCLDR_DLL_NOTIFICATION_DATA;

	typedef VOID(CALLBACK* PLDR_DLL_NOTIFICATION_FUNCTION)(
		_In_     ULONG NotificationReason,
		_In_     PLDR_DLL_NOTIFICATION_DATA NotificationData,
		_In_opt_ PVOID Context
		);

	typedef NTSTATUS(NTAPI* _LdrRegisterDllNotification)(
		_In_     ULONG Flags,
		_In_     PLDR_DLL_NOTIFICATION_FUNCTION NotificationFunction,
		_In_opt_ PVOID Context,
		_Out_    PVOID* cookie
		);

	typedef NTSTATUS(NTAPI* _LdrUnregisterDllNotification)(
		_In_ PVOID cookie
		);

}



extern "C" { 
	HMODULE dll;
	FARPROC OrignalHidD_FlushQueue;
	FARPROC OrignalHidD_FreePreparsedData;
	FARPROC OrignalHidD_GetAttributes;
	FARPROC OrignalHidD_GetConfiguration;
	FARPROC OrignalHidD_GetFeature;
	FARPROC OrignalHidD_GetHidGuid;
	FARPROC OrignalHidD_GetIndexedString;
	FARPROC OrignalHidD_GetInputReport;
	FARPROC OrignalHidD_GetManufacturerString;
	FARPROC OrignalHidD_GetMsGenreDescriptor;
	FARPROC OrignalHidD_GetNumInputBuffers;
	FARPROC OrignalHidD_GetPhysicalDescriptor;
	FARPROC OrignalHidD_GetPreparsedData;
	FARPROC OrignalHidD_GetProductString;
	FARPROC OrignalHidD_GetSerialNumberString;
	FARPROC OrignalHidD_Hello;
	FARPROC OrignalHidD_SetConfiguration;
	FARPROC OrignalHidD_SetFeature;
	FARPROC OrignalHidD_SetNumInputBuffers;
	FARPROC OrignalHidD_SetOutputReport;
	FARPROC OrignalHidP_GetButtonArray;
	FARPROC OrignalHidP_GetButtonCaps;
	FARPROC OrignalHidP_GetCaps;
	FARPROC OrignalHidP_GetData;
	FARPROC OrignalHidP_GetExtendedAttributes;
	FARPROC OrignalHidP_GetLinkCollectionNodes;
	FARPROC OrignalHidP_GetScaledUsageValue;
	FARPROC OrignalHidP_GetSpecificButtonCaps;
	FARPROC OrignalHidP_GetSpecificValueCaps;
	FARPROC OrignalHidP_GetUsageValue;
	FARPROC OrignalHidP_GetUsageValueArray;
	FARPROC OrignalHidP_GetUsages;
	FARPROC OrignalHidP_GetUsagesEx;
	FARPROC OrignalHidP_GetValueCaps;
	FARPROC OrignalHidP_GetVersionInternal;
	FARPROC OrignalHidP_InitializeReportForID;
	FARPROC OrignalHidP_MaxDataListLength;
	FARPROC OrignalHidP_MaxUsageListLength;
	FARPROC OrignalHidP_SetButtonArray;
	FARPROC OrignalHidP_SetData;
	FARPROC OrignalHidP_SetScaledUsageValue;
	FARPROC OrignalHidP_SetUsageValue;
	FARPROC OrignalHidP_SetUsageValueArray;
	FARPROC OrignalHidP_SetUsages;
	FARPROC OrignalHidP_TranslateUsagesToI8042ScanCodes;
	FARPROC OrignalHidP_UnsetUsages;
	FARPROC OrignalHidP_UsageListDifference;

	void FakeHidD_FlushQueue();
	void FakeHidD_FreePreparsedData();
	void FakeHidD_GetAttributes();
	void FakeHidD_GetConfiguration();
	void FakeHidD_GetFeature();
	void FakeHidD_GetHidGuid();
	void FakeHidD_GetIndexedString();
	void FakeHidD_GetInputReport();
	void FakeHidD_GetManufacturerString();
	void FakeHidD_GetMsGenreDescriptor();
	void FakeHidD_GetNumInputBuffers();
	void FakeHidD_GetPhysicalDescriptor();
	void FakeHidD_GetPreparsedData();
	void FakeHidD_GetProductString();
	void FakeHidD_GetSerialNumberString();
	void FakeHidD_Hello();
	void FakeHidD_SetConfiguration();
	void FakeHidD_SetFeature();
	void FakeHidD_SetNumInputBuffers();
	void FakeHidD_SetOutputReport();
	void FakeHidP_GetButtonArray();
	void FakeHidP_GetButtonCaps();
	void FakeHidP_GetCaps();
	void FakeHidP_GetData();
	void FakeHidP_GetExtendedAttributes();
	void FakeHidP_GetLinkCollectionNodes();
	void FakeHidP_GetScaledUsageValue();
	void FakeHidP_GetSpecificButtonCaps();
	void FakeHidP_GetSpecificValueCaps();
	void FakeHidP_GetUsageValue();
	void FakeHidP_GetUsageValueArray();
	void FakeHidP_GetUsages();
	void FakeHidP_GetUsagesEx();
	void FakeHidP_GetValueCaps();
	void FakeHidP_GetVersionInternal();
	void FakeHidP_InitializeReportForID();
	void FakeHidP_MaxDataListLength();
	void FakeHidP_MaxUsageListLength();
	void FakeHidP_SetButtonArray();
	void FakeHidP_SetData();
	void FakeHidP_SetScaledUsageValue();
	void FakeHidP_SetUsageValue();
	void FakeHidP_SetUsageValueArray();
	void FakeHidP_SetUsages();
	void FakeHidP_TranslateUsagesToI8042ScanCodes();
	void FakeHidP_UnsetUsages();
	void FakeHidP_UsageListDifference();
}

#define PLUGIN_NAME "HogwartsLegacyAchievements"

namespace {

	static std::string ConvertWStringToCString(std::wstring_view wstr) {
		int size_needed = WideCharToMultiByte(CP_UTF8, 0, wstr.data(), (int)wstr.size(), NULL, 0, NULL, NULL);
		std::string result(size_needed, 0);
		WideCharToMultiByte(CP_UTF8, 0, wstr.data(), (int)wstr.size(), &result[0], size_needed, NULL, NULL);
		return result;
	}

	// 将字符串转换为小写（仅 ASCII），适用于 DLL/文件名这类场景的大小写不敏感比较。
	static std::string ToLowerAscii(std::string_view s) {
		std::string out(s);
		for (char& ch : out) {
			if (ch >= 'A' && ch <= 'Z') {
				ch = static_cast<char>(ch - 'A' + 'a');
			}
		}
		return out;
	}

	static std::wstring ToLowerAscii(std::wstring_view s) {
		std::wstring out(s);
		for (wchar_t& ch : out) {
			if (ch >= L'A' && ch <= L'Z') {
				ch = static_cast<wchar_t>(ch - L'A' + L'a');
			}
		}
		return out;
	}

	void InstallHooks() {
		_MESSAGE("Installing hooks...");
		// 统计下耗时
		auto start = std::chrono::high_resolution_clock::now();
		// 75 93 49 8B 14 24
		auto patch1 = HookUtils::ScanIDAPattern("75 93 49 8B 14 24");
		if (patch1) {
			uint8_t nops[2] = {0x90, 0x90};
			HookUtils::SafeWriteBuf(patch1, nops, sizeof(nops));
			_MESSAGE("Patched pattern at 0x%llX", patch1);
		}
		else {
			_MESSAGE("Failed to find pattern1. skipping...");
		}

		auto patch2 = HookUtils::ScanIDAPattern("75 50 48 8B 54 37 08");
		if (patch2) {
			uint8_t nops[2] = {0x90, 0x90};
			HookUtils::SafeWriteBuf(patch2, nops, sizeof(nops));
			_MESSAGE("Patched pattern at 0x%llX", patch2);
		}
		else {
			_MESSAGE("Failed to find pattern2. skipping...");
		}

		auto patch3 = HookUtils::ScanIDAPattern("0F 85 E1 06 00 00 48 89 9C 24 60 01 00 00");
		if (patch3) {
			uint8_t nops[6] = {0x90, 0x90, 0x90, 0x90, 0x90, 0x90};
			HookUtils::SafeWriteBuf(patch3, nops, sizeof(nops));
			_MESSAGE("Patched pattern at 0x%llX", patch3);
		}
		else {
			_MESSAGE("Failed to find pattern3. skipping...");
		}
		auto end = std::chrono::high_resolution_clock::now();
		auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
		_MESSAGE("Time taken: %lld ms", duration.count());
	}

	void NTAPI OnDllNotificationCallback(ULONG reason, ntdll::PLDR_DLL_NOTIFICATION_DATA data, PVOID context) {
		if (reason == ntdll::LDR_DLL_NOTIFICATION_REASON_LOADED) {
			std::wstring_view wBaseDllName(data->Loaded.BaseDllName->Buffer, data->Loaded.BaseDllName->Length / sizeof(WCHAR));
			std::string baseDllName = ConvertWStringToCString(wBaseDllName);
			// _MESSAGE("Loaded DLL: %s", baseDllName.c_str());
			auto baseDllNameLower = ToLowerAscii(wBaseDllName);
			if (baseDllNameLower.ends_with(L"dinput8.dll")) {
				_MESSAGE("DINPUT8.dll loaded....");
				static std::once_flag sOnceFlag;
				std::call_once(sOnceFlag, InstallHooks);
			}
		}
	}

	BOOL Launch(HMODULE hModule) {
		static PVOID cookie = nullptr;
		const auto LdrRegisterDllNotification = reinterpret_cast<ntdll::_LdrRegisterDllNotification>(
			GetProcAddress(GetModuleHandle("ntdll"), "LdrRegisterDllNotification")
		);
		const auto status = LdrRegisterDllNotification(0, OnDllNotificationCallback, OnDllNotificationCallback, &cookie);
		if (status != STATUS_SUCCESS) {
			_MESSAGE("Failed to register DLL listener. Status code: {}", status);
		}
		_MESSAGE("DLL monitor was successfully initialized");
		return TRUE;
	}

}



BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) {
	char path[MAX_PATH] = {0};
	switch (ul_reason_for_call)
	{
	case DLL_PROCESS_ATTACH:
	{
		initLogger(PLUGIN_NAME);
		_MESSAGE("----------------------------------------");
		_MESSAGE("Dll proxy loaded...");
		CopyMemory(path + GetSystemDirectory(path, MAX_PATH - 9), "\\hid.dll", 10);
		_MESSAGE("Loading original dll library from %s", path);
		dll = LoadLibrary(path);
		if (dll == nullptr)
		{
			MessageBox(0, "Cannot load original dll library", PLUGIN_NAME, MB_ICONERROR);
			ExitProcess(0);
		}
		Launch(dll);
		OrignalHidD_FlushQueue = GetProcAddress(dll, "HidD_FlushQueue");
		OrignalHidD_FreePreparsedData = GetProcAddress(dll, "HidD_FreePreparsedData");
		OrignalHidD_GetAttributes = GetProcAddress(dll, "HidD_GetAttributes");
		OrignalHidD_GetConfiguration = GetProcAddress(dll, "HidD_GetConfiguration");
		OrignalHidD_GetFeature = GetProcAddress(dll, "HidD_GetFeature");
		OrignalHidD_GetHidGuid = GetProcAddress(dll, "HidD_GetHidGuid");
		OrignalHidD_GetIndexedString = GetProcAddress(dll, "HidD_GetIndexedString");
		OrignalHidD_GetInputReport = GetProcAddress(dll, "HidD_GetInputReport");
		OrignalHidD_GetManufacturerString = GetProcAddress(dll, "HidD_GetManufacturerString");
		OrignalHidD_GetMsGenreDescriptor = GetProcAddress(dll, "HidD_GetMsGenreDescriptor");
		OrignalHidD_GetNumInputBuffers = GetProcAddress(dll, "HidD_GetNumInputBuffers");
		OrignalHidD_GetPhysicalDescriptor = GetProcAddress(dll, "HidD_GetPhysicalDescriptor");
		OrignalHidD_GetPreparsedData = GetProcAddress(dll, "HidD_GetPreparsedData");
		OrignalHidD_GetProductString = GetProcAddress(dll, "HidD_GetProductString");
		OrignalHidD_GetSerialNumberString = GetProcAddress(dll, "HidD_GetSerialNumberString");
		OrignalHidD_Hello = GetProcAddress(dll, "HidD_Hello");
		OrignalHidD_SetConfiguration = GetProcAddress(dll, "HidD_SetConfiguration");
		OrignalHidD_SetFeature = GetProcAddress(dll, "HidD_SetFeature");
		OrignalHidD_SetNumInputBuffers = GetProcAddress(dll, "HidD_SetNumInputBuffers");
		OrignalHidD_SetOutputReport = GetProcAddress(dll, "HidD_SetOutputReport");
		OrignalHidP_GetButtonArray = GetProcAddress(dll, "HidP_GetButtonArray");
		OrignalHidP_GetButtonCaps = GetProcAddress(dll, "HidP_GetButtonCaps");
		OrignalHidP_GetCaps = GetProcAddress(dll, "HidP_GetCaps");
		OrignalHidP_GetData = GetProcAddress(dll, "HidP_GetData");
		OrignalHidP_GetExtendedAttributes = GetProcAddress(dll, "HidP_GetExtendedAttributes");
		OrignalHidP_GetLinkCollectionNodes = GetProcAddress(dll, "HidP_GetLinkCollectionNodes");
		OrignalHidP_GetScaledUsageValue = GetProcAddress(dll, "HidP_GetScaledUsageValue");
		OrignalHidP_GetSpecificButtonCaps = GetProcAddress(dll, "HidP_GetSpecificButtonCaps");
		OrignalHidP_GetSpecificValueCaps = GetProcAddress(dll, "HidP_GetSpecificValueCaps");
		OrignalHidP_GetUsageValue = GetProcAddress(dll, "HidP_GetUsageValue");
		OrignalHidP_GetUsageValueArray = GetProcAddress(dll, "HidP_GetUsageValueArray");
		OrignalHidP_GetUsages = GetProcAddress(dll, "HidP_GetUsages");
		OrignalHidP_GetUsagesEx = GetProcAddress(dll, "HidP_GetUsagesEx");
		OrignalHidP_GetValueCaps = GetProcAddress(dll, "HidP_GetValueCaps");
		OrignalHidP_GetVersionInternal = GetProcAddress(dll, "HidP_GetVersionInternal");
		OrignalHidP_InitializeReportForID = GetProcAddress(dll, "HidP_InitializeReportForID");
		OrignalHidP_MaxDataListLength = GetProcAddress(dll, "HidP_MaxDataListLength");
		OrignalHidP_MaxUsageListLength = GetProcAddress(dll, "HidP_MaxUsageListLength");
		OrignalHidP_SetButtonArray = GetProcAddress(dll, "HidP_SetButtonArray");
		OrignalHidP_SetData = GetProcAddress(dll, "HidP_SetData");
		OrignalHidP_SetScaledUsageValue = GetProcAddress(dll, "HidP_SetScaledUsageValue");
		OrignalHidP_SetUsageValue = GetProcAddress(dll, "HidP_SetUsageValue");
		OrignalHidP_SetUsageValueArray = GetProcAddress(dll, "HidP_SetUsageValueArray");
		OrignalHidP_SetUsages = GetProcAddress(dll, "HidP_SetUsages");
		OrignalHidP_TranslateUsagesToI8042ScanCodes = GetProcAddress(dll, "HidP_TranslateUsagesToI8042ScanCodes");
		OrignalHidP_UnsetUsages = GetProcAddress(dll, "HidP_UnsetUsages");
		OrignalHidP_UsageListDifference = GetProcAddress(dll, "HidP_UsageListDifference");

		break;
	}
	case DLL_PROCESS_DETACH:
	{
		FreeLibrary(dll);
	}
	break;
	}
	return TRUE;
}
