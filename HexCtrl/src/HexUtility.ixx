/****************************************************************************************
* Copyright © 2018-present Jovibor https://github.com/jovibor/                          *
* Hex Control for Windows applications.                                                 *
* Official git repository: https://github.com/jovibor/HexCtrl/                          *
* This software is available under "The HexCtrl License", see the LICENSE file.         *
****************************************************************************************/
module;
#include <SDKDDKVer.h>
#include "../HexCtrl.h"
#include <Windows.h>
#include <ShObjIdl.h>
#include <commctrl.h>
#include <intrin.h>
#include <dwmapi.h>
#include <uxtheme.h>
#include <vssym32.h>
#include <algorithm>
#include <bit>
#include <cassert>
#include <cmath>
#include <cwctype>
#include <cstring>
#include <format>
#include <limits>
#include <locale>
#include <optional>
#include <source_location>
#include <string>
#include <unordered_map>
#include <vector>
export module HEXCTRL:HexUtility;

#pragma comment(lib, "MSImg32")  //AlphaBlend.
#pragma comment(lib, "Comctl32") //SetWindowSubclass
#pragma comment(lib, "Dwmapi")   //DwmSetWindowAttribute
#pragma comment(lib, "UxTheme")  //SetWindowTheme

export import HexCtrl_StrToNum;
export import HexCtrl_ListEx;
export using ::COMDLG_FILTERSPEC;      //Used in the OpenFileDlg func.
export using ::IFileOpenDialog;        //Used in the OpenFileDlg func.
export using ::_FILEOPENDIALOGOPTIONS; //Used in the OpenFileDlg func.

namespace HEXCTRL::INTERNAL {
	using SpanWchar = std::span<wchar_t>; //Mutable span of wchar_t.
}

namespace HEXCTRL::INTERNAL::ut {
	//Time calculation constants.
	constexpr auto g_u32FTTicksPerMS = 10000U;          //Number of 100ns intervals in a milli-second.
	constexpr auto g_u32FTTicksPerSec = 10000000U;      //Number of 100ns intervals in a second.
	constexpr auto g_u32HoursPerDay = 24U;              //24 hours per day.
	constexpr auto g_u32SecondsPerHour = 3600U;         //3600 seconds per hour.
	constexpr auto g_u32FileTime1582OffsetDays = 6653U; //FILETIME is based upon 1 Jan 1601 whilst GUID time is from 15 Oct 1582. Add 6653 days to convert to GUID time.
	constexpr auto g_u64UnixEpochDiff = 11644473600ULL; //Number of ticks from FILETIME epoch of 1st Jan 1601 to Unix epoch of 1st Jan 1970.
	constexpr auto g_i64FileTime1970Ticks = static_cast<std::int64_t>(g_u64UnixEpochDiff) * g_u32FTTicksPerSec; //116444736000000000LL

	[[nodiscard]] auto StrToWstr(std::string_view sv, UINT uCodePage = CP_UTF8) -> std::wstring {
		if (sv.empty()) { return { }; }

		const auto iSize = ::MultiByteToWideChar(uCodePage, 0, sv.data(), static_cast<int>(sv.size()), nullptr, 0);
		if (iSize <= 0) { return { }; }

		std::wstring wstr(static_cast<std::size_t>(iSize), L'\0');
		::MultiByteToWideChar(uCodePage, 0, sv.data(), static_cast<int>(sv.size()), wstr.data(), iSize);
		return wstr;
	}

	[[nodiscard]] auto WstrToStr(std::wstring_view wsv, UINT uCodePage = CP_UTF8) -> std::string {
		const auto iSize = ::WideCharToMultiByte(uCodePage, 0, wsv.data(), static_cast<int>(wsv.size()), nullptr, 0, nullptr, nullptr);
		std::string str(iSize, 0);
		::WideCharToMultiByte(uCodePage, 0, wsv.data(), static_cast<int>(wsv.size()), str.data(), iSize, nullptr, nullptr);
		return str;
	}

	[[nodiscard]] bool IsEqualNoCase(std::string_view sv1, std::string_view sv2) {
		return std::ranges::equal(sv1, sv2, { }, [](unsigned char c) { return std::tolower(c); },
			[](unsigned char c) { return std::tolower(c); });
	}

#if defined(DEBUG) || defined(_DEBUG)
	void DBG_REPORT(const wchar_t* pMsg, const std::source_location& loc = std::source_location::current()) {
		::_wassert(pMsg, StrToWstr(loc.file_name()).data(), loc.line());
	}

	void DBG_REPORT_NOT_CREATED(const std::source_location& loc = std::source_location::current()) {
		DBG_REPORT(L"Not created yet!", loc);
	}

	void DBG_REPORT_NO_DATA_SET(const std::source_location& loc = std::source_location::current()) {
		DBG_REPORT(L"No data set.", loc);
	}
#else
	void DBG_REPORT([[maybe_unused]] const wchar_t*) { }
	void DBG_REPORT_NOT_CREATED() { }
	void DBG_REPORT_NO_DATA_SET() { }
#endif

	template<typename T>
	[[nodiscard]] __forceinline T LoadUnaligned(const std::byte* p)noexcept {
		T val;
		std::memcpy(&val, p, sizeof(T));
		return val;
	}

	//Get data from IHexCtrl's given offset converted to a necessary type.
	template<typename T>
	[[nodiscard]] T GetIHexTData(const IHexCtrl& HexCtrl, ULONGLONG ullOffset) {
		const auto spnData = HexCtrl.GetData({ .ullOffset { ullOffset }, .ullSize { sizeof(T) } });
		assert(!spnData.empty());
		return LoadUnaligned<T>(spnData.data());
	}

	//Set data of a necessary type to IHexCtrl's given offset.
	template<typename T>
	void SetIHexTData(IHexCtrl& HexCtrl, std::uint64_t u64Offset, T tOperData) {
		if (u64Offset + sizeof(T) > HexCtrl.GetDataSize()) { //Data overflow check.
			DBG_REPORT(L"Data overflow occurs.");
			return;
		}

		HexCtrl.ModifyData({ .eModifyMode { EHexModifyMode::MODIFY_ONCE },
			.spnOperData { reinterpret_cast<std::byte*>(&tOperData), sizeof(T) },
			.vecSpan { { u64Offset, sizeof(T) } } });
	}

	void SetIHexTData(IHexCtrl& HexCtrl, std::uint64_t u64Offset, SpanCByte spnOperData) {
		if (u64Offset + spnOperData.size() > HexCtrl.GetDataSize()) { //Data overflow check.
			DBG_REPORT(L"Data overflow occurs.");
			return;
		}

		HexCtrl.ModifyData({ .eModifyMode { EHexModifyMode::MODIFY_ONCE },
			.spnOperData { spnOperData }, .vecSpan { { u64Offset, spnOperData.size() } } });
	}

	//Sends WM_NOTIFY message to a parent window, with the tOperData as LPARAM.
	template<typename T> requires std::is_class_v<T>
	void ParentNotify(HWND hWnd, const T& tData) {
		assert(hWnd != nullptr);
		const auto hWndParent = ::GetParent(hWnd);
		if (hWndParent != nullptr) {
			const auto iCtrlID = ::GetDlgCtrlID(hWndParent);
			::SendMessageW(hWndParent, WM_NOTIFY, iCtrlID, reinterpret_cast<LPARAM>(&tData));
		}
	}

	template<typename T>
	concept TSize1248 = (sizeof(T) == 1 || sizeof(T) == 2 || sizeof(T) == 4 || sizeof(T) == 8);

	template<TSize1248 T>
	[[nodiscard]] constexpr T ByteSwap(T tData)noexcept {
		//Since a swapping-data type can be any type of 2, 4, or 8 bytes size,
		//we first bit_cast swapping-data to an integral type of the same size,
		//then byte-swapping and then bit_cast to the original type back.
		if constexpr (sizeof(T) == sizeof(std::uint8_t)) { //1 byte.
			return tData;
		}
		else if constexpr (sizeof(T) == sizeof(std::uint16_t)) { //2 bytes.
			auto u16Data = std::bit_cast<std::uint16_t>(tData);
			if (std::is_constant_evaluated()) {
				u16Data = static_cast<std::uint16_t>((u16Data << 8) | (u16Data >> 8));
				return std::bit_cast<T>(u16Data);
			}
			return std::bit_cast<T>(_byteswap_ushort(u16Data));
		}
		else if constexpr (sizeof(T) == sizeof(std::uint32_t)) { //4 bytes.
			auto u32Data = std::bit_cast<std::uint32_t>(tData);
			if (std::is_constant_evaluated()) {
				u32Data = (u32Data << 24) | ((u32Data << 8) & 0x00FF'0000U)
					| ((u32Data >> 8) & 0x0000'FF00U) | (u32Data >> 24);
				return std::bit_cast<T>(u32Data);
			}
			return std::bit_cast<T>(_byteswap_ulong(u32Data));
		}
		else if constexpr (sizeof(T) == sizeof(std::uint64_t)) { //8 bytes.
			auto u64Data = std::bit_cast<std::uint64_t>(tData);
			if (std::is_constant_evaluated()) {
				u64Data = (u64Data << 56) | ((u64Data << 40) & 0x00FF'0000'0000'0000ULL)
					| ((u64Data << 24) & 0x0000'FF00'0000'0000ULL) | ((u64Data << 8) & 0x0000'00FF'0000'0000ULL)
					| ((u64Data >> 8) & 0x0000'0000'FF00'0000ULL) | ((u64Data >> 24) & 0x0000'0000'00FF'0000ULL)
					| ((u64Data >> 40) & 0x0000'0000'0000'FF00ULL) | (u64Data >> 56);
				return std::bit_cast<T>(u64Data);
			}
			return std::bit_cast<T>(_byteswap_uint64(u64Data));
		}
	}

	//ByteSwap overload for a GUID.
	[[nodiscard]] auto ByteSwap(GUID guid)noexcept -> GUID {
		guid.Data1 = ut::ByteSwap(guid.Data1);
		guid.Data2 = ut::ByteSwap(guid.Data2);
		guid.Data3 = ut::ByteSwap(guid.Data3);
		return guid;
	}

	//ByteSwap overload for a SYSTEMTIME.
	[[nodiscard]] auto ByteSwap(SYSTEMTIME st)noexcept -> SYSTEMTIME {
		st.wYear = ut::ByteSwap(st.wYear);
		st.wMonth = ut::ByteSwap(st.wMonth);
		st.wDayOfWeek = ut::ByteSwap(st.wDayOfWeek);
		st.wDay = ut::ByteSwap(st.wDay);
		st.wHour = ut::ByteSwap(st.wHour);
		st.wMinute = ut::ByteSwap(st.wMinute);
		st.wSecond = ut::ByteSwap(st.wSecond);
		st.wMilliseconds = ut::ByteSwap(st.wMilliseconds);
		return st;
	}

	template<TSize1248 T>
	[[nodiscard]] constexpr T BitReverse(T tData)noexcept {
		using U = std::make_unsigned_t<T>;
		auto uData = static_cast<U>(tData);
		U uReversed { };
		constexpr auto iBitsCount = std::numeric_limits<U>::digits;
		for (auto i = 0; i < iBitsCount; ++i, uData >>= 1) {
			uReversed = static_cast<U>((uReversed << 1) | (uData & 1));
		}

		return static_cast<T>(uReversed);
	}

	//Converts every two wchars to one respective hex byte: L"56"->0x56, L"7A"->0x7A, etc...
	//wchWC - a wildcard, if any.
	[[nodiscard]] auto WstrToHexBytes(std::wstring_view wsv, wchar_t wchWC = 0) -> std::optional<std::vector<std::byte>> {
		if (wsv.empty() || (wsv.size() % 2) != 0) { //Input string must have even amount of wchars.
			return std::nullopt;
		}

		static constexpr auto pwszFilter = L"0123456789AaBbCcDdEeFf"; //Allowed wchars for conversion to hex bytes.
		const auto fWC = (wchWC != 0); //Is wildcard used?
		std::vector<std::byte> vecRet;
		vecRet.reserve(wsv.size() / 2);

		if (fWC) {
			for (std::size_t idx { 0 }; idx < wsv.size(); idx += 2) {
				if (wsv[idx] == wchWC) {
					if (wsv[idx + 1] != wchWC) { //Wildcards must come in pairs (e.g. ..??..).
						return std::nullopt;
					}

					vecRet.emplace_back(static_cast<std::byte>(wchWC));
					continue;
				}

				const auto wsvSUB = wsv.substr(idx, 2);
				if (wsvSUB.find_first_not_of(pwszFilter) != std::wstring_view::npos) {
					return std::nullopt;
				}

				const auto optNumber = stn::StrToUInt8(wsvSUB, 16);
				if (!optNumber) {
					return std::nullopt;
				}

				vecRet.emplace_back(static_cast<std::byte>(*optNumber));
			}
		}
		else {
			if (wsv.find_first_not_of(pwszFilter) != std::wstring_view::npos) {
				return std::nullopt;
			}

			for (std::size_t idx { 0 }; idx < wsv.size(); idx += 2) {
				const auto optNumber = stn::StrToUInt8(wsv.substr(idx, 2), 16);
				if (!optNumber) {
					return std::nullopt;
				}

				vecRet.emplace_back(static_cast<std::byte>(*optNumber));
			}
		}

		return vecRet;
	}

	[[nodiscard]] auto StringToSystemTime(std::wstring_view wsv, DWORD dwFormat) -> std::optional<SYSTEMTIME> {
		//dwFormat is a locale specific date format https://docs.microsoft.com/en-gb/windows/win32/intl/locale-idate

		if (wsv.empty())
			return std::nullopt;

		//Normalise the input string by replacing non-numeric characters except space with a `/`.
		//This should regardless of the current date/time separator character.
		std::wstring wstrDateTimeCooked;
		for (const auto wch : wsv) {
			wstrDateTimeCooked += (std::iswdigit(wch) || wch == L' ') ? wch : L'/';
		}

		SYSTEMTIME stSysTime { };
		int iParsedArgs { };

		//Parse date component.
		switch (dwFormat) {
		case 0:	//Month-Day-Year.
			iParsedArgs = ::swscanf_s(wstrDateTimeCooked.data(), L"%2hu/%2hu/%4hu",
				&stSysTime.wMonth, &stSysTime.wDay, &stSysTime.wYear);
			break;
		case 1: //Day-Month-Year.
			iParsedArgs = ::swscanf_s(wstrDateTimeCooked.data(), L"%2hu/%2hu/%4hu",
				&stSysTime.wDay, &stSysTime.wMonth, &stSysTime.wYear);
			break;
		case 2:	//Year-Month-Day.
			iParsedArgs = ::swscanf_s(wstrDateTimeCooked.data(), L"%4hu/%2hu/%2hu",
				&stSysTime.wYear, &stSysTime.wMonth, &stSysTime.wDay);
			break;
		default:
			DBG_REPORT(L"Wrong format.");
			return std::nullopt;
		}
		if (iParsedArgs != 3)
			return std::nullopt;

		//Find time seperator, if present.
		if (const auto uzPos = wstrDateTimeCooked.find(L' '); uzPos != std::wstring::npos) {
			wstrDateTimeCooked = wstrDateTimeCooked.substr(uzPos + 1);

			//Parse time component HH:MM:SS.mmm.
			if (::swscanf_s(wstrDateTimeCooked.data(), L"%2hu/%2hu/%2hu/%3hu", &stSysTime.wHour, &stSysTime.wMinute,
				&stSysTime.wSecond, &stSysTime.wMilliseconds) != 4)
				return std::nullopt;
		}

		return stSysTime;
	}

	[[nodiscard]] auto StringToFileTime(std::wstring_view wsv, DWORD dwFormat) -> std::optional<FILETIME> {
		std::optional<FILETIME> optFT { std::nullopt };
		if (auto optSysTime = StringToSystemTime(wsv, dwFormat); optSysTime) {
			if (FILETIME ftTime; ::SystemTimeToFileTime(&*optSysTime, &ftTime) != FALSE) {
				optFT = ftTime;
			}
		}
		return optFT;
	}

	[[nodiscard]] auto SystemTimeToString(SYSTEMTIME st, DWORD dwFormat, wchar_t wchSepar) -> std::wstring {
		if (dwFormat > 2 || st.wDay == 0 || st.wDay > 31 || st.wMonth == 0 || st.wMonth > 12
			|| st.wYear > 9999 || st.wHour > 23 || st.wMinute > 59 || st.wSecond > 59 || st.wMilliseconds > 999)
			return L"N/A";

		std::wstring_view wsvFmt;
		switch (dwFormat) {
		case 0:	//0:Month/Day/Year HH:MM:SS.mmm.
			wsvFmt = L"{1:02d}{7}{0:02d}{7}{2} {3:02d}:{4:02d}:{5:02d}.{6:03d}";
			break;
		case 1: //1:Day/Month/Year HH:MM:SS.mmm.
			wsvFmt = L"{0:02d}{7}{1:02d}{7}{2} {3:02d}:{4:02d}:{5:02d}.{6:03d}";
			break;
		case 2: //2:Year/Month/Day HH:MM:SS.mmm.
			wsvFmt = L"{2}{7}{1:02d}{7}{0:02d} {3:02d}:{4:02d}:{5:02d}.{6:03d}";
			break;
		default:
			break;
		}

		return std::vformat(wsvFmt, std::make_wformat_args(st.wDay, st.wMonth, st.wYear,
			st.wHour, st.wMinute, st.wSecond, st.wMilliseconds, wchSepar));
	}

	[[nodiscard]] auto FileTimeToString(FILETIME ft, DWORD dwFormat, wchar_t wchSepar) -> std::wstring {
		if (SYSTEMTIME st; ::FileTimeToSystemTime(&ft, &st) != FALSE) {
			return SystemTimeToString(st, dwFormat, wchSepar);
		}

		return L"N/A";
	}

	template<typename T>
		requires (std::same_as<T, __time32_t> || std::same_as<T, __time64_t>)
	[[nodiscard]] auto StringToTimeT(std::wstring_view wsv, DWORD dwDateFormat) -> std::optional<T> {
		//The number of seconds since midnight January 1st 1970 UTC.
		const auto optSysTime = StringToSystemTime(wsv, dwDateFormat);
		if (!optSysTime || optSysTime->wYear < 1970) {
			return std::nullopt;
		}

		FILETIME ftTime;
		if (::SystemTimeToFileTime(&*optSysTime, &ftTime) == FALSE) {
			return std::nullopt;
		}

		//Convert ticks to seconds and adjust epoch.
		LARGE_INTEGER lTicks { .LowPart { ftTime.dwLowDateTime }, .HighPart { static_cast<LONG>(ftTime.dwHighDateTime) } };
		lTicks.QuadPart /= g_u32FTTicksPerSec;
		lTicks.QuadPart -= g_u64UnixEpochDiff;
		if (lTicks.QuadPart < 0 || lTicks.QuadPart >= (std::numeric_limits<T>::max)()) {
			return std::nullopt;
		}

		return static_cast<T>(lTicks.QuadPart);
	}

	template<typename T>
		requires (std::same_as<T, __time32_t> || std::same_as<T, __time64_t>)
	[[nodiscard]] auto TimeTToString(T tTime, DWORD dwDateFormat, wchar_t wchDateSepar) -> std::wstring {
		if (tTime < 0) {
			return L"N/A";
		}

		//Convert to FILETIME.
		const auto llTicks = g_i64FileTime1970Ticks + (static_cast<std::int64_t>(tTime) * static_cast<std::int64_t>(g_u32FTTicksPerSec));
		return FileTimeToString(std::bit_cast<FILETIME>(static_cast<std::uint64_t>(llTicks)), dwDateFormat, wchDateSepar);
	}

	//String of a date/time in the given format with the given date separator.
	[[nodiscard]] auto GetDateFormatString(DWORD dwFormat, wchar_t wchSepar) -> std::wstring {
		std::wstring_view wsvFmt;
		switch (dwFormat) {
		case 0:	//Month-Day-Year.
			wsvFmt = L"MM{0}DD{0}YYYY HH:MM:SS.mmm";
			break;
		case 1: //Day-Month-Year.
			wsvFmt = L"DD{0}MM{0}YYYY HH:MM:SS.mmm";
			break;
		case 2:	//Year-Month-Day.
			wsvFmt = L"YYYY{0}MM{0}DD HH:MM:SS.mmm";
			break;
		default:
			DBG_REPORT(L"Wrong format.");
			break;
		}

		return std::vformat(wsvFmt, std::make_wformat_args(wchSepar));
	}

	template<typename T>
	[[nodiscard]] auto RangeToVecBytes(const T& TData) -> std::vector<std::byte> {
		const std::byte* pBegin;
		const std::byte* pEnd;
		if constexpr (std::is_same_v<T, std::string>) {
			pBegin = reinterpret_cast<const std::byte*>(TData.data());
			pEnd = pBegin + TData.size();
		}
		else if constexpr (std::is_same_v<T, std::wstring>) {
			pBegin = reinterpret_cast<const std::byte*>(TData.data());
			pEnd = pBegin + (TData.size() * sizeof(wchar_t));
		}
		else {
			pBegin = reinterpret_cast<const std::byte*>(&TData);
			pEnd = pBegin + sizeof(TData);
		}

		return { pBegin, pEnd };
	}

	[[nodiscard]] auto GetLocale() -> const std::locale& {
		static const auto loc { std::locale("en_US.UTF-8") };
		return loc;
	}

	//Returns hInstance of the current module, whether it is a .exe or .dll.
	[[nodiscard]] auto GetCurrModuleHinst() -> HINSTANCE {
		HINSTANCE hInst { };
		::GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
			reinterpret_cast<LPCWSTR>(&GetCurrModuleHinst), &hInst);
		return hInst;
	};

	//Replicates GET_X_LPARAM macro from windowsx.h.
	[[nodiscard]] constexpr int GetXLPARAM(LPARAM lParam) {
		return static_cast<int>(static_cast<short>(static_cast<DWORD_PTR>(lParam) & 0xFFFFU));
	}

	//Replicates GET_Y_LPARAM macro from windowsx.h.
	[[nodiscard]] constexpr int GetYLPARAM(LPARAM lParam) {
		return GetXLPARAM(static_cast<DWORD_PTR>(lParam) >> 16);
	}

	[[nodiscard]] constexpr auto MulDivu64(std::uint64_t u64Number, std::uint64_t u64Numerator, std::uint64_t u64Denominator)noexcept
		-> std::uint64_t {
		constexpr auto u64Max = (std::numeric_limits<std::uint64_t>::max)();
		if (u64Denominator == 0) {
			return u64Max;
		}

		if (u64Number == 0 || u64Numerator == 0) {
			return 0;
		}

	#if defined(_M_X64) //_umul128 and _udiv128 only exist for x64.
		if (!std::is_constant_evaluated()) {
			std::uint64_t u64High { };
			const auto u64Low = _umul128(u64Number, u64Numerator, &u64High);
			if (u64High >= u64Denominator) {
				return u64Max; //Result exceeds 64 bits; saturate cleanly like Win32 ::MulDiv.
			}

			std::uint64_t u64Rem { };
			auto u64Res = _udiv128(u64High, u64Low, u64Denominator, &u64Rem);
			const auto u64Half = (u64Denominator / 2ULL) + (u64Denominator & 1ULL);
			if (u64Rem >= u64Half && u64Res < u64Max) {
				++u64Res;
			}
			return u64Res;
		}
	#endif

		//Portable/constexpr fallback: split into high/low 32-bit halves for exact 128-bit integer math.
		const auto u64AHi = u64Number >> 32;
		const auto u64ALo = u64Number & 0xFFFFFFFFULL;
		const auto u64BHi = u64Numerator >> 32;
		const auto u64BLo = u64Numerator & 0xFFFFFFFFULL;

		const auto u64P0 = u64ALo * u64BLo;
		const auto u64P1 = u64ALo * u64BHi;
		const auto u64P2 = u64AHi * u64BLo;
		const auto u64P3 = u64AHi * u64BHi;

		const auto u64Mid1 = (u64P0 >> 32) + (u64P1 & 0xFFFFFFFFULL) + (u64P2 & 0xFFFFFFFFULL);
		const auto u64Low = (u64Mid1 << 32) | (u64P0 & 0xFFFFFFFFULL);
		auto u64High = u64P3 + (u64P1 >> 32) + (u64P2 >> 32) + (u64Mid1 >> 32);

		if (u64High >= u64Denominator) {
			return u64Max;
		}

		//Bitwise long division for 128-bit [u64High:u64Low] / u64Denominator.
		std::uint64_t u64Res { };
		std::uint64_t u64Rem { u64High };
		for (int i = 63; i >= 0; --i) {
			const auto u64Carry = u64Rem >> 63;
			u64Rem = (u64Rem << 1) | ((u64Low >> i) & 1ULL);
			if (u64Carry != 0 || u64Rem >= u64Denominator) {
				u64Rem -= u64Denominator;
				u64Res |= (1ULL << i);
			}
		}

		const auto u64Half = (u64Denominator / 2ULL) + (u64Denominator & 1ULL);
		if (u64Rem >= u64Half && u64Res < u64Max) {
			++u64Res;
		}

		return u64Res;
	}

	[[nodiscard]] constexpr auto IsUTF16Surrogate(wchar_t wch)noexcept {
		return wch >= 0xD800 && wch <= 0xDFFF;
	}

	[[nodiscard]] constexpr auto IsUTF16HighSurrogate(wchar_t wch)noexcept {
		return wch >= 0xD800 && wch <= 0xDBFF;
	};

	[[nodiscard]] constexpr auto IsUTF16LowSurrogate(wchar_t wch)noexcept {
		return wch >= 0xDC00 && wch <= 0xDFFF;
	};

	[[nodiscard]] constexpr bool IsUnaryOper(EHexOperMode eOperMode) {
		using enum EHexOperMode;
		return (eOperMode == OPER_NOT || eOperMode == OPER_BITREV || eOperMode == OPER_SWAP);
	}

	template<ut::TSize1248 T> //Safely returns typed operation data or empty type value.
	[[nodiscard]] __forceinline T LoadOperData(const HEXMODIFY& hm) {
		assert(IsUnaryOper(hm.eOperMode) || hm.spnOperData.size() >= sizeof(T));
		return (hm.spnOperData.size() >= sizeof(T)) ? ut::LoadUnaligned<T>(hm.spnOperData.data()) : T { };
	}

	class CSafeRedraw {
	public:
		CSafeRedraw(IHexCtrl* pHexCtrl) : m_pHexCtrl(pHexCtrl) { m_pHexCtrl->SetRedraw(false); }
		~CSafeRedraw() { m_pHexCtrl->SetRedraw(true); }
	private:
		IHexCtrl* m_pHexCtrl;
	};
}

namespace HEXCTRL::INTERNAL::GDIUT { //Windows GDI related stuff.
	auto DefWndProc(const MSG& msg) -> LRESULT {
		return ::DefWindowProcW(msg.hwnd, msg.message, msg.wParam, msg.lParam);
	}

	template<typename T>
	auto CALLBACK WndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)->LRESULT {
		//Different IHexCtrl objects will share the same WndProc<ExactTypeHere> function.
		//Hence, the map is needed to differentiate these objects. 
		//The DlgProc<T> works absolutely the same way.
		static std::unordered_map<HWND, T*> uMap;

		//CREATESTRUCTW::lpCreateParams always possesses `this` pointer, passed to the CreateWindowExW
		//function as lpParam. We save it to the static uMap to have access to this->ProcessMsg() method.
		if (uMsg == WM_CREATE) {
			const auto lpCS = reinterpret_cast<LPCREATESTRUCTW>(lParam);
			if (lpCS->lpCreateParams != nullptr) {
				uMap[hWnd] = reinterpret_cast<T*>(lpCS->lpCreateParams);
			}
		}

		if (const auto it = uMap.find(hWnd); it != uMap.end()) {
			const auto ret = it->second->ProcessMsg({ .hwnd { hWnd }, .message { uMsg },
				.wParam { wParam }, .lParam { lParam } });
			if (uMsg == WM_NCDESTROY) { //Remove hWnd from the map on window destruction.
				uMap.erase(it);
			}
			return ret;
		}

		return ::DefWindowProcW(hWnd, uMsg, wParam, lParam);
	}

	template<typename T>
	auto CALLBACK DlgProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)->INT_PTR {
		//DlgProc should return zero for all non-processed messages.
		//In that case messages will be processed by Windows default dialog proc.
		//Non-processed messages should not be passed neither to DefWindowProcW nor to DefDlgProcW.
		//Processed messages should return any non-zero value, depending on message type.

		static std::unordered_map<HWND, T*> uMap;

		//DialogBoxParamW and CreateDialogParamW dwInitParam arg is sent with WM_INITDIALOG as lParam.
		if (uMsg == WM_INITDIALOG) {
			if (lParam != 0) {
				uMap[hWnd] = reinterpret_cast<T*>(lParam);
			}
		}

		if (const auto it = uMap.find(hWnd); it != uMap.end()) {
			const auto ret = it->second->ProcessMsg({ .hwnd { hWnd }, .message { uMsg },
				.wParam { wParam }, .lParam { lParam } });
			if (uMsg == WM_NCDESTROY) { //Remove hWnd from the map on dialog destruction.
				uMap.erase(it);
			}
			return ret;
		}

		return 0;
	}

	[[nodiscard]] auto GetDPIScaleForHWND(HWND hWnd) -> float {
		return static_cast<float>(::GetDpiForWindow(hWnd)) / USER_DEFAULT_SCREEN_DPI; //High-DPI scale factor for window.
	}

	//Get GDI font size in points from the size in pixels.
	[[nodiscard]] auto FontPointsFromPixels(long iSizePixels) -> float {
		constexpr auto flPointsInPixel = 72.F / USER_DEFAULT_SCREEN_DPI;
		return std::abs(iSizePixels) * flPointsInPixel;
	}

	//Get GDI font size in pixels from the size in points.
	[[nodiscard]] auto FontPixelsFromPoints(float flSizePoints) -> long {
		constexpr auto flPixelsInPoint = USER_DEFAULT_SCREEN_DPI / 72.F;
		return std::lround(flSizePoints * flPixelsInPoint);
	}

	//iDirection: 1:UP, -1:DOWN, -2:LEFT, 2:RIGHT.
	[[nodiscard]] auto CreateArrowBitmap(HDC hDC, DWORD dwWidth, DWORD dwHeight, int iDirection, COLORREF clrBk, COLORREF clrArrow) -> HBITMAP {
		//Make the width and height even numbers, to make it easier drawing an isosceles triangle.
		const int iWidth = dwWidth - (dwWidth % 2);
		const int iHeight = dwHeight - (dwHeight % 2);

		POINT ptArrow[3] { }; //Arrow coordinates within the bitmap.
		switch (iDirection) {
		case -2: //LEFT.
			ptArrow[0] = { .x { iWidth / 4 }, .y { iHeight / 2 } };
			ptArrow[1] = { .x { iWidth / 2 }, .y { iHeight / 4 } };
			ptArrow[2] = { .x { iWidth / 2 }, .y { iHeight - (iHeight / 4) } };
			break;
		case 1: //UP.
			ptArrow[0] = { .x { iWidth / 2 }, .y { iHeight / 4 } };
			ptArrow[1] = { .x { iWidth / 4 }, .y { iHeight / 2 } };
			ptArrow[2] = { .x { iWidth - (iWidth / 4) }, .y { iHeight / 2 } };
			break;
		case 2: //RIGHT.
			ptArrow[0] = { .x { iWidth / 2 }, .y { iHeight / 4 } };
			ptArrow[1] = { .x { iWidth / 2 }, .y { iHeight - (iHeight / 4) } };
			ptArrow[2] = { .x { iWidth - (iWidth / 4) }, .y { iHeight / 2 } };
			break;
		case -1: //DOWN.
			ptArrow[0] = { .x { iWidth / 4 }, .y { iHeight / 2 } };
			ptArrow[1] = { .x { iWidth - (iWidth / 4) }, .y { iHeight / 2 } };
			ptArrow[2] = { .x { iWidth / 2 }, .y { iHeight - (iHeight / 4) } };
			break;
		default:
			break;
		}

		const auto hdcMem = ::CreateCompatibleDC(hDC);
		const auto hBMPArrow = ::CreateCompatibleBitmap(hDC, dwWidth, dwHeight);
		const auto hOldBmp = ::SelectObject(hdcMem, hBMPArrow);
		const RECT rcFill { .right { static_cast<int>(dwWidth) }, .bottom { static_cast<int>(dwHeight) } };
		::SetBkColor(hdcMem, clrBk); //SetBkColor+ExtTextOutW=FillSolidRect behavior.
		::ExtTextOutW(hdcMem, 0, 0, ETO_OPAQUE, &rcFill, nullptr, 0, nullptr);
		const auto hBrushArrow = ::CreateSolidBrush(clrArrow);
		const auto hOldBrush = ::SelectObject(hdcMem, hBrushArrow);
		const auto hPenArrow = ::CreatePen(PS_SOLID, 1, clrArrow);
		const auto hOldPen = ::SelectObject(hdcMem, hPenArrow);
		::Polygon(hdcMem, ptArrow, 3); //Draw an arrow.
		::SelectObject(hdcMem, hOldPen);
		::SelectObject(hdcMem, hOldBrush);
		::SelectObject(hdcMem, hOldBmp);
		::DeleteObject(hBrushArrow);
		::DeleteObject(hPenArrow);
		::DeleteDC(hdcMem);

		return hBMPArrow;
	}

	/*********************************************************************************************
	* @brief OPENFILEDLG struct for the OpenFileDlg function.
	* @param spnFilter Array of COMDLG_FILTERSPEC structs, specifying file extension filters.
	* @param dwFlags Combination of the _FILEOPENDIALOGOPTIONS enum flags.
	* @param hWndParent Parent window handle.
	* @param pfnOnBeforeDlg Callback, that is called before the dialog is shown.
	* @param uzDataBeforeDlg User defined data to pass to the pfnOnBeforeDlg callback.
	* @param pfnOnAfterDlg Callback, that is called after the dialog is shown.
	* @param uzDataAfterDlg User defined data to pass to the pfnOnAfterDlg callback.
	* @returns std::optional of std:vector<std::wstring>, or std::nullopt if Cancel was pressed.
	*********************************************************************************************/
	struct OPENFILEDLG {
		std::span<const COMDLG_FILTERSPEC> spnFilter; //Array of file extension filters.
		DWORD dwFlags { FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST | FOS_FILEMUSTEXIST | FOS_DONTADDTORECENT };
		HWND hWndParent { }; //Parent window handle.
		void(*pfnOnBeforeDlg)(IFileOpenDialog*, uintptr_t) { }; //Callback, before dialog is shown.
		uintptr_t uzDataBeforeDlg { }; //User defined data to pass to the pfnOnBeforeDlg callback.
		void(*pfnOnAfterDlg)(IFileOpenDialog*, uintptr_t) { };  //Callback, after "Open" button is clicked.
		uintptr_t uzDataAfterDlg { }; //User defined data to pass to the pfnOnAfterDlg callback.
	};

	/*********************************************************************************************
	* @brief Open file(s) dialog.
	* @returns std::optional of std:vector<std::wstring>, or std::nullopt if Cancel was pressed.
	*********************************************************************************************/
	[[nodiscard]] auto OpenFileDlg(const OPENFILEDLG& ofd) -> std::optional<std::vector<std::wstring>> {
		IFileOpenDialog *pFOD;
		if (::CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_IFileOpenDialog,
			reinterpret_cast<void**>(&pFOD)) != S_OK) {
			return std::nullopt;
		}

		const std::unique_ptr < IFileOpenDialog, decltype([](IFileOpenDialog* pFOD) { pFOD->Release(); }) > upFOD(pFOD);
		DWORD dwFlagsCurr { };
		upFOD->GetOptions(&dwFlagsCurr);
		upFOD->SetOptions(dwFlagsCurr | ofd.dwFlags);
		upFOD->SetFileTypes(static_cast<UINT>(ofd.spnFilter.size()), ofd.spnFilter.data());

		if (ofd.pfnOnBeforeDlg != nullptr) {
			ofd.pfnOnBeforeDlg(upFOD.get(), ofd.uzDataBeforeDlg);
		}

		if (upFOD->Show(ofd.hWndParent) != S_OK) { //Cancel was pressed.
			return std::nullopt;
		}

		if (ofd.pfnOnAfterDlg != nullptr) {
			ofd.pfnOnAfterDlg(upFOD.get(), ofd.uzDataAfterDlg);
		}

		IShellItemArray* pShIA;
		if (upFOD->GetResults(&pShIA) != S_OK) {
			return std::nullopt;
		}

		const std::unique_ptr < IShellItemArray, decltype([](IShellItemArray* pShIA) { pShIA->Release(); }) > upShIA(pShIA);
		DWORD dwCount { };
		upShIA->GetCount(&dwCount);
		if (dwCount == 0) {
			return std::nullopt;
		}

		std::vector<std::wstring> vecRet;
		vecRet.reserve(dwCount);
		for (auto iFileIdx { 0U }; iFileIdx < dwCount; ++iFileIdx) {
			IShellItem* pShI;
			if (upShIA->GetItemAt(iFileIdx, &pShI) != S_OK) {
				continue;
			}

			const std::unique_ptr < IShellItem, decltype([](IShellItem* pShI) { pShI->Release(); }) > upShI(pShI);
			wchar_t* pwszPath { };
			if (upShI->GetDisplayName(SIGDN_FILESYSPATH, &pwszPath) != S_OK) {
				continue;
			}

			vecRet.emplace_back(pwszPath);
			::CoTaskMemFree(pwszPath);
		}

		return vecRet;
	}


	class CPoint final : public POINT {
	public:
		constexpr CPoint()noexcept : POINT { } { }
		constexpr CPoint(POINT pt)noexcept : POINT { pt } { }
		constexpr CPoint(int x, int y)noexcept : POINT { .x { x }, .y { y } } { }
		constexpr ~CPoint() = default;
		constexpr operator LPPOINT()noexcept { return this; }
		constexpr operator const POINT*()const noexcept { return this; }
		[[nodiscard]] constexpr bool operator==(const CPoint& rhs)const noexcept { return x == rhs.x && y == rhs.y; }
		[[nodiscard]] constexpr CPoint operator+(POINT pt)const noexcept { return { x + pt.x, y + pt.y }; }
		[[nodiscard]] constexpr CPoint operator-(POINT pt)const noexcept { return { x - pt.x, y - pt.y }; }
		constexpr void Offset(int iX, int iY)noexcept { x += iX; y += iY; }
		constexpr void Offset(POINT pt)noexcept { Offset(pt.x, pt.y); }
	};

	class CRect final : public RECT {
	public:
		constexpr CRect()noexcept : RECT { } { }
		constexpr CRect(int iLeft, int iTop, int iRight, int iBottom)noexcept : RECT { .left { iLeft }, .top { iTop },
			.right { iRight }, .bottom { iBottom } } { }
		constexpr CRect(const RECT& rc)noexcept : RECT(rc) { }
		constexpr CRect(LPCRECT pRC)noexcept : CRect() { if (pRC != nullptr) { *this = *pRC; } }
		constexpr CRect(POINT pt, SIZE size)noexcept : RECT { .left { pt.x }, .top { pt.y }, .right { pt.x + size.cx },
			.bottom { pt.y + size.cy } } { }
		constexpr CRect(POINT topLeft, POINT botRight)noexcept : RECT { .left { topLeft.x }, .top { topLeft.y },
			.right { botRight.x }, .bottom { botRight.y } } { }
		constexpr ~CRect() = default;
		constexpr operator LPRECT()noexcept { return this; }
		constexpr operator LPCRECT()const noexcept { return this; }
		[[nodiscard]] constexpr bool operator==(const CRect& rhs)const noexcept {
			return left == rhs.left && top == rhs.top && right == rhs.right && bottom == rhs.bottom;
		}
		constexpr CRect& operator=(const RECT& rhs)noexcept {
			left = rhs.left; top = rhs.top; right = rhs.right; bottom = rhs.bottom;
			return *this;
		}
		[[nodiscard]] constexpr auto BottomRight()const noexcept -> CPoint { return { right, bottom }; }
		constexpr void DeflateRect(int x, int y)noexcept { InflateRect(-x, -y); }
		constexpr void DeflateRect(SIZE size)noexcept { InflateRect(-size.cx, -size.cy); }
		constexpr void DeflateRect(LPCRECT pRC)noexcept {
			if (pRC == nullptr) { return; }
			left += pRC->left; top += pRC->top; right -= pRC->right; bottom -= pRC->bottom;
		}
		constexpr void DeflateRect(int l, int t, int r, int b)noexcept { left += l; top += t; right -= r; bottom -= b; }
		[[nodiscard]] constexpr int Height()const noexcept { return bottom - top; }
		constexpr void InflateRect(int x, int y)noexcept { left -= x; top -= y; right += x; bottom += y; }
		[[nodiscard]] constexpr bool IsRectEmpty()const noexcept { return right <= left || bottom <= top; }
		[[nodiscard]] constexpr bool IsRectNull()const noexcept { return left == 0 && right == 0 && top == 0 && bottom == 0; }
		constexpr void OffsetRect(int x, int y)noexcept { left += x; right += x; top += y; bottom += y; }
		constexpr void OffsetRect(POINT pt)noexcept { OffsetRect(pt.x, pt.y); }
		[[nodiscard]] constexpr bool PtInRect(POINT pt)const noexcept {
			return pt.x >= left && pt.y >= top && pt.x < right && pt.y < bottom;
		}
		constexpr void SetRect(int iLeft, int iTop, int iRight, int iBottom)noexcept {
			left = iLeft; top = iTop; right = iRight; bottom = iBottom;
		}
		constexpr void SetRectEmpty()noexcept { left = top = right = bottom = 0; }
		[[nodiscard]] constexpr auto TopLeft()const noexcept -> CPoint { return { left, top }; }
		[[nodiscard]] constexpr int Width()const noexcept { return right - left; }
	};


	class CSplitter final {
	public:
		static constexpr auto SPLITTER_MSG_RESIZEEND = 0x1U;
		enum class EAnchorSide : std::uint8_t { SIDE_LEFT, SIDE_TOP, SIDE_RIGHT, SIDE_BOTTOM };
		CSplitter() = default;
		CSplitter(const CSplitter&) = delete;
		CSplitter(CSplitter&&) = delete;
		~CSplitter();
		CSplitter& operator=(const CSplitter&) = delete;
		CSplitter& operator=(CSplitter&&) = delete;
		void AddItem(HWND hWndItem, bool fIsResize);
		void AddItem(int iItemID, bool fIsResize);
		void Initialize(HWND hWndHost, HWND hWndAnchor, EAnchorSide eSide, std::uint32_t u32Width = 10, std::uint32_t u32CtrlID = 0);
		void Initialize(HWND hWndHost, int iAnchorID, EAnchorSide eSide, std::uint32_t u32Width = 10, std::uint32_t u32CtrlID = 0);
		void SetEdges(int iMinEdge, int iMaxEdge);
		void Uninitialize();
	private:
		[[nodiscard]] bool IsCursorWE()const;
		[[nodiscard]] bool IsCurInSplitter()const;
		[[nodiscard]] bool IsLock()const;
		[[nodiscard]] bool IsSplitting()const; //Is splitting going on atm?
		void Lock();
		void Unlock();
		void WMMouseMove(int iX, int iY);
		bool WMLButtonDown();
		void WMLButtonUp();
		bool WMSetCursor(WPARAM wParam, LPARAM lParam);
		static auto CALLBACK SubclassProcHost(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam,
			UINT_PTR uIDSubclass, DWORD_PTR dwRefData)->LRESULT;
		static auto CALLBACK SubclassProcChild(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam,
			UINT_PTR uIDSubclass, DWORD_PTR dwRefData)->LRESULT;
	private:
		inline static CSplitter* m_pSplitterCurrentlyInUse { }; //The currently active splitter.
		struct ItemData {
			HWND hWnd { };      //Item window.
			bool fIsResize { }; //Is resize or move.
		};
		std::vector<ItemData> m_vecItems; //All items to resize/move.
		HWND m_hWndHost { };   //Host window.
		HWND m_hWndAnchor { }; //Anchor window, to work as a splitter basepoint.
		std::uint32_t m_u32WidthHalf { }; //Distance from the anchor-window's edge, where a cursor turns into a splitter (<->).
		POINT m_ptCurr { }; //Current cursor coordinates under the splitter area.
		std::uint32_t m_u32CtrlID { }; //Control ID of this splitter, to send notify messages from.
		int m_iMinEdge { }; //Minimum distance from the left (or top) side to stop splitting.
		int m_iMaxEdge { 0x7FFFFFFF }; //Maximum distance from the left (or top) side to stop splitting.
		EAnchorSide m_eAnchorSide { };
		bool m_fSplitting { };     //Left mouse is down for resize atm.
	};

	CSplitter::~CSplitter() {
		Uninitialize();
	}

	void CSplitter::AddItem(HWND hWndItem, bool fIsResize) {
		assert(::IsWindow(hWndItem));
		if (!::IsWindow(hWndItem) || hWndItem == m_hWndAnchor)
			return;

		if (std::ranges::any_of(m_vecItems, [hWndItem](HWND hWnd) { return hWnd == hWndItem; }, &ItemData::hWnd)) {
			return;
		}

		::SetWindowSubclass(hWndItem, SubclassProcChild, reinterpret_cast<UINT_PTR>(this), reinterpret_cast<UINT_PTR>(this));
		m_vecItems.emplace_back(hWndItem, fIsResize);
	}

	void CSplitter::AddItem(int iItemID, bool fIsResize) {
		AddItem(::GetDlgItem(m_hWndHost, iItemID), fIsResize);
	}

	void CSplitter::Initialize(HWND hWndHost, HWND hWndAnchor, EAnchorSide eSide, std::uint32_t u32Width, std::uint32_t u32CtrlID) {
		Uninitialize();
		assert(::IsWindow(hWndHost));
		assert(::IsWindow(hWndAnchor));
		m_hWndHost = hWndHost;
		m_hWndAnchor = hWndAnchor;
		m_eAnchorSide = eSide;
		m_u32WidthHalf = u32Width / 2;
		m_u32CtrlID = u32CtrlID;
		::SetWindowSubclass(m_hWndHost, SubclassProcHost, reinterpret_cast<UINT_PTR>(this), reinterpret_cast<UINT_PTR>(this));
		::SetWindowSubclass(m_hWndAnchor, SubclassProcChild, reinterpret_cast<UINT_PTR>(this), reinterpret_cast<UINT_PTR>(this));
	}

	void CSplitter::Initialize(HWND hWndHost, int iAnchorID, EAnchorSide eSide, std::uint32_t u32Width, std::uint32_t u32CtrlID) {
		Initialize(hWndHost, ::GetDlgItem(hWndHost, iAnchorID), eSide, u32Width, u32CtrlID);
	}

	void CSplitter::SetEdges(int iMinEdge, int iMaxEdge) {
		m_iMinEdge = iMinEdge;
		m_iMaxEdge = iMaxEdge;
	}

	void CSplitter::Uninitialize() {
		if (m_hWndHost == nullptr)
			return;

		if (IsSplitting()) {
			m_fSplitting = false;
			if (::GetCapture() == m_hWndHost) {
				::ReleaseCapture();
			}
		}

		if (m_pSplitterCurrentlyInUse == this) {
			Unlock();
		}

		::RemoveWindowSubclass(m_hWndHost, SubclassProcHost, reinterpret_cast<UINT_PTR>(this));
		::RemoveWindowSubclass(m_hWndAnchor, SubclassProcChild, reinterpret_cast<UINT_PTR>(this));

		for (const auto& item : m_vecItems) {
			::RemoveWindowSubclass(item.hWnd, SubclassProcChild, reinterpret_cast<UINT_PTR>(this));
		}

		m_vecItems.clear();
		m_hWndHost = nullptr;
		m_hWndAnchor = nullptr;
	}

	//Private methods.

	bool CSplitter::IsCursorWE()const {
		using enum EAnchorSide;
		return m_eAnchorSide == SIDE_LEFT || m_eAnchorSide == SIDE_RIGHT;
	}

	bool CSplitter::IsCurInSplitter()const {
		CRect rcAnchorWnd;
		::GetWindowRect(m_hWndAnchor, &rcAnchorWnd);
		::MapWindowPoints(nullptr, m_hWndHost, reinterpret_cast<LPPOINT>(&rcAnchorWnd), 2);

		CRect rcSplitter;
		using enum EAnchorSide;
		switch (m_eAnchorSide) {
		case SIDE_LEFT:
			rcSplitter.SetRect(rcAnchorWnd.left - m_u32WidthHalf, rcAnchorWnd.top,
			rcAnchorWnd.left + m_u32WidthHalf, rcAnchorWnd.bottom);
			break;
		case SIDE_TOP:
			rcSplitter.SetRect(rcAnchorWnd.left, rcAnchorWnd.top - m_u32WidthHalf,
				rcAnchorWnd.right, rcAnchorWnd.top + m_u32WidthHalf);
			break;
		case SIDE_RIGHT:
			rcSplitter.SetRect(rcAnchorWnd.right - m_u32WidthHalf, rcAnchorWnd.top,
				rcAnchorWnd.right + m_u32WidthHalf, rcAnchorWnd.bottom);
			break;
		case SIDE_BOTTOM:
			rcSplitter.SetRect(rcAnchorWnd.left, rcAnchorWnd.bottom - m_u32WidthHalf,
				rcAnchorWnd.right, rcAnchorWnd.bottom + m_u32WidthHalf);
			break;
		default:
			break;
		}

		POINT pt;
		::GetCursorPos(&pt);
		::ScreenToClient(m_hWndHost, &pt);

		return rcSplitter.PtInRect(pt);
	}

	bool CSplitter::IsLock()const {
		//Locking mechanism is needed to avoid Set/ReleaseCapture interference 
		//between two or more splitters in the same window.
		return m_pSplitterCurrentlyInUse != nullptr && m_pSplitterCurrentlyInUse != this;
	}

	bool CSplitter::IsSplitting()const {
		return m_fSplitting;
	}

	void CSplitter::Lock() {
		m_pSplitterCurrentlyInUse = this;
	}

	void CSplitter::Unlock() {
		m_pSplitterCurrentlyInUse = nullptr;
	}

	bool CSplitter::WMLButtonDown() {
		if (IsLock() || !IsCurInSplitter()) {
			return false;
		}

		POINT pt;
		::GetCursorPos(&pt);
		::ScreenToClient(m_hWndHost, &pt);
		m_ptCurr = pt;
		m_fSplitting = true;
		Lock();
		::SetCapture(m_hWndHost);
		return true;
	}

	void CSplitter::WMLButtonUp() {
		if (IsLock() || !IsSplitting()) {
			return;
		}

		m_fSplitting = false;
		Unlock();
		if (::GetCapture() == m_hWndHost) {
			::ReleaseCapture();
		}

		if (m_u32CtrlID != 0) {
			const NMHDR hdr = { .idFrom { m_u32CtrlID }, .code { SPLITTER_MSG_RESIZEEND } };
			::SendMessageW(m_hWndHost, WM_NOTIFY, m_u32CtrlID, reinterpret_cast<WPARAM>(&hdr));
		}
	}

	void CSplitter::WMMouseMove(int iX, int iY) {
		if (IsLock() || !IsSplitting()) {
			return;
		}

		auto iOffsetX = iX - m_ptCurr.x;
		auto iOffsetY = iY - m_ptCurr.y;
		if (iOffsetX == 0 && iOffsetY == 0) {
			return;
		}

		CRect rcAnchorWnd;
		::GetWindowRect(m_hWndAnchor, &rcAnchorWnd);
		::MapWindowPoints(nullptr, m_hWndHost, reinterpret_cast<LPPOINT>(&rcAnchorWnd), 2);

		using enum EAnchorSide;
		switch (m_eAnchorSide) {
		case SIDE_LEFT: {
			const auto iNewLeft = std::clamp<int>(rcAnchorWnd.left + iOffsetX, m_iMinEdge, m_iMaxEdge);
			iOffsetX = iNewLeft - rcAnchorWnd.left;
			iOffsetY = 0;
			rcAnchorWnd.left = iNewLeft;
			break;
		}
		case SIDE_TOP: {
			const auto iNewTop = std::clamp<int>(rcAnchorWnd.top + iOffsetY, m_iMinEdge, m_iMaxEdge);
			iOffsetX = 0;
			iOffsetY = iNewTop - rcAnchorWnd.top;
			rcAnchorWnd.top = iNewTop;
			break;
		}
		case SIDE_RIGHT: {
			const auto iNewRight = std::clamp<int>(rcAnchorWnd.right + iOffsetX, m_iMinEdge, m_iMaxEdge);
			iOffsetX = iNewRight - rcAnchorWnd.right;
			iOffsetY = 0;
			rcAnchorWnd.right = iNewRight;
			break;
		}
		case SIDE_BOTTOM: {
			const auto iNewBottom = std::clamp<int>(rcAnchorWnd.bottom + iOffsetY, m_iMinEdge, m_iMaxEdge);
			iOffsetX = 0;
			iOffsetY = iNewBottom - rcAnchorWnd.bottom;
			rcAnchorWnd.bottom = iNewBottom;
			break;
		}
		default:
			return;
		}

		if (iOffsetX == 0 && iOffsetY == 0) {
			return;
		}

		auto hdwp = ::BeginDeferWindowPos(static_cast<int>(m_vecItems.size() + 1)); //+1 is the m_hWndAnchor itself.
		hdwp = ::DeferWindowPos(hdwp, m_hWndAnchor, nullptr, rcAnchorWnd.left, rcAnchorWnd.top,
			rcAnchorWnd.Width(), rcAnchorWnd.Height(), SWP_NOACTIVATE | SWP_NOZORDER);

		for (const auto& [hWnd, fIsResize] : m_vecItems) {
			CRect rcWnd;
			::GetWindowRect(hWnd, &rcWnd);
			::MapWindowPoints(nullptr, m_hWndHost, reinterpret_cast<LPPOINT>(&rcWnd), 2);

			switch (m_eAnchorSide) {
			case SIDE_LEFT:
				if (fIsResize) {
					rcWnd.right += iOffsetX;
				}
				else {
					rcWnd.OffsetRect(iOffsetX, 0);
				}
				break;
			case SIDE_TOP:
				if (fIsResize) {
					rcWnd.bottom += iOffsetY;
				}
				else {
					rcWnd.OffsetRect(0, iOffsetY);
				}
				break;
			case SIDE_RIGHT:
				if (fIsResize) {
					rcWnd.left += iOffsetX;
				}
				else {
					rcWnd.OffsetRect(iOffsetX, 0);
				}
				break;
			case SIDE_BOTTOM:
				if (fIsResize) {
					rcWnd.top += iOffsetY;
				}
				else {
					rcWnd.OffsetRect(0, iOffsetY);
				}
				break;
			default:
				break;
			}

			hdwp = ::DeferWindowPos(hdwp, hWnd, nullptr, rcWnd.left, rcWnd.top,
						rcWnd.Width(), rcWnd.Height(), SWP_NOACTIVATE | SWP_NOZORDER);
		}

		m_ptCurr.x += iOffsetX;
		m_ptCurr.y += iOffsetY;
		::EndDeferWindowPos(hdwp);
	}

	bool CSplitter::WMSetCursor([[maybe_unused]] WPARAM wParam, [[maybe_unused]] LPARAM lParam) {
		if (IsLock() || IsSplitting()) {
			return false;
		}

		if (IsCurInSplitter()) {
			static const auto hCurResizeWE =
				static_cast<HCURSOR>(::LoadImageW(nullptr, IDC_SIZEWE, IMAGE_CURSOR, 0, 0, LR_SHARED));
			static const auto hCurResizeNS =
				static_cast<HCURSOR>(::LoadImageW(nullptr, IDC_SIZENS, IMAGE_CURSOR, 0, 0, LR_SHARED));
			::SetCursor(IsCursorWE() ? hCurResizeWE : hCurResizeNS);
			return true;
		}

		return false;
	}

	auto CSplitter::SubclassProcHost(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam,
		[[maybe_unused]] UINT_PTR uIDSubclass, DWORD_PTR dwRefData)->LRESULT {
		switch (uMsg) {
		case WM_NCLBUTTONDOWN:
		case WM_LBUTTONDOWN:
			if (reinterpret_cast<CSplitter*>(dwRefData)->WMLButtonDown()) {
				return 0;
			}
			break;
		case WM_CAPTURECHANGED: //If Alt+Tab fires during splitting, we run WMLButtonUp().
		case WM_LBUTTONUP:
			reinterpret_cast<CSplitter*>(dwRefData)->WMLButtonUp();
			break;
		case WM_MOUSEMOVE:
			reinterpret_cast<CSplitter*>(dwRefData)->WMMouseMove(ut::GetXLPARAM(lParam), ut::GetYLPARAM(lParam));
			break;
		case WM_NCDESTROY:
			reinterpret_cast<CSplitter*>(dwRefData)->Uninitialize();
			break;
		case WM_SETCURSOR:
			if (reinterpret_cast<CSplitter*>(dwRefData)->WMSetCursor(wParam, lParam)) {
				return TRUE;
			}
			break;
		default:
			break;
		}

		return ::DefSubclassProc(hWnd, uMsg, wParam, lParam);
	}

	auto CSplitter::SubclassProcChild(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam,
		UINT_PTR uIDSubclass, DWORD_PTR dwRefData) -> LRESULT {
		switch (uMsg) {
		case WM_NCLBUTTONDOWN:
		case WM_LBUTTONDOWN:
			if (reinterpret_cast<CSplitter*>(dwRefData)->WMLButtonDown()) {
				return 0;
			}
			break;
		case WM_NCDESTROY:
			::RemoveWindowSubclass(hWnd, SubclassProcChild, uIDSubclass);
			break;
		default:
			break;
		}

		return ::DefSubclassProc(hWnd, uMsg, wParam, lParam);
	}


	class CDynLayout final {
	public:
		//Ratio settings, for how much to move or to resize child item when parent is resized.
		struct ItemRatio {
			[[nodiscard]] bool IsNull()const { return flXRatio == 0.F && flYRatio == 0.F; };
			float flXRatio { }; float flYRatio { };
		};
		struct MoveRatio : public ItemRatio { }; //To differentiate move from size in the AddItem.
		struct SizeRatio : public ItemRatio { };

		CDynLayout() = default;
		~CDynLayout();
		void AddItem(int iItemID, MoveRatio move, SizeRatio size);
		void AddItem(HWND hWndItem, MoveRatio move, SizeRatio size);
		void Enable(bool fTrack);
		void Initialize(HWND hWndHost); //This is the main method that should be called first.
		bool LoadFromResource(HINSTANCE hInstRes, const wchar_t* pwszResName);
		bool LoadFromResource(HINSTANCE hInstRes, UINT uResID);
		void Uninitialize();
		void UpdateItem(int iItemID, MoveRatio move, SizeRatio size);
		void UpdateItem(HWND hWndItem, MoveRatio move, SizeRatio size);

		//Static helper methods to use in the AddItem.
		[[nodiscard]] static MoveRatio MoveNone() { return { }; }
		[[nodiscard]] static MoveRatio MoveHorz(int iXRatio) {
			return { { .flXRatio { ToFlRatio(iXRatio) } } };
		}
		[[nodiscard]] static MoveRatio MoveVert(int iYRatio) {
			return { { .flYRatio { ToFlRatio(iYRatio) } } };
		}
		[[nodiscard]] static MoveRatio MoveHorzAndVert(int iXRatio, int iYRatio) {
			return { { .flXRatio { ToFlRatio(iXRatio) }, .flYRatio { ToFlRatio(iYRatio) } } };
		}
		[[nodiscard]] static SizeRatio SizeNone() { return { }; }
		[[nodiscard]] static SizeRatio SizeHorz(int iXRatio) {
			return { { .flXRatio { ToFlRatio(iXRatio) } } };
		}
		[[nodiscard]] static SizeRatio SizeVert(int iYRatio) {
			return { { .flYRatio { ToFlRatio(iYRatio) } } };
		}
		[[nodiscard]] static SizeRatio SizeHorzAndVert(int iXRatio, int iYRatio) {
			return { { .flXRatio { ToFlRatio(iXRatio) }, .flYRatio { ToFlRatio(iYRatio) } } };
		}
	private:
		void WMSize(int iWidth, int iHeight)const;
		static auto CALLBACK SubclassProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam,
			UINT_PTR uIDSubclass, DWORD_PTR dwRefData)->LRESULT;
	private:
		[[nodiscard]] static auto ToFlRatio(int iRatio) -> float {
			return std::clamp(iRatio, 0, 100) / 100.F;
		}
		struct ItemData {
			HWND hWnd { };   //Item window.
			RECT rcOrig { }; //Item original window rect after EnableTrack(true).
			MoveRatio move;  //How much to move the item.
			SizeRatio size;  //How much to resize the item.
		};
		HWND m_hWndHost { };   //Host window.
		RECT m_rcHostOrig { }; //Host original client area rect after EnableTrack(true).
		std::vector<ItemData> m_vecItems; //All items to resize/move.
		bool m_fTrack { };
	};

	CDynLayout::~CDynLayout() {
		Uninitialize();
	}

	void CDynLayout::AddItem(int iItemID, MoveRatio move, SizeRatio size) {
		AddItem(::GetDlgItem(m_hWndHost, iItemID), move, size);
	}

	void CDynLayout::AddItem(HWND hWndItem, MoveRatio move, SizeRatio size) {
		assert(hWndItem != nullptr);
		if (hWndItem == nullptr)
			return;

		m_vecItems.emplace_back(ItemData { .hWnd { hWndItem }, .move { move }, .size { size } });
	}

	void CDynLayout::Enable(bool fTrack) {
		m_fTrack = fTrack;
		if (m_fTrack) {
			::GetClientRect(m_hWndHost, &m_rcHostOrig);
			for (auto& [hWnd, rc, move, size] : m_vecItems) {
				::GetWindowRect(hWnd, &rc);
				::ScreenToClient(m_hWndHost, reinterpret_cast<LPPOINT>(&rc));
				::ScreenToClient(m_hWndHost, reinterpret_cast<LPPOINT>(&rc) + 1);
			}
		}
	}

	void CDynLayout::Initialize(HWND hWndHost) {
		assert(hWndHost != nullptr);
		if (m_hWndHost != nullptr) {
			Uninitialize();
		}

		m_hWndHost = hWndHost;
		::SetWindowSubclass(m_hWndHost, SubclassProc, reinterpret_cast<UINT_PTR>(this), 0);
	}

	bool CDynLayout::LoadFromResource(HINSTANCE hInstRes, const wchar_t* pwszResName) {
		assert(pwszResName != nullptr);
		if (pwszResName == nullptr)
			return false;

		assert(m_hWndHost != nullptr);
		if (m_hWndHost == nullptr)
			return false;

		const auto hDlgLayout = ::FindResourceW(hInstRes, pwszResName, L"AFX_DIALOG_LAYOUT");
		assert(hDlgLayout != nullptr);
		if (hDlgLayout == nullptr) { //No such resource found in the hInstRes.
			return false;
		}

		const auto hResData = ::LoadResource(hInstRes, hDlgLayout);
		assert(hResData != nullptr);
		if (hResData == nullptr)
			return false;

		const auto pResData = ::LockResource(hResData);
		assert(pResData != nullptr);
		if (pResData == nullptr)
			return false;

		const auto dwSizeRes = ::SizeofResource(hInstRes, hDlgLayout);
		const auto* pDataBegin = reinterpret_cast<WORD*>(pResData);
		const auto* const pDataEnd = reinterpret_cast<WORD*>(reinterpret_cast<std::byte*>(pResData) + dwSizeRes);

		assert(*pDataBegin == 0);
		if (*pDataBegin != 0) //The first WORD must be zero, it's a header (version number).
			return false;

		++pDataBegin; //Past the first WORD is the actual data.
		auto hWndChild = ::GetWindow(m_hWndHost, GW_CHILD); //First child window in the host window.
		while (pDataBegin + 4 <= pDataEnd) { //Actual AFX_DIALOG_LAYOUT data.
			if (hWndChild == nullptr)
				break;

			const auto wXMoveRatio = *pDataBegin++;
			const auto wYMoveRatio = *pDataBegin++;
			const auto wXSizeRatio = *pDataBegin++;
			const auto wYSizeRatio = *pDataBegin++;
			AddItem(hWndChild, MoveHorzAndVert(wXMoveRatio, wYMoveRatio), SizeHorzAndVert(wXSizeRatio, wYSizeRatio));
			hWndChild = ::GetWindow(hWndChild, GW_HWNDNEXT);
		}

		return true;
	}

	bool CDynLayout::LoadFromResource(HINSTANCE hInstRes, UINT uResID) {
		return LoadFromResource(hInstRes, MAKEINTRESOURCEW(uResID));
	}

	void CDynLayout::Uninitialize() {
		if (m_hWndHost == nullptr)
			return;

		::RemoveWindowSubclass(m_hWndHost, SubclassProc, reinterpret_cast<UINT_PTR>(this));
		m_vecItems.clear();
		m_hWndHost = nullptr;
	}

	void CDynLayout::UpdateItem(int iItemID, MoveRatio move, SizeRatio size) {
		UpdateItem(::GetDlgItem(m_hWndHost, iItemID), move, size);
	}

	void CDynLayout::UpdateItem(HWND hWndItem, MoveRatio move, SizeRatio size) {
		assert(hWndItem != nullptr);
		if (hWndItem == nullptr)
			return;

		auto it = std::find_if(m_vecItems.begin(), m_vecItems.end(), [=](const ItemData& id) {
			return id.hWnd == hWndItem; });
		assert(it != m_vecItems.end());
		if (it != m_vecItems.end()) {
			it->move = move;
			it->size = size;
		}
	}

	//Private methods.

	void CDynLayout::WMSize(int iWidth, int iHeight)const {
		if (!m_fTrack)
			return;

		const auto iHostWidth = m_rcHostOrig.right - m_rcHostOrig.left;
		const auto iHostHeight = m_rcHostOrig.bottom - m_rcHostOrig.top;
		const auto iDeltaX = iWidth - iHostWidth;
		const auto iDeltaY = iHeight - iHostHeight;

		const auto hDWP = ::BeginDeferWindowPos(static_cast<int>(m_vecItems.size()));
		for (const auto& [hWnd, rc, move, size] : m_vecItems) {
			const auto iNewLeft = static_cast<int>(rc.left + (iDeltaX * move.flXRatio));
			const auto iNewTop = static_cast<int>(rc.top + (iDeltaY * move.flYRatio));
			const auto iOrigWidth = rc.right - rc.left;
			const auto iOrigHeight = rc.bottom - rc.top;
			const auto iNewWidth = static_cast<int>(iOrigWidth + (iDeltaX * size.flXRatio));
			const auto iNewHeight = static_cast<int>(iOrigHeight + (iDeltaY * size.flYRatio));
			::DeferWindowPos(hDWP, hWnd, nullptr, iNewLeft, iNewTop, iNewWidth, iNewHeight, SWP_NOZORDER | SWP_NOACTIVATE);
		}
		::EndDeferWindowPos(hDWP);
	}

	auto CDynLayout::SubclassProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam, UINT_PTR uIDSubclass,
	 [[maybe_unused]] DWORD_PTR dwRefData)->LRESULT {
		switch (uMsg) {
		case WM_NCDESTROY:
			reinterpret_cast<CDynLayout*>(uIDSubclass)->Uninitialize();
			break;
		case WM_SIZE:
			reinterpret_cast<CDynLayout*>(uIDSubclass)->WMSize(LOWORD(lParam), HIWORD(lParam));
			break;
		default:
			break;
		}

		return ::DefSubclassProc(hWnd, uMsg, wParam, lParam);
	}


	class CLinkCtrl final {
	public:
		CLinkCtrl() = default;
		~CLinkCtrl();
		void Initialize(HWND hWndHost, HWND hWndLink, std::wstring_view wsvURL = { },
			COLORREF clrBk = RGB(240, 240, 240), COLORREF clrText = RGB(0, 50, 250));
		void Initialize(HWND hWndHost, int iLinkID, std::wstring_view wsvURL = { },
			COLORREF clrBk = RGB(240, 240, 240), COLORREF clrText = RGB(0, 50, 250));
		void Uninitialize();
		void WMDPIChanged(); //Should be hooked into the host window's WM_DPICHANGED handler.
	private:
		void CreateFonts();
		auto WMCtlColorStatic(WPARAM wParam, LPARAM lParam) -> INT_PTR;
		void WMLButtonDown(WPARAM wParam, LPARAM lParam);
		void WMLButtonUp(WPARAM wParam, LPARAM lParam);
		void WMMouseMove(WPARAM wParam, LPARAM lParam);
		auto WMSetCursor() -> INT_PTR;
		static auto CALLBACK SubclassProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam,
			UINT_PTR uIDSubclass, DWORD_PTR dwRefData)->LRESULT;
	private:
		std::wstring m_wstrURL;
		HWND m_hWndHost { };
		HWND m_hWndLink { };
		HFONT m_hFontDef { }; //Main default font of the link control, should not be deleted.
		HFONT m_hFontUnderline { };
		HBRUSH m_hbrBk { };
		COLORREF m_clrBk { };
		COLORREF m_clrText { };
		bool m_fHandCursor { }; //Is cursor a hand cursor atm?
		bool m_fLBDownLink { }; //Left button was pressed on the link static control.
	};

	CLinkCtrl::~CLinkCtrl() {
		Uninitialize();
	}

	void CLinkCtrl::Initialize(HWND hWndHost, HWND hWndLink, std::wstring_view wsvURL, COLORREF clrBk, COLORREF clrText) {
		assert(hWndHost != nullptr);
		assert(hWndLink != nullptr);
		m_hWndHost = hWndHost;
		m_hWndLink = hWndLink;
		m_clrBk = clrBk;
		m_clrText = clrText;
		m_hbrBk = ::CreateSolidBrush(m_clrBk);

		if (wsvURL.empty()) {
			wchar_t buff[512];
			::GetWindowTextW(m_hWndLink, buff, 512);
			m_wstrURL = buff;
		}
		else {
			m_wstrURL = wsvURL;
		}

		CreateFonts();
		::SetWindowSubclass(m_hWndHost, SubclassProc, reinterpret_cast<UINT_PTR>(this), 0);
	}

	void CLinkCtrl::Initialize(HWND hWndHost, int iLinkID, std::wstring_view wsvURL, COLORREF clrBk, COLORREF clrText) {
		Initialize(hWndHost, ::GetDlgItem(hWndHost, iLinkID), wsvURL, clrBk, clrText);
	}

	void CLinkCtrl::Uninitialize() {
		if (m_hWndHost == nullptr)
			return;

		::RemoveWindowSubclass(m_hWndHost, SubclassProc, reinterpret_cast<UINT_PTR>(this));
		::DeleteObject(m_hFontUnderline);
		::DeleteObject(m_hbrBk);
		m_hWndHost = nullptr;
	}

	void CLinkCtrl::WMDPIChanged() {
		//This method must be placed into the host window's WM_DPICHANGED handler,
		//to properly recreate link control's underline font when DPI changes.
		//Unfortunately, it doesn't work correctly when called from the SubclassProc.
		//The underline font, for some reason, remains with the size from the previous DPI.
		//This is the behavior at least in Windows 11. Looks like a Windows bug.

		CreateFonts();
	}

	//Private methods.

	void CLinkCtrl::CreateFonts() {
		m_hFontDef = reinterpret_cast<HFONT>(::SendMessageW(m_hWndLink, WM_GETFONT, 0, 0));
		LOGFONTW lf;
		::GetObjectW(m_hFontDef, sizeof(lf), &lf);
		lf.lfUnderline = TRUE;
		::DeleteObject(m_hFontUnderline);
		m_hFontUnderline = ::CreateFontIndirectW(&lf);
	}

	auto CLinkCtrl::WMCtlColorStatic(WPARAM wParam, LPARAM lParam)->INT_PTR {
		const auto hWndFrom = reinterpret_cast<HWND>(lParam);
		if (hWndFrom != m_hWndLink)
			return FALSE; //Default handler.

		const auto hDC = reinterpret_cast<HDC>(wParam);
		::SetTextColor(hDC, m_clrText);
		::SetBkColor(hDC, m_clrBk);
		::SelectObject(hDC, m_fHandCursor ? m_hFontUnderline : m_hFontDef);
		return reinterpret_cast<INT_PTR>(m_hbrBk);
	}

	void CLinkCtrl::WMLButtonDown([[maybe_unused]] WPARAM wParam, LPARAM lParam) {
		const POINT pt { .x { ut::GetXLPARAM(lParam) }, .y { ut::GetYLPARAM(lParam) } };
		m_fLBDownLink = ::ChildWindowFromPoint(m_hWndHost, pt) == m_hWndLink;
	}

	void CLinkCtrl::WMLButtonUp([[maybe_unused]] WPARAM wParam, LPARAM lParam) {
		const POINT pt { .x { ut::GetXLPARAM(lParam) }, .y { ut::GetYLPARAM(lParam) } };
		const auto hWnd = ::ChildWindowFromPoint(m_hWndHost, pt);
		if (hWnd != m_hWndLink) {
			m_fLBDownLink = false;
			return;
		}

		if (m_fLBDownLink) {
			::ShellExecuteW(nullptr, L"open", m_wstrURL.data(), nullptr, nullptr, 0);
		}
	}

	void CLinkCtrl::WMMouseMove([[maybe_unused]] WPARAM wParam, LPARAM lParam) {
		const POINT pt { .x { ut::GetXLPARAM(lParam) }, .y { ut::GetYLPARAM(lParam) } };
		const auto hWnd = ::ChildWindowFromPoint(m_hWndHost, pt);
		if (hWnd == nullptr)
			return;

		if (m_fHandCursor != (m_hWndLink == hWnd)) {
			m_fHandCursor = m_hWndLink == hWnd;
			::InvalidateRect(m_hWndLink, nullptr, FALSE);
		}
	}

	auto CLinkCtrl::WMSetCursor()->INT_PTR {
		if (m_fHandCursor) {
			const auto hCurHand = static_cast<HCURSOR>(::LoadImageW(nullptr, IDC_HAND, IMAGE_CURSOR, 0, 0,
				LR_DEFAULTSIZE | LR_SHARED));
			::SetCursor(hCurHand);
			return TRUE;
		}

		return 0; //Default cursor.
	}

	auto CLinkCtrl::SubclassProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam, UINT_PTR uIDSubclass,
		[[maybe_unused]] DWORD_PTR dwRefData)->LRESULT {
		switch (uMsg) {
		case WM_CTLCOLORSTATIC:
			if (const auto hbr = reinterpret_cast<CLinkCtrl*>(uIDSubclass)->WMCtlColorStatic(wParam, lParam);
				hbr != 0) {
				return hbr;
			}
			break;
		case WM_LBUTTONDOWN:
			reinterpret_cast<CLinkCtrl*>(uIDSubclass)->WMLButtonDown(wParam, lParam);
			break;
		case WM_LBUTTONUP:
			reinterpret_cast<CLinkCtrl*>(uIDSubclass)->WMLButtonUp(wParam, lParam);
			break;
		case WM_MOUSEMOVE:
			reinterpret_cast<CLinkCtrl*>(uIDSubclass)->WMMouseMove(wParam, lParam);
			break;
		case WM_NCDESTROY:
			reinterpret_cast<CLinkCtrl*>(uIDSubclass)->Uninitialize();
			break;
		case WM_SETCURSOR:
			if (const auto ret = reinterpret_cast<CLinkCtrl*>(uIDSubclass)->WMSetCursor(); ret != FALSE) {
				return TRUE;
			}
			break;
		default:
			break;
		}

		return ::DefSubclassProc(hWnd, uMsg, wParam, lParam);
	}


	class CDC {
	public:
		CDC() = default;
		CDC(HDC hDC)noexcept : m_hDC(hDC) { }
		~CDC() = default;
		operator HDC()const noexcept { return m_hDC; }
		void AbortDoc()const { ::AbortDoc(m_hDC); }
		int AlphaBlend(int iX, int iY, int iWidth, int iHeight, HDC hDCSrc, int iXSrc, int iYSrc, int iWidthSrc,
			int iHeightSrc, BLENDFUNCTION bf = { .SourceConstantAlpha { 255 }, .AlphaFormat { AC_SRC_ALPHA } })const {
			return ::AlphaBlend(m_hDC, iX, iY, iWidth, iHeight, hDCSrc, iXSrc, iYSrc, iWidthSrc, iHeightSrc, bf);
		}
		BOOL BitBlt(int iX, int iY, int iWidth, int iHeight, HDC hDCSource, int iXSource, int iYSource, DWORD dwROP)const {
			//When blitting from a monochrome bitmap to a color one, the black color in the monohrome bitmap 
			//becomes the destination DC’s text color, and the white color in the monohrome bitmap 
			//becomes the destination DC’s background color, when using SRCCOPY mode.
			return ::BitBlt(m_hDC, iX, iY, iWidth, iHeight, hDCSource, iXSource, iYSource, dwROP);
		}
		[[nodiscard]] auto CreateCompatibleBitmap(int iWidth, int iHeight)const -> HBITMAP {
			return ::CreateCompatibleBitmap(m_hDC, iWidth, iHeight);
		}
		[[nodiscard]] CDC CreateCompatibleDC()const { return ::CreateCompatibleDC(m_hDC); }
		void DeleteDC()const { ::DeleteDC(m_hDC); }
		bool DrawFrameControl(LPRECT pRC, UINT uType, UINT uState)const {
			return ::DrawFrameControl(m_hDC, pRC, uType, uState);
		}
		bool DrawFrameControl(int iX, int iY, int iWidth, int iHeight, UINT uType, UINT uState)const {
			RECT rc { .left { iX }, .top { iY }, .right { iX + iWidth }, .bottom { iY + iHeight } };
			return DrawFrameControl(&rc, uType, uState);
		}
		void DrawImage(HBITMAP hBmp, int iX, int iY, int iWidth, int iHeight)const {
			BITMAP bm;
			if (hBmp == nullptr || ::GetObjectW(hBmp, sizeof(BITMAP), &bm) == 0) { return; }

			const auto dcMem = CreateCompatibleDC();
			const auto hOldBmp = dcMem.SelectObject(hBmp);

			//Only 32bit bitmaps can have alpha channel.
			//If destination and source bitmaps do not have the same color format, 
			//AlphaBlend converts the source bitmap to match the destination bitmap.
			//AlphaBlend works with both, DI (DeviceIndependent) and DD (DeviceDependent), bitmaps.
			const BLENDFUNCTION bf = { .SourceConstantAlpha { 255 }, .AlphaFormat {
				static_cast<BYTE>(bm.bmBitsPixel == 32 ? AC_SRC_ALPHA : 0) } };
			AlphaBlend(iX, iY, iWidth, iHeight, dcMem, 0, 0, bm.bmWidth, bm.bmHeight, bf);
			dcMem.SelectObject(hOldBmp);
			dcMem.DeleteDC();
		}
		void DrawEdge(LPRECT pRC, UINT uEdge, UINT uFlags)const { ::DrawEdge(m_hDC, pRC, uEdge, uFlags); }
		void DrawFocusRect(LPCRECT pRc)const { ::DrawFocusRect(m_hDC, pRc); }
		int DrawTextW(std::wstring_view wsv, LPRECT pRect, UINT uFormat)const {
			return DrawTextW(wsv.data(), static_cast<int>(wsv.size()), pRect, uFormat);
		}
		int DrawTextW(LPCWSTR pwszText, int iSize, LPRECT pRect, UINT uFormat)const {
			return ::DrawTextW(m_hDC, pwszText, iSize, pRect, uFormat);
		}
		int EndDoc()const { return ::EndDoc(m_hDC); }
		int EndPage()const { return ::EndPage(m_hDC); }
		void FillSolidRect(LPCRECT pRC, COLORREF clr)const {
			::SetBkColor(m_hDC, clr); ::ExtTextOutW(m_hDC, 0, 0, ETO_OPAQUE, pRC, nullptr, 0, nullptr);
		}
		[[nodiscard]] auto GetClipBox()const -> CRect { CRect rc; ::GetClipBox(m_hDC, rc); return rc; }
		[[nodiscard]] HDC GetHDC()const { return m_hDC; }
		void GetTextMetricsW(LPTEXTMETRICW pTM)const { ::GetTextMetricsW(m_hDC, pTM); }
		bool LineTo(POINT pt)const { return LineTo(pt.x, pt.y); }
		bool LineTo(int x, int y)const { return ::LineTo(m_hDC, x, y); }
		bool MoveTo(POINT pt)const { return MoveTo(pt.x, pt.y); }
		bool MoveTo(int x, int y)const { return ::MoveToEx(m_hDC, x, y, nullptr); }
		bool Polygon(const POINT* pPT, int iCount)const { return ::Polygon(m_hDC, pPT, iCount); }
		auto SetBkColor(COLORREF clr)const -> COLORREF { return ::SetBkColor(m_hDC, clr); }
		int SetDIBits(HBITMAP hBmp, UINT uStartLine, UINT uLines, const void* pBits, const BITMAPINFO* pBMI, UINT uClrUse)const {
			return ::SetDIBits(m_hDC, hBmp, uStartLine, uLines, pBits, pBMI, uClrUse);
		}
		int SetDIBitsToDevice(int iX, int iY, DWORD dwWidth, DWORD dwHeight, int iXSrc, int iYSrc, UINT uStartLine, UINT uLines,
			const void* pBits, const BITMAPINFO* pBMI, UINT uClrUse)const {
			return ::SetDIBitsToDevice(m_hDC, iX, iY, dwWidth, dwHeight, iXSrc, iYSrc, uStartLine, uLines, pBits, pBMI, uClrUse);
		}
		int SetMapMode(int iMode)const { return ::SetMapMode(m_hDC, iMode); }
		auto SetTextColor(COLORREF clr)const -> COLORREF { return ::SetTextColor(m_hDC, clr); }
		bool SetViewportOrgEx(int iX, int iY, POINT* pt = nullptr)const { return ::SetViewportOrgEx(m_hDC, iX, iY, pt) != FALSE; }
		auto SelectObject(HGDIOBJ hObj)const -> HGDIOBJ { return ::SelectObject(m_hDC, hObj); }
		int StartDocW(const DOCINFOW* pDI)const { return ::StartDocW(m_hDC, pDI); }
		int StartPage()const { return ::StartPage(m_hDC); }
		void TextOutW(int iX, int iY, LPCWSTR pwszText, int iSize)const { ::TextOutW(m_hDC, iX, iY, pwszText, iSize); }
		void TextOutW(int iX, int iY, std::wstring_view wsv)const {
			if (wsv.empty()) { return; }
			TextOutW(iX, iY, wsv.data(), static_cast<int>(wsv.size()));
		}
	protected:
		HDC m_hDC { };
	};

	class CPaintDC final : public CDC {
	public:
		explicit CPaintDC(HWND hWnd) : m_hWnd(hWnd) { assert(::IsWindow(hWnd)); m_hDC = ::BeginPaint(m_hWnd, &m_PS); }
		CPaintDC(const CPaintDC&) = delete;
		CPaintDC& operator=(const CPaintDC&) = delete;
		~CPaintDC() { ::EndPaint(m_hWnd, &m_PS); }
	private:
		PAINTSTRUCT m_PS { };
		HWND m_hWnd { };
	};

	class CBackBufferDC final {
	public:
		CBackBufferDC() = default;
		CBackBufferDC(const CBackBufferDC&) = delete;
		CBackBufferDC& operator=(const CBackBufferDC&) = delete;
		~CBackBufferDC() { Release(); }
		[[nodiscard]] auto Prepare(HDC hDCOrig, int iWidth, int iHeight) -> HDC {
			if (m_hDC == nullptr) {
				m_hDC = ::CreateCompatibleDC(hDCOrig);
				assert(m_hDC != nullptr);
			}

			if (m_hBmp == nullptr || iWidth > m_size.cx || iHeight > m_size.cy) {
				if (m_hBmp != nullptr) {
					::SelectObject(m_hDC, m_hOldBmp);
					::DeleteObject(m_hBmp);
					m_hBmp = nullptr;
				}
				m_hBmp = ::CreateCompatibleBitmap(hDCOrig, iWidth, iHeight);
				assert(m_hBmp != nullptr);
				m_hOldBmp = ::SelectObject(m_hDC, m_hBmp);
				m_size = { .cx { iWidth }, .cy { iHeight } };
			}

			return m_hDC;
		}
		void Release() {
			if (m_hDC != nullptr) {
				if (m_hBmp != nullptr) {
					::SelectObject(m_hDC, m_hOldBmp);
					::DeleteObject(m_hBmp);
					m_hBmp = nullptr;
					m_hOldBmp = nullptr;
				}
				::DeleteDC(m_hDC);
				m_hDC = nullptr;
			}
			m_size = { };
		}
	private:
		HDC m_hDC { };
		HBITMAP m_hBmp { };
		HGDIOBJ m_hOldBmp { };
		SIZE m_size { };
	};

	class CMemDC final : public CDC {
	public:
		CMemDC(HDC hDC, RECT rc, CBackBufferDC& buf) : m_hDCOrig(hDC), m_rc(rc) {
			const auto iWidth = m_rc.right - m_rc.left;
			const auto iHeight = m_rc.bottom - m_rc.top;
			m_hDC = buf.Prepare(m_hDCOrig, iWidth, iHeight);
			::SetViewportOrgEx(m_hDC, -m_rc.left, -m_rc.top, nullptr);
		}
		CMemDC(const CMemDC&) = delete;
		CMemDC& operator=(const CMemDC&) = delete;
		~CMemDC() {
			const auto iWidth = m_rc.right - m_rc.left;
			const auto iHeight = m_rc.bottom - m_rc.top;
			::SetViewportOrgEx(m_hDC, 0, 0, nullptr); //Restore back to {0, 0}.
			::BitBlt(m_hDCOrig, m_rc.left, m_rc.top, iWidth, iHeight, m_hDC, 0, 0, SRCCOPY);
		}
	private:
		HDC m_hDCOrig { };
		RECT m_rc { };
	};

	class CWnd {
	public:
		CWnd() = default;
		CWnd(HWND hWnd)noexcept : m_hWnd(hWnd) { }
		CWnd(const CWnd&) = default;
		~CWnd() = default;
		CWnd& operator=(const CWnd&) = default;
		CWnd& operator=(HWND rhs)noexcept { Attach(rhs); return *this; }
		operator HWND()const noexcept { return m_hWnd; }
		[[nodiscard]] bool operator==(CWnd rhs)const noexcept { return m_hWnd == rhs.m_hWnd; }
		[[nodiscard]] bool operator==(HWND rhs)const noexcept { return m_hWnd == rhs; }
		void Attach(HWND hWnd)noexcept { m_hWnd = hWnd; } //Can attach to nullptr as well.
		void CheckRadioButton(int iIDFirst, int iIDLast, int iIDCheck)const {
			assert(IsWindow()); ::CheckRadioButton(m_hWnd, iIDFirst, iIDLast, iIDCheck);
		}
		[[nodiscard]] auto ChildWindowFromPoint(POINT pt)const -> CWnd {
			assert(IsWindow()); return ::ChildWindowFromPoint(m_hWnd, pt);
		}
		void ClientToScreen(LPPOINT pPT)const { assert(IsWindow() && pPT != nullptr); ::ClientToScreen(m_hWnd, pPT); }
		void ClientToScreen(LPRECT pRC)const { MapWindowPoints(nullptr, pRC); }
		void DestroyWindow() { if (!IsWindow()) { return; } ::DestroyWindow(m_hWnd); m_hWnd = nullptr; }
		void Detach()noexcept { m_hWnd = nullptr; }
		[[nodiscard]] auto GetClientRect()const -> CRect {
			assert(IsWindow()); CRect rc; ::GetClientRect(m_hWnd, rc); return rc;
		}
		bool EnableWindow(bool fEnable)const { assert(IsWindow()); return ::EnableWindow(m_hWnd, fEnable) != FALSE; }
		void EndDialog(INT_PTR iResult)const { assert(IsWindow()); ::EndDialog(m_hWnd, iResult); }
		[[nodiscard]] int GetCheckedRadioButton(int iIDFirst, int iIDLast)const {
			assert(IsWindow()); for (int iID = iIDFirst; iID <= iIDLast; ++iID) {
				if (::IsDlgButtonChecked(m_hWnd, iID) != 0) { return iID; }
			} return 0;
		}
		[[nodiscard]] auto GetDC()const -> HDC { assert(IsWindow()); return ::GetDC(m_hWnd); }
		[[nodiscard]] int GetDlgCtrlID()const { assert(IsWindow()); return ::GetDlgCtrlID(m_hWnd); }
		[[nodiscard]] auto GetDlgItem(int iIDCtrl)const -> CWnd { assert(IsWindow()); return ::GetDlgItem(m_hWnd, iIDCtrl); }
		[[nodiscard]] auto GetHFont()const -> HFONT {
			assert(IsWindow()); return reinterpret_cast<HFONT>(SendMsg(WM_GETFONT, 0, 0));
		}
		[[nodiscard]] auto GetHWND()const noexcept -> HWND { return m_hWnd; }
		[[nodiscard]] auto GetLogFont() const -> std::optional<LOGFONTW> {
			if (const auto hFont = GetHFont(); hFont != nullptr) {
				LOGFONTW lf { }; if (::GetObjectW(hFont, sizeof(lf), &lf) == sizeof(lf)) { return lf; }
			}
			return std::nullopt;
		}
		[[nodiscard]] auto GetParent()const -> CWnd { assert(IsWindow()); return ::GetParent(m_hWnd); }
		[[nodiscard]] auto GetScrollInfo(bool fVert, UINT uMask = SIF_ALL)const -> SCROLLINFO {
			assert(IsWindow()); SCROLLINFO si { .cbSize { sizeof(SCROLLINFO) }, .fMask { uMask } };
			::GetScrollInfo(m_hWnd, fVert, &si); return si;
		}
		[[nodiscard]] auto GetScrollPos(bool fVert)const -> int { return GetScrollInfo(fVert, SIF_POS).nPos; }
		[[nodiscard]] auto GetWindowDC()const -> HDC { assert(IsWindow()); return ::GetWindowDC(m_hWnd); }
		[[nodiscard]] auto GetWindowLongPTR(int iIndex)const {
			assert(IsWindow()); return ::GetWindowLongPtrW(m_hWnd, iIndex);
		}
		[[nodiscard]] auto GetWindowRect()const -> CRect {
			assert(IsWindow()); CRect rc; ::GetWindowRect(m_hWnd, rc); return rc;
		}
		[[nodiscard]] auto GetWindowStyles()const { return static_cast<DWORD>(GetWindowLongPTR(GWL_STYLE)); }
		[[nodiscard]] auto GetWindowStylesEx()const { return static_cast<DWORD>(GetWindowLongPTR(GWL_EXSTYLE)); }
		[[nodiscard]] auto GetWndText() const -> std::wstring {
			assert(IsWindow()); const auto iLen = GetWndTextSize(); if (iLen <= 0) return { };
			std::wstring text(static_cast<size_t>(iLen) + 1, L'\0');
			const auto iCopied = ::GetWindowTextW(m_hWnd, text.data(), iLen + 1);
			text.resize(iCopied > 0 ? static_cast<size_t>(iCopied) : 0);
			return text;
		}
		[[nodiscard]] auto GetWndTextSize()const -> int { assert(IsWindow()); return ::GetWindowTextLengthW(m_hWnd); }
		void Invalidate(bool fErase)const { assert(IsWindow()); ::InvalidateRect(m_hWnd, nullptr, fErase); }
		[[nodiscard]] bool IsDlgMessage(MSG* pMsg)const {
			assert(IsWindow() && pMsg != nullptr); return ::IsDialogMessageW(m_hWnd, pMsg);
		}
		[[nodiscard]] bool IsNull()const noexcept { return m_hWnd == nullptr; }
		[[nodiscard]] bool IsWindow()const { return ::IsWindow(m_hWnd); }
		[[nodiscard]] bool IsWindowEnabled()const { assert(IsWindow()); return ::IsWindowEnabled(m_hWnd); }
		[[nodiscard]] bool IsWindowVisible()const { assert(IsWindow()); return ::IsWindowVisible(m_hWnd); }
		[[nodiscard]] bool IsWndTextEmpty()const { return GetWndTextSize() == 0; }
		void KillTimer(UINT_PTR uID)const {
			assert(IsWindow()); ::KillTimer(m_hWnd, uID);
		}
		int MapWindowPoints(HWND hWndTo, LPRECT pRC)const {
			assert(IsWindow() && pRC != nullptr); return ::MapWindowPoints(m_hWnd, hWndTo, reinterpret_cast<LPPOINT>(pRC), 2);
		}
		bool RedrawWindow(LPCRECT pRC = nullptr, HRGN hrgn = nullptr, UINT uFlags = RDW_INVALIDATE | RDW_UPDATENOW | RDW_ERASE)const {
			assert(IsWindow()); return ::RedrawWindow(m_hWnd, pRC, hrgn, uFlags) != FALSE;
		}
		int ReleaseDC(HDC hDC)const { assert(IsWindow()); return ::ReleaseDC(m_hWnd, hDC); }
		void ScreenToClient(LPPOINT pPT)const { assert(IsWindow() && pPT != nullptr); ::ScreenToClient(m_hWnd, pPT); }
		void ScreenToClient(POINT& pt)const { ScreenToClient(&pt); }
		void ScreenToClient(LPRECT pRC)const {
			assert(pRC != nullptr);	assert(IsWindow()); ::MapWindowPoints(nullptr, m_hWnd, reinterpret_cast<LPPOINT>(pRC), 2);
		}
		auto SendMsg(UINT uMsg, WPARAM wParam = 0, LPARAM lParam = 0)const -> LRESULT {
			assert(IsWindow()); return ::SendMessageW(m_hWnd, uMsg, wParam, lParam);
		}
		void SetActiveWindow()const { assert(IsWindow()); ::SetActiveWindow(m_hWnd); }
		auto SetCapture()const -> CWnd { assert(IsWindow()); return ::SetCapture(m_hWnd); }
		auto SetClassLongPTR(int iIndex, LONG_PTR dwNewLong)const -> ULONG_PTR {
			assert(IsWindow()); return ::SetClassLongPtrW(m_hWnd, iIndex, dwNewLong);
		}
		void SetFocus()const { assert(IsWindow()); ::SetFocus(m_hWnd); }
		void SetForegroundWindow()const { assert(IsWindow()); ::SetForegroundWindow(m_hWnd); }
		void SetScrollInfo(bool fVert, const SCROLLINFO& si)const {
			assert(IsWindow()); ::SetScrollInfo(m_hWnd, fVert, &si, TRUE);
		}
		void SetScrollPos(bool fVert, int iPos)const {
			const SCROLLINFO si { .cbSize { sizeof(SCROLLINFO) }, .fMask { SIF_POS }, .nPos { iPos } };
			SetScrollInfo(fVert, si);
		}
		auto SetTimer(UINT_PTR uID, UINT uElapse, TIMERPROC pFN = nullptr)const -> UINT_PTR {
			assert(IsWindow()); return ::SetTimer(m_hWnd, uID, uElapse, pFN);
		}
		void SetWindowPos(HWND hWndAfter, int iX, int iY, int iWidth, int iHeight, UINT uFlags)const {
			assert(IsWindow()); ::SetWindowPos(m_hWnd, hWndAfter, iX, iY, iWidth, iHeight, uFlags);
		}
		void SetWndText(LPCWSTR pwszStr)const { assert(IsWindow()); ::SetWindowTextW(m_hWnd, pwszStr); }
		void SetWndText(const std::wstring& wstr)const { SetWndText(wstr.data()); }
		void SetRedraw(bool fRedraw)const { assert(IsWindow()); SendMsg(WM_SETREDRAW, fRedraw, 0); }
		bool ShowWindow(int iCmdShow)const { assert(IsWindow()); return ::ShowWindow(m_hWnd, iCmdShow) != FALSE; }
		[[nodiscard]] static auto GetFocus() -> CWnd { return ::GetFocus(); }
	protected:
		HWND m_hWnd { }; //Windows window handle.
	};

	class CWndBtn final : public CWnd {
	public:
		using CWnd::CWnd;
		[[nodiscard]] bool IsChecked()const { assert(IsWindow()); return SendMsg(BM_GETCHECK, 0, 0) == BST_CHECKED; }
		void SetBitmap(HBITMAP hBmp)const {
			assert(IsWindow()); SendMsg(BM_SETIMAGE, IMAGE_BITMAP, reinterpret_cast<LPARAM>(hBmp));
		}
		void SetCheck(bool fCheck)const { assert(IsWindow()); SendMsg(BM_SETCHECK, fCheck, 0); }
	};

	class CWndEdit final : public CWnd {
	public:
		using CWnd::CWnd;
		void SetCueBanner(LPCWSTR pwszText, bool fDrawIfFocus = false)const {
			assert(IsWindow()); SendMsg(EM_SETCUEBANNER, fDrawIfFocus, reinterpret_cast<LPARAM>(pwszText));
		}
		void SetLimitText(int iSize)const { assert(IsWindow()); SendMsg(EM_LIMITTEXT, iSize); }
	};

	class CWndCombo final : public CWnd {
	public:
		using CWnd::CWnd;
		int AddString(const std::wstring& wstr)const { return AddString(wstr.data()); }
		int AddString(LPCWSTR pwszStr)const {
			assert(IsWindow());
			return static_cast<int>(SendMsg(CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(pwszStr)));
		}
		int DeleteString(int iIndex)const {
			assert(IsWindow()); return static_cast<int>(SendMsg(CB_DELETESTRING, iIndex, 0));
		}
		[[nodiscard]] int FindStringExact(int iIndex, LPCWSTR pwszStr)const {
			assert(IsWindow());
			return static_cast<int>(SendMsg(CB_FINDSTRINGEXACT, iIndex, reinterpret_cast<LPARAM>(pwszStr)));
		}
		[[nodiscard]] auto GetComboBoxInfo()const -> COMBOBOXINFO {
			assert(IsWindow());	COMBOBOXINFO cbi { .cbSize { sizeof(COMBOBOXINFO) } };
			::GetComboBoxInfo(GetHWND(), &cbi); return cbi;
		}
		[[nodiscard]] int GetCount()const {
			assert(IsWindow()); return static_cast<int>(SendMsg(CB_GETCOUNT, 0, 0));
		}
		[[nodiscard]] int GetCurSel()const {
			assert(IsWindow()); return static_cast<int>(SendMsg(CB_GETCURSEL, 0, 0));
		}
		[[nodiscard]] auto GetItemData(int iIndex)const -> DWORD_PTR {
			assert(IsWindow()); return SendMsg(CB_GETITEMDATA, iIndex, 0);
		}
		[[nodiscard]] bool HasString(LPCWSTR pwszStr)const { return FindStringExact(-1, pwszStr) != CB_ERR; };
		[[nodiscard]] bool HasString(const std::wstring& wstr)const { return HasString(wstr.data()); };
		int InsertString(int iIndex, const std::wstring& wstr)const { return InsertString(iIndex, wstr.data()); }
		int InsertString(int iIndex, LPCWSTR pwszStr)const {
			assert(IsWindow());
			return static_cast<int>(SendMsg(CB_INSERTSTRING, iIndex, reinterpret_cast<LPARAM>(pwszStr)));
		}
		void LimitText(int iMaxChars)const { assert(IsWindow()); SendMsg(CB_LIMITTEXT, iMaxChars, 0); }
		void ResetContent()const { assert(IsWindow()); SendMsg(CB_RESETCONTENT, 0, 0); }
		void SetCueBanner(const std::wstring& wstr)const { SetCueBanner(wstr.data()); }
		void SetCueBanner(LPCWSTR pwszText)const {
			assert(IsWindow()); SendMsg(CB_SETCUEBANNER, 0, reinterpret_cast<LPARAM>(pwszText));
		}
		void SetCurSel(int iIndex)const { assert(IsWindow()); SendMsg(CB_SETCURSEL, iIndex, 0); }
		void SetItemData(int iIndex, DWORD_PTR dwData)const {
			assert(IsWindow()); SendMsg(CB_SETITEMDATA, iIndex, static_cast<LPARAM>(dwData));
		}
	};

	class CWndTree final : public CWnd {
	public:
		using CWnd::CWnd;
		void DeleteAllItems()const { DeleteItem(TVI_ROOT); };
		void DeleteItem(HTREEITEM hItem)const {
			assert(IsWindow()); SendMsg(TVM_DELETEITEM, 0, reinterpret_cast<LPARAM>(hItem));
		}
		void Expand(HTREEITEM hItem, UINT uCode)const {
			assert(IsWindow()); SendMsg(TVM_EXPAND, uCode, reinterpret_cast<LPARAM>(hItem));
		}
		void GetItem(TVITEMW* pItem)const {
			assert(IsWindow()); SendMsg(TVM_GETITEMW, 0, reinterpret_cast<LPARAM>(pItem));
		}
		[[nodiscard]] auto GetItemData(HTREEITEM hItem)const -> DWORD_PTR {
			TVITEMW item { .mask { TVIF_PARAM }, .hItem { hItem } }; GetItem(&item); return item.lParam;
		}
		[[nodiscard]] auto GetNextItem(HTREEITEM hItem, UINT uCode)const -> HTREEITEM {
			assert(IsWindow()); return reinterpret_cast<HTREEITEM>
				(SendMsg(TVM_GETNEXTITEM, uCode, reinterpret_cast<LPARAM>(hItem)));
		}
		[[nodiscard]] auto GetNextSiblingItem(HTREEITEM hItem)const -> HTREEITEM { return GetNextItem(hItem, TVGN_NEXT); }
		[[nodiscard]] auto GetParentItem(HTREEITEM hItem)const -> HTREEITEM { return GetNextItem(hItem, TVGN_PARENT); }
		[[nodiscard]] auto GetRootItem()const -> HTREEITEM { return GetNextItem(nullptr, TVGN_ROOT); }
		[[nodiscard]] auto GetSelectedItem()const -> HTREEITEM { return GetNextItem(nullptr, TVGN_CARET); }
		[[nodiscard]] auto HitTest(TVHITTESTINFO* pHTI)const -> HTREEITEM {
			assert(IsWindow());
			return reinterpret_cast<HTREEITEM>(SendMsg(TVM_HITTEST, 0, reinterpret_cast<LPARAM>(pHTI)));
		}
		[[nodiscard]] auto HitTest(POINT pt, UINT* pFlags = nullptr)const -> HTREEITEM {
			TVHITTESTINFO hti { .pt { pt } }; const auto ret = HitTest(&hti);
			if (pFlags != nullptr) { *pFlags = hti.flags; }
			return ret;
		}
		auto InsertItem(LPTVINSERTSTRUCTW pTIS)const -> HTREEITEM {
			assert(IsWindow()); return reinterpret_cast<HTREEITEM>
				(SendMsg(TVM_INSERTITEMW, 0, reinterpret_cast<LPARAM>(pTIS)));
		}
		void SelectItem(HTREEITEM hItem)const {
			assert(IsWindow()); SendMsg(TVM_SELECTITEM, TVGN_CARET, reinterpret_cast<LPARAM>(hItem));
		}
		bool SetItem(const TVITEMW* pItem)const {
			assert(IsWindow());
			return SendMsg(TVM_SETITEMW, 0, reinterpret_cast<LPARAM>(pItem)) != FALSE;
		}
		bool SetItemState(HTREEITEM hItem, UINT uState, UINT uStateMask)const {
			assert(IsWindow());
			const TVITEMW tvi { .mask { TVIF_STATE }, .hItem { hItem }, .state { uState }, .stateMask { uStateMask } };
			return SetItem(&tvi);
		}
	};

	class CWndProgBar final : public CWnd {
	public:
		using CWnd::CWnd;
		int SetPos(int iPos)const {
			assert(IsWindow()); return static_cast<int>(SendMsg(PBM_SETPOS, iPos, 0UL));
		}
		void SetRange(int iLower, int iUpper)const {
			assert(IsWindow());
			SendMsg(PBM_SETRANGE32, static_cast<WPARAM>(iLower), static_cast<LPARAM>(iUpper));
		}
	};

	class CWndTab final : public CWnd {
	public:
		using CWnd::CWnd;
		[[nodiscard]] int GetCurSel()const {
			assert(IsWindow()); return static_cast<int>(SendMsg(TCM_GETCURSEL, 0, 0L));
		}
		[[nodiscard]] auto GetItemRect(int iItem)const -> CRect {
			assert(IsWindow());
			CRect rc; SendMsg(TCM_GETITEMRECT, iItem, reinterpret_cast<LPARAM>(&rc));
			return rc;
		}
		auto InsertItem(int iItem, TCITEMW* pItem)const -> LONG {
			assert(IsWindow());
			return static_cast<LONG>(SendMsg(TCM_INSERTITEMW, iItem, reinterpret_cast<LPARAM>(pItem)));
		}
		auto InsertItem(int iItem, LPCWSTR pwszStr)const -> LONG {
			TCITEMW tci { .mask { TCIF_TEXT }, .pszText { const_cast<LPWSTR>(pwszStr) } };
			return InsertItem(iItem, &tci);
		}
		int SetCurSel(int iItem)const {
			assert(IsWindow()); return static_cast<int>(SendMsg(TCM_SETCURSEL, iItem, 0L));
		}
	};

	class CMenu {
	public:
		CMenu() = default;
		CMenu(HMENU hMenu)noexcept { Attach(hMenu); }
		~CMenu() = default;
		CMenu operator=(const CMenu&) = delete;
		CMenu operator=(HMENU) = delete;
		operator HMENU()const noexcept { return m_hMenu; }
		void AppendItem(UINT uFlags, UINT_PTR uIDItem, LPCWSTR pNameItem)const {
			assert(IsMenu()); ::AppendMenuW(m_hMenu, uFlags, uIDItem, pNameItem);
		}
		void AppendSepar()const { AppendItem(MF_SEPARATOR, 0, nullptr); }
		void AppendString(UINT_PTR uIDItem, LPCWSTR pNameItem)const { AppendItem(MF_STRING, uIDItem, pNameItem); }
		void Attach(HMENU hMenu)noexcept { m_hMenu = hMenu; }
		void CreatePopupMenu() { Attach(::CreatePopupMenu()); }
		void DestroyMenu() { if (!IsMenu()) { return; } ::DestroyMenu(m_hMenu); m_hMenu = nullptr; }
		void Detach()noexcept { m_hMenu = nullptr; }
		void EnableItem(UINT uIDItem, bool fEnable, bool fByID = true)const {
			assert(IsMenu()); ::EnableMenuItem(m_hMenu, uIDItem, (fEnable ? MF_ENABLED : MF_GRAYED) |
				(fByID ? MF_BYCOMMAND : MF_BYPOSITION));
		}
		[[nodiscard]] auto GetHMENU()const noexcept -> HMENU { return m_hMenu; }
		[[nodiscard]] auto GetItemBitmap(UINT uID, bool fByID = true)const -> HBITMAP {
			return GetItemInfo(uID, MIIM_BITMAP, fByID).hbmpItem;
		}
		[[nodiscard]] auto GetItemBitmapCheck(UINT uID, bool fByID = true)const -> HBITMAP {
			return GetItemInfo(uID, MIIM_CHECKMARKS, fByID).hbmpChecked;
		}
		[[nodiscard]] auto GetItemID(int iPos)const -> UINT {
			assert(IsMenu()); return GetItemInfo(iPos, MIIM_ID, false).wID;
		}
		bool GetItemInfo(UINT uID, LPMENUITEMINFOW pMII, bool fByID = true)const {
			assert(IsMenu()); return ::GetMenuItemInfoW(m_hMenu, uID, !fByID, pMII) != FALSE;
		}
		[[nodiscard]] auto GetItemInfo(UINT uID, UINT uMask, bool fByID = true)const -> MENUITEMINFOW {
			MENUITEMINFOW mii { .cbSize { sizeof(MENUITEMINFOW) }, .fMask { uMask } };
			GetItemInfo(uID, &mii, fByID); return mii;
		}
		[[nodiscard]] auto GetItemState(UINT uID, bool fByID = true)const -> UINT {
			assert(IsMenu()); return ::GetMenuState(m_hMenu, uID, fByID ? MF_BYCOMMAND : MF_BYPOSITION);
		}
		[[nodiscard]] auto GetItemType(UINT uID, bool fByID = true)const -> UINT {
			return GetItemInfo(uID, MIIM_FTYPE, fByID).fType;
		}
		[[nodiscard]] auto GetItemWstr(UINT uID, bool fByID = true)const -> std::wstring {
			MENUITEMINFOW mii { .cbSize { sizeof(MENUITEMINFOW) }, .fMask { MIIM_STRING } };
			if (!GetItemInfo(uID, &mii, fByID) || mii.cch == 0) {
				return { };
			}

			std::wstring wstr(mii.cch + 1, L'\0');
			mii.dwTypeData = wstr.data();
			++mii.cch;
			if (!GetItemInfo(uID, &mii, fByID)) {
				return { };
			}

			wstr.resize(mii.cch);
			return wstr;
		}
		[[nodiscard]] int GetItemsCount()const {
			assert(IsMenu()); return ::GetMenuItemCount(m_hMenu);
		}
		[[nodiscard]] auto GetSubMenu(int iPos)const -> CMenu { assert(IsMenu()); return ::GetSubMenu(m_hMenu, iPos); };
		[[nodiscard]] bool IsItemChecked(UINT uIDItem, bool fByID = true)const {
			const auto uState = GetItemState(uIDItem, fByID);
			return uState != static_cast<UINT>(-1) && (uState & MF_CHECKED) != 0;
		}
		[[nodiscard]] bool IsItemSepar(UINT uItem)const {
			const auto uState = GetItemState(uItem, false);
			return uState != static_cast<UINT>(-1) && (uState & MF_SEPARATOR) != 0;
		}
		[[nodiscard]] bool IsMenu()const { return ::IsMenu(m_hMenu); }
		bool LoadMenuW(HINSTANCE hInst, LPCWSTR pwszName) { m_hMenu = ::LoadMenuW(hInst, pwszName); return IsMenu(); }
		bool LoadMenuW(HINSTANCE hInst, UINT uMenuID) { return LoadMenuW(hInst, MAKEINTRESOURCEW(uMenuID)); }
		void SetItemBitmap(UINT uItem, HBITMAP hBmp, bool fByID = true)const {
			const MENUITEMINFOW mii { .cbSize { sizeof(MENUITEMINFOW) }, .fMask { MIIM_BITMAP }, .hbmpItem { hBmp } };
			SetItemInfo(uItem, &mii, fByID);
		}
		void SetItemBitmapCheck(UINT uItem, HBITMAP hBmp, bool fByID = true)const {
			::SetMenuItemBitmaps(m_hMenu, uItem, fByID ? MF_BYCOMMAND : MF_BYPOSITION, nullptr, hBmp);
		}
		void SetItemCheck(UINT uIDItem, bool fCheck, bool fByID = true)const {
			assert(IsMenu()); ::CheckMenuItem(m_hMenu, uIDItem, (fCheck ? MF_CHECKED : MF_UNCHECKED) |
				(fByID ? MF_BYCOMMAND : MF_BYPOSITION));
		}
		void SetItemData(UINT uItem, ULONG_PTR dwData, bool fByID = true)const {
			const MENUITEMINFOW mii { .cbSize { sizeof(MENUITEMINFOW) }, .fMask { MIIM_DATA }, .dwItemData { dwData } };
			SetItemInfo(uItem, &mii, fByID);
		}
		void SetItemInfo(UINT uItem, LPCMENUITEMINFOW pMII, bool fByID = true)const {
			assert(IsMenu()); ::SetMenuItemInfoW(m_hMenu, uItem, !fByID, pMII);
		}
		void SetItemInfo(UINT uItem, const MENUITEMINFOW& mii, bool fByID = true)const {
			SetItemInfo(uItem, &mii, fByID);
		}
		void SetItemType(UINT uItem, UINT uType, bool fByID = true)const {
			const MENUITEMINFOW mii { .cbSize { sizeof(MENUITEMINFOW) }, .fMask { MIIM_FTYPE }, .fType { uType } };
			SetItemInfo(uItem, &mii, fByID);
		}
		void SetItemWstr(UINT uItem, const std::wstring& wstr, bool fByID = true)const {
			const MENUITEMINFOW mii { .cbSize { sizeof(MENUITEMINFOW) }, .fMask { MIIM_STRING },
				.dwTypeData { const_cast<LPWSTR>(wstr.data()) } };
			SetItemInfo(uItem, &mii, fByID);
		}
		BOOL TrackPopupMenu(int iX, int iY, HWND hWndOwner, UINT uFlags = TPM_LEFTALIGN | TPM_TOPALIGN | TPM_LEFTBUTTON)const {
			assert(IsMenu()); return ::TrackPopupMenuEx(m_hMenu, uFlags, iX, iY, hWndOwner, nullptr);
		}
	private:
		HMENU m_hMenu { }; //Windows menu handle.
	};

	//Class for Windows Dialogs color theming.
	class CColorTheming final {
	public:
		CColorTheming() = default;
		CColorTheming(const CColorTheming&) = delete;
		CColorTheming& operator=(const CColorTheming&) = delete;
		~CColorTheming() { Release(); }
		void Apply(HWND hWndDlg, const HEXTHEMECOLORS* pTheme) {
			if (pTheme != nullptr) {
				::DeleteObject(m_hBrushBk);
				::DeleteObject(m_hBrushEdit);
				m_hBrushBk = ::CreateSolidBrush(pTheme->clrDlgBk);
				m_hBrushEdit = ::CreateSolidBrush(pTheme->clrDlgCtrlBk);
			}
			m_pTheme = pTheme;

			if (!::IsWindow(hWndDlg)) {
				return;
			}

			//Explicitly override title bar and 1px window border colors on Windows 11+ (Build 22000+);
			//DWMWA_COLOR_DEFAULT restores standard active/inactive system frame colors in default mode.
			const COLORREF clrCaption = m_pTheme != nullptr ? m_pTheme->clrDlgBk : DWMWA_COLOR_DEFAULT;
			const COLORREF clrText = m_pTheme != nullptr ? m_pTheme->clrDlgText : DWMWA_COLOR_DEFAULT;
			const COLORREF clrBorder = m_pTheme != nullptr ? m_pTheme->clrDlgBorder : DWMWA_COLOR_DEFAULT;
			::DwmSetWindowAttribute(hWndDlg, DWMWA_CAPTION_COLOR, &clrCaption, sizeof(clrCaption));
			::DwmSetWindowAttribute(hWndDlg, DWMWA_TEXT_COLOR, &clrText, sizeof(clrText));
			::DwmSetWindowAttribute(hWndDlg, DWMWA_BORDER_COLOR, &clrBorder, sizeof(clrBorder));
			::EnumChildWindows(hWndDlg, [](HWND hWndChild, LPARAM lParam) -> BOOL {
				const auto pClr = reinterpret_cast<const HEXTHEMECOLORS*>(lParam);
				wchar_t wszClass[32];
				::GetClassNameW(hWndChild, wszClass, static_cast<int>(std::size(wszClass)));
				if (::lstrcmpiW(wszClass, L"Button") == 0) {
					const auto dwStyle = static_cast<DWORD>(::GetWindowLongW(hWndChild, GWL_STYLE));
					const auto lStyle = dwStyle & BS_TYPEMASK;

					//Apply pwszThemeExplorer to standard checkboxes/radios so their vector glyph box renders dark,
					//while excluding BS_PUSHLIKE buttons which are fully custom-drawn in OnCustomDraw.
					if ((dwStyle & BS_PUSHLIKE) == 0 && (lStyle == BS_CHECKBOX || lStyle == BS_AUTOCHECKBOX
						|| lStyle == BS_RADIOBUTTON || lStyle == BS_AUTORADIOBUTTON)) {
						::SetWindowTheme(hWndChild, pClr != nullptr ? pClr->pwszThemeExplorer : nullptr, nullptr);
					}
					else if (lStyle == BS_GROUPBOX) {
						//GroupBox ignores WM_CTLCOLORSTATIC text color when visual styles are active
						//and does not send NM_CUSTOMDRAW; disabling visual styles lets WM_CTLCOLORSTATIC color its caption.
						::SetWindowTheme(hWndChild, pClr != nullptr ? L"" : nullptr, pClr != nullptr ? L"" : nullptr);
					}
				}
				else if (::lstrcmpiW(wszClass, L"ComboBox") == 0) {
					//pwszThemeCFD themes the closed CBS_DROPDOWNLIST face and arrow button, which ignore WM_CTLCOLOR*;
					//cbi.hwndList themes the popup ComboLBox scrollbar as well.
					::SetWindowTheme(hWndChild, pClr != nullptr ? pClr->pwszThemeCFD : nullptr, nullptr);
					COMBOBOXINFO cbi { .cbSize { sizeof(COMBOBOXINFO) } };
					if (::GetComboBoxInfo(hWndChild, &cbi) != FALSE && cbi.hwndList != nullptr) {
						::SetWindowTheme(cbi.hwndList, pClr != nullptr ? pClr->pwszThemeExplorer : nullptr, nullptr);
					}
				}
				else if (::lstrcmpiW(wszClass, WC_TABCONTROLW) == 0) {
					//SysTabControl32 ignores WM_CTLCOLOR* and paints a light body/strip; subclass its WM_PAINT when themed.
					if (pClr != nullptr) {
						::SetWindowSubclass(hWndChild, SubclassProcTabctrl, 1, reinterpret_cast<DWORD_PTR>(pClr));
					}
					else {
						::RemoveWindowSubclass(hWndChild, SubclassProcTabctrl, 1);
					}
				}

				return TRUE; }, reinterpret_cast<LPARAM>(m_pTheme));
			::RedrawWindow(hWndDlg, nullptr, nullptr, RDW_ERASE | RDW_INVALIDATE | RDW_ALLCHILDREN);
		}
		[[nodiscard]] auto GetTheme()const noexcept -> const HEXTHEMECOLORS* {
			return m_pTheme;
		}
		[[nodiscard]] bool ProcessMsg(const MSG& msg, INT_PTR& lRes)const {
			if (m_pTheme == nullptr) {
				return false;
			}

			switch (msg.message) {
			case WM_CTLCOLORDLG:
				lRes = reinterpret_cast<INT_PTR>(m_hBrushBk);
				return true;
			case WM_CTLCOLORSTATIC: {
				const auto hDC = reinterpret_cast<HDC>(msg.wParam);
				::SetTextColor(hDC, m_pTheme->clrDlgText);
				::SetBkColor(hDC, m_pTheme->clrDlgBk);
				lRes = reinterpret_cast<INT_PTR>(m_hBrushBk);
				return true;
			}
			case WM_CTLCOLOREDIT:
			case WM_CTLCOLORLISTBOX: {
				const auto hDC = reinterpret_cast<HDC>(msg.wParam);
				::SetTextColor(hDC, m_pTheme->clrDlgEditText);
				::SetBkColor(hDC, m_pTheme->clrDlgCtrlBk);
				lRes = reinterpret_cast<INT_PTR>(m_hBrushEdit);
				return true;
			}
			case WM_NOTIFY: {
				const auto pNMHDR = reinterpret_cast<NMHDR*>(msg.lParam);
				if (pNMHDR != nullptr && pNMHDR->code == NM_CUSTOMDRAW) {
					const auto lCustomRes = OnCustomDraw(reinterpret_cast<NMCUSTOMDRAW*>(msg.lParam));
					if (lCustomRes != CDRF_DODEFAULT) {
						::SetWindowLongPtrW(msg.hwnd, DWLP_MSGRESULT, lCustomRes);
						lRes = TRUE;
						return true;
					}
				}
				return false;
			}
			default:
				return false;
			}
		}
		void Release() {
			if (m_hBrushBk != nullptr) {
				::DeleteObject(m_hBrushBk);
				m_hBrushBk = nullptr;
			}
			if (m_hBrushEdit != nullptr) {
				::DeleteObject(m_hBrushEdit);
				m_hBrushEdit = nullptr;
			}
		}
		[[nodiscard]] static constexpr auto GetListExColors(const HEXTHEMECOLORS* pTheme) -> LISTEX::LISTEXCOLORS {
			return pTheme != nullptr ? LISTEX::LISTEXCOLORS {
				.clrListText { pTheme->clrDlgText }, .clrListTextLink { pTheme->clrDlgAccent },
				.clrListTextSel { pTheme->HexColors.clrFontSel }, .clrListTextLinkSel { pTheme->HexColors.clrFontSel },
				.clrListBkOdd { pTheme->clrDlgListBkOdd }, .clrListBkEven { pTheme->clrDlgListBkEven },
				.clrListBkSel { pTheme->clrDlgListBkSel }, .clrListGrid { pTheme->clrDlgListGrid },
				.clrHdrText { pTheme->clrDlgText }, .clrHdrBk { pTheme->clrDlgListHdrBk },
				.clrHdrHglInact { pTheme->clrDlgListHdrHglInact }, .clrHdrHglAct { pTheme->clrDlgListHdrHglAct },
				.clrNWABk { pTheme->clrDlgBk }
			} : LISTEX::LISTEXCOLORS { };
		}
	private:
		[[nodiscard]] auto OnCustomDraw(NMCUSTOMDRAW* pNMCD)const -> INT_PTR {
			if (pNMCD == nullptr || pNMCD->dwDrawStage != CDDS_PREPAINT || m_pTheme == nullptr) {
				return CDRF_DODEFAULT;
			}

			const auto hWndCtrl = pNMCD->hdr.hwndFrom;
			wchar_t wszClass[32];
			::GetClassNameW(hWndCtrl, wszClass, static_cast<int>(std::size(wszClass)));
			if (::lstrcmpiW(wszClass, L"Button") != 0) {
				return CDRF_DODEFAULT;
			}

			const auto dwStyle = static_cast<DWORD>(::GetWindowLongW(hWndCtrl, GWL_STYLE));
			const auto lStyle = dwStyle & BS_TYPEMASK;
			//BS_PUSHLIKE checkboxes/radios (such as the TemplMgr minimize toggle) look and behave like pushbuttons.
			const bool fPushLike = (lStyle == BS_PUSHBUTTON || lStyle == BS_DEFPUSHBUTTON || (dwStyle & BS_PUSHLIKE) != 0);
			const bool fDisabled = (pNMCD->uItemState & CDIS_DISABLED) != 0;
			const bool fHot = (pNMCD->uItemState & CDIS_HOT) != 0;
			const bool fSelected = (pNMCD->uItemState & CDIS_SELECTED) != 0;
			const bool fChecked = (pNMCD->uItemState & CDIS_CHECKED) != 0;
			const bool fFocus = (pNMCD->uItemState & CDIS_FOCUS) != 0;

			wchar_t wszText[256];
			::GetWindowTextW(hWndCtrl, wszText, static_cast<int>(std::size(wszText)));

			const auto hDC = pNMCD->hdc;
			const auto hFont = reinterpret_cast<HFONT>(::SendMessageW(hWndCtrl, WM_GETFONT, 0, 0));
			const auto hOldFont = ::SelectObject(hDC, hFont);
			::SetBkMode(hDC, TRANSPARENT);
			::SetTextColor(hDC, fDisabled ? m_pTheme->clrDlgTextDisabled : m_pTheme->clrDlgText);

			if (fPushLike) {
				const COLORREF clrBk = (fSelected || fChecked) ? m_pTheme->clrDlgCtrlPressed
					: (fHot ? m_pTheme->clrDlgCtrlHot : m_pTheme->clrDlgCtrlBk);
				const COLORREF clrBorder = (fFocus || lStyle == BS_DEFPUSHBUTTON || fChecked)
					? m_pTheme->clrDlgAccent : m_pTheme->clrDlgBtnBorder;

				//Fill full control rect with dialog background first so outer corners outside RoundRect stay clean.
				RECT rcBtn = pNMCD->rc;
				::SetBkColor(hDC, m_pTheme->clrDlgBk);
				::ExtTextOutW(hDC, 0, 0, ETO_OPAQUE, &rcBtn, nullptr, 0, nullptr);
				::InflateRect(&rcBtn, -1, -1);

				//Odd 7px ellipse diameter aligns symmetrically around GDI pixel centers to minimize corner aliasing.
				const auto iCorner = static_cast<int>(std::lround(7 * GDIUT::GetDPIScaleForHWND(hWndCtrl)));
				const auto hBr = ::CreateSolidBrush(clrBk);
				const auto hPen = ::CreatePen(PS_SOLID, 1, clrBorder);
				const auto hOldBr = ::SelectObject(hDC, hBr);
				const auto hOldPen = ::SelectObject(hDC, hPen);
				::RoundRect(hDC, rcBtn.left, rcBtn.top, rcBtn.right, rcBtn.bottom, iCorner, iCorner);
				::SelectObject(hDC, hOldPen);
				::SelectObject(hDC, hOldBr);
				::DeleteObject(hPen);
				::DeleteObject(hBr);

				if ((dwStyle & BS_BITMAP) != 0) {
					//When CDRF_SKIPDEFAULT is returned, Windows skips drawing BM_SETIMAGE bitmaps;
					//TransparentBlt keys out clrDlgBk so the glyph blends over normal/hot/pressed button fills.
					if (const auto hBmp = reinterpret_cast<HBITMAP>(::SendMessageW(hWndCtrl, BM_GETIMAGE, IMAGE_BITMAP, 0));
						hBmp != nullptr) {
						BITMAP bm { };
						if (::GetObjectW(hBmp, sizeof(BITMAP), &bm) > 0) {
							const int iX = rcBtn.left + ((rcBtn.right - rcBtn.left) - bm.bmWidth) / 2;
							const int iY = rcBtn.top + ((rcBtn.bottom - rcBtn.top) - bm.bmHeight) / 2;
							const auto hdcMem = ::CreateCompatibleDC(hDC);
							const auto hOldBmp = ::SelectObject(hdcMem, hBmp);
							::TransparentBlt(hDC, iX, iY, bm.bmWidth, bm.bmHeight, hdcMem, 0, 0, bm.bmWidth, bm.bmHeight, m_pTheme->clrDlgBk);
							::SelectObject(hdcMem, hOldBmp);
							::DeleteDC(hdcMem);
						}
					}
				}
				else {
					::DrawTextW(hDC, wszText, -1, &rcBtn, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
				}

				::SelectObject(hDC, hOldFont);
				return CDRF_SKIPDEFAULT;
			}

			if (lStyle == BS_CHECKBOX || lStyle == BS_AUTOCHECKBOX || lStyle == BS_RADIOBUTTON || lStyle == BS_AUTORADIOBUTTON) {
				//Preserve the native themed glyph on the left; match comctl32's exact text offset
				//(glyph width + SM_CXEDGE) so label placement stays consistent across DPI scales.
				const auto uDpi = ::GetDpiForWindow(hWndCtrl);
				const auto flDPIScale = static_cast<float>(uDpi) / USER_DEFAULT_SCREEN_DPI;
				SIZE sizeGlyph { std::lround(13 * flDPIScale), std::lround(13 * flDPIScale) };

				if (const auto hTheme = ::OpenThemeData(hWndCtrl, L"Button"); hTheme != nullptr) {
					const int iPartId = (lStyle == BS_RADIOBUTTON || lStyle == BS_AUTORADIOBUTTON) ? BP_RADIOBUTTON : BP_CHECKBOX;
					::GetThemePartSize(hTheme, hDC, iPartId, CBS_UNCHECKEDNORMAL, nullptr, TS_DRAW, &sizeGlyph);
					::CloseThemeData(hTheme);
				}

				const int iGap = ::GetSystemMetricsForDpi(SM_CXEDGE, uDpi);
				RECT rcText = pNMCD->rc;
				rcText.left += sizeGlyph.cx + iGap;
				::SetBkColor(hDC, m_pTheme->clrDlgBk);
				::ExtTextOutW(hDC, 0, 0, ETO_OPAQUE, &rcText, nullptr, 0, nullptr);
				::DrawTextW(hDC, wszText, -1, &rcText, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
				::SelectObject(hDC, hOldFont);

				return CDRF_SKIPDEFAULT;
			}

			::SelectObject(hDC, hOldFont);
			return CDRF_DODEFAULT;
		}
		static auto CALLBACK SubclassProcTabctrl(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam,
			UINT_PTR uIDSubclass, DWORD_PTR dwRefData) -> LRESULT {
			switch (uMsg) {
			case WM_ERASEBKGND:
				return TRUE;
			case WM_PAINT: {
				const auto pClr = reinterpret_cast<const HEXTHEMECOLORS*>(dwRefData);
				if (pClr == nullptr) { break; }

				PAINTSTRUCT ps { };
				const auto hDC = ::BeginPaint(hWnd, &ps);
				RECT rcClient { };
				::GetClientRect(hWnd, &rcClient);
				::SetBkColor(hDC, pClr->clrDlgBk);
				::ExtTextOutW(hDC, 0, 0, ETO_OPAQUE, &rcClient, nullptr, 0, nullptr);

				const auto iCount = static_cast<int>(::SendMessageW(hWnd, TCM_GETITEMCOUNT, 0, 0));
				const auto iCurSel = static_cast<int>(::SendMessageW(hWnd, TCM_GETCURSEL, 0, 0));
				const auto hFont = reinterpret_cast<HFONT>(::SendMessageW(hWnd, WM_GETFONT, 0, 0));
				const auto hOldFont = ::SelectObject(hDC, hFont);
				const auto hPenBorder = ::CreatePen(PS_SOLID, 1, pClr->clrDlgBorder);
				const auto hOldPen = ::SelectObject(hDC, hPenBorder);
				::SetBkMode(hDC, TRANSPARENT);

				RECT rcFirstTab { };
				if (iCount > 0) {
					::SendMessageW(hWnd, TCM_GETITEMRECT, 0, reinterpret_cast<LPARAM>(&rcFirstTab));
				}

				//Draw pane border right below the tab strip.
				const int iPaneTop = iCount > 0 ? rcFirstTab.bottom : rcClient.top;
				const RECT rcPane { rcClient.left, iPaneTop, rcClient.right, rcClient.bottom };
				::SelectObject(hDC, ::GetStockObject(NULL_BRUSH));
				::Rectangle(hDC, rcPane.left, rcPane.top, rcPane.right, rcPane.bottom);

				//Draw each tab item.
				for (int i = 0; i < iCount; ++i) {
					RECT rcTab { };
					::SendMessageW(hWnd, TCM_GETITEMRECT, i, reinterpret_cast<LPARAM>(&rcTab));
					const bool fSel = (i == iCurSel);
					if (fSel) {
						rcTab.top -= 2;
						rcTab.bottom += 1; //Overlap top pane border seamlessly.
					}

					::SetBkColor(hDC, fSel ? pClr->clrDlgCtrlBk : pClr->clrDlgBk);
					::ExtTextOutW(hDC, 0, 0, ETO_OPAQUE, &rcTab, nullptr, 0, nullptr);

					//Top and side borders of the tab.
					::MoveToEx(hDC, rcTab.left, rcTab.bottom - 1, nullptr);
					::LineTo(hDC, rcTab.left, rcTab.top);
					::LineTo(hDC, rcTab.right - 1, rcTab.top);
					::LineTo(hDC, rcTab.right - 1, rcTab.bottom);

					wchar_t wszText[128];
					TCITEMW tci { .mask { TCIF_TEXT }, .pszText { wszText }, .cchTextMax { static_cast<int>(std::size(wszText)) } };
					::SendMessageW(hWnd, TCM_GETITEMW, i, reinterpret_cast<LPARAM>(&tci));

					::SetTextColor(hDC, fSel ? pClr->clrDlgEditText : pClr->clrDlgText);
					::DrawTextW(hDC, wszText, -1, &rcTab, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
				}

				::SelectObject(hDC, hOldPen);
				::DeleteObject(hPenBorder);
				::SelectObject(hDC, hOldFont);
				::EndPaint(hWnd, &ps);
				return 0;
			}
			case WM_NCDESTROY:
				::RemoveWindowSubclass(hWnd, SubclassProcTabctrl, uIDSubclass);
				break;
			default:
				break;
			}

			return ::DefSubclassProc(hWnd, uMsg, wParam, lParam);
		}
	private:
		const HEXTHEMECOLORS* m_pTheme { };
		HBRUSH m_hBrushBk { };
		HBRUSH m_hBrushEdit { };
	};
};

namespace HEXCTRL::INTERNAL::simd {
#if defined(_M_IX86) || defined(_M_X64)
	[[nodiscard]] bool HasAVX2() {
	#ifdef HEXCTRL_FORCE_AVX1
		return false;
	#elif defined(HEXCTRL_FORCE_AVX2) // ^^^ HEXCTRL_FORCE_AVX1 / vvv HEXCTRL_FORCE_AVX2
		return true;
	#else // ^^^ HEXCTRL_FORCE_AVX2 / vvv Runtime check.
		const static bool fHasAVX2 = []() {
			int arrInfo[4] { };
			::__cpuid(arrInfo, 0);
			if (arrInfo[0] < 7)
				return false;

			::__cpuidex(arrInfo, 7, 0);
			return (arrInfo[1] & 0b00100000U) != 0;
			}();
		return fHasAVX2;
	#endif
	}

	template<typename T> //Vector of integral types: __m128i, __m256i.
	concept TVecIntegral = std::same_as<T, __m128i> || std::same_as<T, __m256i>;

	template<typename T> //Vector of floating types: __m128, __m128d, __m256, __m256d.
	concept TVecFloat = std::same_as<T, __m128> || std::same_as<T, __m128d>
		|| std::same_as<T, __m256> || std::same_as<T, __m256d>;

	template<ut::TSize1248 TIntegral, TVecIntegral TVec>	//Bytes swap inside vector of integral types.
	[[nodiscard]] auto __vectorcall ByteSwapVec(const TVec mVecT)noexcept->TVec {
		if constexpr (std::same_as<TVec, __m128i>) { //128 Integrals.
			if constexpr (sizeof(TIntegral) == sizeof(std::uint8_t)) { //1 bytes.
				return mVecT;
			}
			else if constexpr (sizeof(TIntegral) == sizeof(std::uint16_t)) { //2 bytes.
				const auto m128iMask = _mm_setr_epi8(1, 0, 3, 2, 5, 4, 7, 6, 9, 8, 11, 10, 13, 12, 15, 14);
				return _mm_shuffle_epi8(mVecT, m128iMask);
			}
			else if constexpr (sizeof(TIntegral) == sizeof(std::uint32_t)) { //4 bytes.
				const auto m128iMask = _mm_setr_epi8(3, 2, 1, 0, 7, 6, 5, 4, 11, 10, 9, 8, 15, 14, 13, 12);
				return _mm_shuffle_epi8(mVecT, m128iMask);
			}
			else if constexpr (sizeof(TIntegral) == sizeof(std::uint64_t)) { //8 bytes.
				const auto m128iMask = _mm_setr_epi8(7, 6, 5, 4, 3, 2, 1, 0, 15, 14, 13, 12, 11, 10, 9, 8);
				return _mm_shuffle_epi8(mVecT, m128iMask);
			}
		}
		else if constexpr (std::same_as<TVec, __m256i>) { //256 Integrals.
			if constexpr (sizeof(TIntegral) == sizeof(std::uint8_t)) { //1 bytes.
				return mVecT;
			}
			else if constexpr (sizeof(TIntegral) == sizeof(std::uint16_t)) { //2 bytes.
				const auto m256iMask = _mm256_setr_epi8(1, 0, 3, 2, 5, 4, 7, 6, 9, 8, 11, 10, 13, 12, 15, 14,
					1, 0, 3, 2, 5, 4, 7, 6, 9, 8, 11, 10, 13, 12, 15, 14);
				return _mm256_shuffle_epi8(mVecT, m256iMask);
			}
			else if constexpr (sizeof(TIntegral) == sizeof(std::uint32_t)) { //4 bytes.
				const auto m256iMask = _mm256_setr_epi8(3, 2, 1, 0, 7, 6, 5, 4, 11, 10, 9, 8, 15, 14, 13, 12,
					3, 2, 1, 0, 7, 6, 5, 4, 11, 10, 9, 8, 15, 14, 13, 12);
				return _mm256_shuffle_epi8(mVecT, m256iMask);
			}
			else if constexpr (sizeof(TIntegral) == sizeof(std::uint64_t)) { //8 bytes.
				const auto m256iMask = _mm256_setr_epi8(7, 6, 5, 4, 3, 2, 1, 0, 15, 14, 13, 12, 11, 10, 9, 8,
					7, 6, 5, 4, 3, 2, 1, 0, 15, 14, 13, 12, 11, 10, 9, 8);
				return _mm256_shuffle_epi8(mVecT, m256iMask);
			}
		}
		else { return mVecT; }
	}

	template<TVecFloat TVec>
	[[nodiscard]] auto __vectorcall ByteSwapVec(const TVec mVecT)noexcept->TVec {
		if constexpr (std::same_as<TVec, __m128>) { //128-bit floats.
			return _mm_castsi128_ps(ByteSwapVec<std::uint32_t>(_mm_castps_si128(mVecT)));
		}
		else if constexpr (std::same_as<TVec, __m128d>) { //128-bit doubles.
			return _mm_castsi128_pd(ByteSwapVec<std::uint64_t>(_mm_castpd_si128(mVecT)));
		}
		else if constexpr (std::same_as<TVec, __m256>) { //256-bit floats.
			return _mm256_castsi256_ps(ByteSwapVec<std::uint32_t>(_mm256_castps_si256(mVecT)));
		}
		else if constexpr (std::same_as<TVec, __m256d>) { //256-bit doubles.
			return _mm256_castsi256_pd(ByteSwapVec<std::uint64_t>(_mm256_castpd_si256(mVecT)));
		}
		else { return mVecT; }
	}
#endif // ^^^ _M_IX86 || _M_X64
	//This compile-time function is to prevent code bloat caused by instantiating
	//templates for 256-bit vectors, which are never used on the ARM64 arch.
	//And also it eliminates the need for "#if defined(...)" switch at a call site.
	[[nodiscard]] consteval bool HasVector256() noexcept {
	#if defined(_M_IX86) || defined(_M_X64)
		return true;
	#else
		return false;
	#endif
	}

	enum class EVecType : std::uint8_t {
		VECTOR_128 = 16U, //SSE4.2, ARM64NEON.
		VECTOR_256 = 32U  //AVX2.
	};

	[[nodiscard]] auto GetVectorType() -> EVecType {
		using enum EVecType;
	#if defined(_M_IX86) || defined(_M_X64)
		return HasAVX2() ? VECTOR_256 : VECTOR_128;
	#elif defined(_M_ARM64) //^^^ _M_IX86 || _M_X64 / vvv _M_ARM64
		return VECTOR_128;
	#endif //^^^ _M_ARM64
	}

	[[nodiscard]] constexpr auto VecTypeToSize(EVecType eVecType) -> std::uint32_t {
		using enum EVecType;
		switch (eVecType) {
		case VECTOR_128: return 16U;
		case VECTOR_256: return 32U;
		default:
			return 0U;
		};
	}

//MemCmp*.
#if defined(_M_IX86) || defined(_M_X64)
	template<EVecType eVecType> //Mask matching u8Val.
	[[nodiscard]] __forceinline auto MemCmpVecMask1(const std::byte* pData, std::uint8_t u8Val) noexcept -> std::uint32_t {
		if constexpr (eVecType == EVecType::VECTOR_128) {
			const auto m128iWhere = _mm_loadu_si128(reinterpret_cast<const __m128i*>(pData));
			const auto m128iWhat = _mm_set1_epi8(static_cast<char>(u8Val));
			return static_cast<std::uint32_t>(_mm_movemask_epi8(_mm_cmpeq_epi8(m128iWhere, m128iWhat)));
		}
		else if constexpr (eVecType == EVecType::VECTOR_256) {
			const auto m256iWhere = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(pData));
			const auto m256iWhat = _mm256_set1_epi8(static_cast<char>(u8Val));
			return static_cast<std::uint32_t>(_mm256_movemask_epi8(_mm256_cmpeq_epi8(m256iWhere, m256iWhat)));
		}
	}

	template<EVecType eVecType> //Mask matching either u8Val1 or u8Val2.
	[[nodiscard]] __forceinline auto MemCmpVecMask1(const std::byte* pData, std::uint8_t u8Val1, std::uint8_t u8Val2)noexcept
		-> std::uint32_t {
		if constexpr (eVecType == EVecType::VECTOR_128) {
			const auto m128iWhere = _mm_loadu_si128(reinterpret_cast<const __m128i*>(pData));
			const auto m128iEq1 = _mm_cmpeq_epi8(m128iWhere, _mm_set1_epi8(static_cast<char>(u8Val1)));
			const auto m128iEq2 = _mm_cmpeq_epi8(m128iWhere, _mm_set1_epi8(static_cast<char>(u8Val2)));
			return static_cast<std::uint32_t>(_mm_movemask_epi8(_mm_or_si128(m128iEq1, m128iEq2)));
		}
		else if constexpr (eVecType == EVecType::VECTOR_256) {
			const auto m256iWhere = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(pData));
			const auto m256iEq1 = _mm256_cmpeq_epi8(m256iWhere, _mm256_set1_epi8(static_cast<char>(u8Val1)));
			const auto m256iEq2 = _mm256_cmpeq_epi8(m256iWhere, _mm256_set1_epi8(static_cast<char>(u8Val2)));
			return static_cast<std::uint32_t>(_mm256_movemask_epi8(_mm256_or_si256(m256iEq1, m256iEq2)));
		}
	}

	template<EVecType eVecType, bool fEqual>
	[[nodiscard]] __forceinline auto MemCmpVecEQ1(const std::byte* pWhere, std::uint8_t u8What) noexcept -> std::uint64_t {
		auto u32Mask = MemCmpVecMask1<eVecType>(pWhere, u8What);
		if constexpr (!fEqual) {
			if constexpr (eVecType == EVecType::VECTOR_128) {
				u32Mask ^= 0xFFFFU;
			}
			else if constexpr (eVecType == EVecType::VECTOR_256) {
				u32Mask ^= 0xFFFFFFFFU;
			}
		}

		if (u32Mask == 0) {
			return 0xFFFFFFFFU;
		}

		return std::countr_zero(u32Mask);
	}

	template<EVecType eVecType, bool fEqual>
	[[nodiscard]] __forceinline auto MemCmpVecEQ2(const std::byte* pWhere, std::uint16_t u16What)noexcept -> std::uint64_t {
		std::uint32_t u32Mask0;
		std::uint32_t u32Mask1;
		if constexpr (eVecType == EVecType::VECTOR_128) {
			//Bytes:  0x01020304050607080910111213141516
			const auto m128iWhere0 = _mm_loadu_si128(reinterpret_cast<const __m128i*>(pWhere));
			//Become: 0x02030405060708091011121314151600 after right-shift the vector.
			const auto m128iWhere1 = _mm_srli_si128(m128iWhere0, 1); //Shifting-right the whole vector by 1 byte.
			const auto m128iWhat = _mm_set1_epi16(u16What);
			const auto m128iResult0 = _mm_cmpeq_epi16(m128iWhere0, m128iWhat);
			const auto m128iResult1 = _mm_cmpeq_epi16(m128iWhere1, m128iWhat); //Comparing both loads simultaneously.
			u32Mask0 = _mm_movemask_epi8(m128iResult0);
			//Shifting-left the mask by 1 to compensate previous 1 byte right-shift by _mm_srli_si128.
			u32Mask1 = _mm_movemask_epi8(m128iResult1) << 1;

			//Inverting only the first 16 bits, the mask size (16 * 8 = 128vec).
			if constexpr (!fEqual) {
				u32Mask0 ^= 0xFFFFU;
				u32Mask1 ^= 0xFFFFU;
			}

			//Setting the zero bit to 0, because it's always 0 after left-shifting the mask above.
			//Setting the last bit to 0, because two last bytes don't participate in the search, in a right-shifted vector.
			//We've already left-shifted the mask, so zeroing remaining bit.

			u32Mask1 &= 0b01111111'11111110U;
		}
		else if constexpr (eVecType == EVecType::VECTOR_256) {
			const auto m256iWhere0 = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(pWhere));
			const auto m256iHighLane = _mm256_permute2x128_si256(m256iWhere0, _mm256_setzero_si256(), 0x21);
			const auto m256iWhere1 = _mm256_alignr_epi8(m256iHighLane, m256iWhere0, 1);
			const auto m256iWhat = _mm256_set1_epi16(u16What);
			const auto m256iResult0 = _mm256_cmpeq_epi16(m256iWhere0, m256iWhat);
			const auto m256iResult1 = _mm256_cmpeq_epi16(m256iWhere1, m256iWhat);
			u32Mask0 = _mm256_movemask_epi8(m256iResult0);
			u32Mask1 = _mm256_movemask_epi8(m256iResult1) << 1;

			//Inverting all 32 bits (32 * 8 = 256vec).
			if constexpr (!fEqual) {
				u32Mask0 ^= 0xFFFFFFFFU;
				u32Mask1 ^= 0xFFFFFFFFU;
			}

			u32Mask1 &= 0b01111111'11111111'11111111'11111110U;
		}

		const auto u32Mask = u32Mask0 | u32Mask1;
		if (u32Mask == 0) {
			return 0xFFFFFFFFU;
		}

		return std::countr_zero(u32Mask); //Larger than "vector_size_in_bytes - 1" means not found, all in mask are zeros.
	}

	template<EVecType eVecType, bool fEqual>
	[[nodiscard]] __forceinline auto MemCmpVecEQ4(const std::byte* pWhere, std::uint32_t u32What)noexcept -> std::uint64_t {
		std::uint32_t u32Mask0;
		std::uint32_t u32Mask1;
		std::uint32_t u32Mask2;
		std::uint32_t u32Mask3;
		if constexpr (eVecType == EVecType::VECTOR_128) {
			const auto m128iWhere0 = _mm_loadu_si128(reinterpret_cast<const __m128i*>(pWhere));
			const auto m128iWhere1 = _mm_srli_si128(m128iWhere0, 1);
			const auto m128iWhere2 = _mm_srli_si128(m128iWhere0, 2);
			const auto m128iWhere3 = _mm_srli_si128(m128iWhere0, 3);
			const auto m128iWhat = _mm_set1_epi32(u32What);
			const auto m128iResult0 = _mm_cmpeq_epi32(m128iWhere0, m128iWhat);
			const auto m128iResult1 = _mm_cmpeq_epi32(m128iWhere1, m128iWhat);
			const auto m128iResult2 = _mm_cmpeq_epi32(m128iWhere2, m128iWhat);
			const auto m128iResult3 = _mm_cmpeq_epi32(m128iWhere3, m128iWhat);
			u32Mask0 = _mm_movemask_epi8(m128iResult0);
			u32Mask1 = _mm_movemask_epi8(m128iResult1) << 1;
			u32Mask2 = _mm_movemask_epi8(m128iResult2) << 2;
			u32Mask3 = _mm_movemask_epi8(m128iResult3) << 3;

			if constexpr (!fEqual) {
				u32Mask0 ^= 0xFFFFU;
				u32Mask1 ^= 0xFFFFU;
				u32Mask2 ^= 0xFFFFU;
				u32Mask3 ^= 0xFFFFU;
			}

			//Setting the first bits in the masks to 0, because they're always 0 after left-shifting the masks above.
			//Setting the last bits to 0, because four last bytes in the right-shifted vector don't participate in the search.
			//We've already left-shifted the mask, so zeroing remaining bits.

			u32Mask1 &= 0b00011111'11111110U;
			u32Mask2 &= 0b00111111'11111100U;
			u32Mask3 &= 0b01111111'11111000U;
		}
		else if constexpr (eVecType == EVecType::VECTOR_256) {
			const auto m256iWhere0 = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(pWhere));
			const auto m256iHighLane = _mm256_permute2x128_si256(m256iWhere0, _mm256_setzero_si256(), 0x21);
			const auto m256iWhere1 = _mm256_alignr_epi8(m256iHighLane, m256iWhere0, 1);
			const auto m256iWhere2 = _mm256_alignr_epi8(m256iHighLane, m256iWhere0, 2);
			const auto m256iWhere3 = _mm256_alignr_epi8(m256iHighLane, m256iWhere0, 3);
			const auto m256iWhat = _mm256_set1_epi32(u32What);
			const auto m256iResult0 = _mm256_cmpeq_epi32(m256iWhere0, m256iWhat);
			const auto m256iResult1 = _mm256_cmpeq_epi32(m256iWhere1, m256iWhat);
			const auto m256iResult2 = _mm256_cmpeq_epi32(m256iWhere2, m256iWhat);
			const auto m256iResult3 = _mm256_cmpeq_epi32(m256iWhere3, m256iWhat);
			u32Mask0 = _mm256_movemask_epi8(m256iResult0);
			u32Mask1 = _mm256_movemask_epi8(m256iResult1) << 1;
			u32Mask2 = _mm256_movemask_epi8(m256iResult2) << 2;
			u32Mask3 = _mm256_movemask_epi8(m256iResult3) << 3;

			if constexpr (!fEqual) {
				u32Mask0 ^= 0xFFFFFFFFU;
				u32Mask1 ^= 0xFFFFFFFFU;
				u32Mask2 ^= 0xFFFFFFFFU;
				u32Mask3 ^= 0xFFFFFFFFU;
			}

			u32Mask1 &= 0b00011111'11111111'11111111'11111110U;
			u32Mask2 &= 0b00111111'11111111'11111111'11111100U;
			u32Mask3 &= 0b01111111'11111111'11111111'11111000U;
		}

		const auto u32Mask = u32Mask0 | u32Mask1 | u32Mask2 | u32Mask3;
		if (u32Mask == 0) {
			return 0xFFFFFFFFU;
		}

		return std::countr_zero(u32Mask);
	}
#elif defined(_M_ARM64) //^^^ _M_IX86 || _M_X64 / vvv _M_ARM64
	//Helper to convert a 16-byte NEON comparison mask (0xFF or 0x00 per lane) into a 16-bit bitmask.
	[[nodiscard]] __forceinline auto NeonMovemaskU8(uint8x16_t vMask)noexcept -> std::uint32_t {
		alignas(16) static constexpr std::uint8_t arrWeights[16] {
			1, 2, 4, 8, 16, 32, 64, 128, 1, 2, 4, 8, 16, 32, 64, 128 };
		const auto vWeights = vld1q_u8(arrWeights);
		const auto vBits = vandq_u8(vMask, vWeights);
		const auto u32Lo = static_cast<std::uint32_t>(vaddv_u8(vget_low_u8(vBits)));
		const auto u32Hi = static_cast<std::uint32_t>(vaddv_u8(vget_high_u8(vBits)));
		return u32Lo | (u32Hi << 8);
	}

	template<EVecType eVecType> //Mask matching u8Val.
	[[nodiscard]] __forceinline auto MemCmpVecMask1(const std::byte* pData, std::uint8_t u8Val)noexcept -> std::uint32_t {
		static_assert(eVecType == EVecType::VECTOR_128, "ARM64 only supports 128-bit vectors.");
		const auto vWhere = vld1q_u8(reinterpret_cast<const std::uint8_t*>(pData));
		const auto vWhat = vdupq_n_u8(u8Val);
		return NeonMovemaskU8(vceqq_u8(vWhere, vWhat));
	}

	template<EVecType eVecType> //Mask matching either u8Val1 or u8Val2.
	[[nodiscard]] __forceinline auto MemCmpVecMask1(const std::byte* pData, std::uint8_t u8Val1, std::uint8_t u8Val2)noexcept
		-> std::uint32_t {
		static_assert(eVecType == EVecType::VECTOR_128, "ARM64 only supports 128-bit vectors.");
		const auto vWhere = vld1q_u8(reinterpret_cast<const std::uint8_t*>(pData));
		const auto vEq1 = vceqq_u8(vWhere, vdupq_n_u8(u8Val1));
		const auto vEq2 = vceqq_u8(vWhere, vdupq_n_u8(u8Val2));
		return NeonMovemaskU8(vorrq_u8(vEq1, vEq2));
	}

	template<EVecType eVecType, bool fEqual>
	[[nodiscard]] __forceinline auto MemCmpVecEQ1(const std::byte* pWhere, std::uint8_t u8What)noexcept -> std::uint64_t {
		static_assert(eVecType == EVecType::VECTOR_128, "ARM64 only supports 128-bit vectors.");
		auto u32Mask = MemCmpVecMask1<eVecType>(pWhere, u8What);
		if constexpr (!fEqual) {
			u32Mask ^= 0xFFFFU;
		}

		if (u32Mask == 0) {
			return 0xFFFFFFFFU;
		}

		return std::countr_zero(u32Mask);
	}

	template<EVecType eVecType, bool fEqual>
	[[nodiscard]] __forceinline auto MemCmpVecEQ2(const std::byte* pWhere, std::uint16_t u16What)noexcept -> std::uint64_t {
		static_assert(eVecType == EVecType::VECTOR_128, "ARM64 only supports 128-bit vectors.");
		const auto vWhere0 = vld1q_u8(reinterpret_cast<const std::uint8_t*>(pWhere));
		//Shift-right the 128-bit vector by 1 byte using vextq_u8(vWhere0, vZero, 1).
		const auto vWhere1 = vextq_u8(vWhere0, vdupq_n_u8(0), 1);
		const auto vWhat = vdupq_n_u16(u16What);
		const auto vRes0 = vreinterpretq_u8_u16(vceqq_u16(vreinterpretq_u16_u8(vWhere0), vWhat));
		const auto vRes1 = vreinterpretq_u8_u16(vceqq_u16(vreinterpretq_u16_u8(vWhere1), vWhat));
		auto u32Mask0 = NeonMovemaskU8(vRes0);
		auto u32Mask1 = NeonMovemaskU8(vRes1) << 1;

		if constexpr (!fEqual) {
			u32Mask0 ^= 0xFFFFU;
			u32Mask1 ^= 0xFFFFU;
		}

		//Zero bit 0 (shifted out) and bit 15 (trailing incomplete 16-bit element).
		u32Mask1 &= 0b01111111'11111110U;

		const auto u32Mask = u32Mask0 | u32Mask1;
		if (u32Mask == 0) {
			return 0xFFFFFFFFU;
		}

		return std::countr_zero(u32Mask);
	}

	template<EVecType eVecType, bool fEqual>
	[[nodiscard]] __forceinline auto MemCmpVecEQ4(const std::byte* pWhere, std::uint32_t u32What)noexcept -> std::uint64_t {
		static_assert(eVecType == EVecType::VECTOR_128, "ARM64 only supports 128-bit vectors.");
		const auto vWhere0 = vld1q_u8(reinterpret_cast<const std::uint8_t*>(pWhere));
		const auto vZero = vdupq_n_u8(0);
		const auto vWhere1 = vextq_u8(vWhere0, vZero, 1);
		const auto vWhere2 = vextq_u8(vWhere0, vZero, 2);
		const auto vWhere3 = vextq_u8(vWhere0, vZero, 3);
		const auto vWhat = vdupq_n_u32(u32What);
		const auto vRes0 = vreinterpretq_u8_u32(vceqq_u32(vreinterpretq_u32_u8(vWhere0), vWhat));
		const auto vRes1 = vreinterpretq_u8_u32(vceqq_u32(vreinterpretq_u32_u8(vWhere1), vWhat));
		const auto vRes2 = vreinterpretq_u8_u32(vceqq_u32(vreinterpretq_u32_u8(vWhere2), vWhat));
		const auto vRes3 = vreinterpretq_u8_u32(vceqq_u32(vreinterpretq_u32_u8(vWhere3), vWhat));
		auto u32Mask0 = NeonMovemaskU8(vRes0);
		auto u32Mask1 = NeonMovemaskU8(vRes1) << 1;
		auto u32Mask2 = NeonMovemaskU8(vRes2) << 2;
		auto u32Mask3 = NeonMovemaskU8(vRes3) << 3;

		if constexpr (!fEqual) {
			u32Mask0 ^= 0xFFFFU;
			u32Mask1 ^= 0xFFFFU;
			u32Mask2 ^= 0xFFFFU;
			u32Mask3 ^= 0xFFFFU;
		}

		//Zero out-of-bounds lanes from shifted vectors (offsets 13, 14, 15 cannot hold a 4-byte value).
		u32Mask1 &= 0b00011111'11111110U;
		u32Mask2 &= 0b00111111'11111100U;
		u32Mask3 &= 0b01111111'11111000U;

		const auto u32Mask = u32Mask0 | u32Mask1 | u32Mask2 | u32Mask3;
		if (u32Mask == 0) {
			return 0xFFFFFFFFU;
		}

		return std::countr_zero(u32Mask);
	}
#endif //^^^ _M_ARM64

//ModifyOperVec.
#if defined(_M_IX86) || defined(_M_X64)
	void OperVec128_i8(std::byte* pData, const HEXMODIFY& hm) {
		auto m128iData = _mm_loadu_si128(reinterpret_cast<const __m128i*>(pData));
		const auto i8OperData = ut::LoadOperData<std::int8_t>(hm);
		const auto m128iOper = _mm_set1_epi8(i8OperData);

		using enum EHexOperMode;
		switch (hm.eOperMode) {
		case OPER_ASSIGN: //Implemented as MODIFY_REPEAT.
			return;
		case OPER_ADD:
			m128iData = _mm_add_epi8(m128iData, m128iOper);
			break;
		case OPER_SUB:
			m128iData = _mm_sub_epi8(m128iData, m128iOper);
			break;
		case OPER_MUL: {
			const auto m128iEven = _mm_mullo_epi16(m128iData, m128iOper);
			const auto m128iOdd = _mm_mullo_epi16(_mm_srli_epi16(m128iData, 8), _mm_srli_epi16(m128iOper, 8));
			m128iData = _mm_or_si128(_mm_slli_epi16(m128iOdd, 8), _mm_srli_epi16(_mm_slli_epi16(m128iEven, 8), 8));
			break;
		}
		case OPER_DIV: {
			if (i8OperData == 0) { return; }
			alignas(16) std::int8_t i8Data[16];
			_mm_store_si128(reinterpret_cast<__m128i*>(i8Data), m128iData);
			m128iData = _mm_setr_epi8(i8Data[0] / i8OperData, i8Data[1] / i8OperData, i8Data[2] / i8OperData, i8Data[3] / i8OperData,
				i8Data[4] / i8OperData, i8Data[5] / i8OperData, i8Data[6] / i8OperData, i8Data[7] / i8OperData,
				i8Data[8] / i8OperData, i8Data[9] / i8OperData, i8Data[10] / i8OperData, i8Data[11] / i8OperData,
				i8Data[12] / i8OperData, i8Data[13] / i8OperData, i8Data[14] / i8OperData, i8Data[15] / i8OperData);
			break;
		}
		case OPER_CLAMP_MIN:
			m128iData = _mm_max_epi8(m128iData, m128iOper);
			break;
		case OPER_CLAMP_MAX:
			m128iData = _mm_min_epi8(m128iData, m128iOper);
			break;
		case OPER_SWAP: //Not needed for the int8_t.
			return;
		case OPER_OR:
			m128iData = _mm_or_si128(m128iData, m128iOper);
			break;
		case OPER_XOR:
			m128iData = _mm_xor_si128(m128iData, m128iOper);
			break;
		case OPER_AND:
			m128iData = _mm_and_si128(m128iData, m128iOper);
			break;
		case OPER_NOT:
			m128iData = _mm_xor_si128(m128iData, _mm_set1_epi8(-1));
			break;
		case OPER_SHL:
			if (i8OperData < 1) { return; }
			m128iData = (i8OperData >= 8) ? _mm_setzero_si128()
				: _mm_and_si128(_mm_slli_epi16(m128iData, i8OperData), _mm_set1_epi8(static_cast<char>(0xFFU << i8OperData)));
			break;
		case OPER_SHR: { //Arithmetical shift.
			if (i8OperData < 1) { return; }
			const auto iBitsShift = (i8OperData >= 8) ? 7 : i8OperData;
			const auto m128iHi = _mm_and_si128(_mm_srai_epi16(m128iData, iBitsShift),
				_mm_set1_epi16(static_cast<short>(0xFF00)));
			const auto m128iLo = _mm_and_si128(_mm_srai_epi16(_mm_slli_epi16(m128iData, 8), 8 + iBitsShift),
				_mm_set1_epi16(0x00FF));
			m128iData = _mm_or_si128(m128iHi, m128iLo);
			break;
		}
		case OPER_ROTL: {
			const auto iBitsShift = static_cast<int>(static_cast<std::uint8_t>(i8OperData) & 7U);
			if (iBitsShift == 0) { return; }
			const auto m128iLo = _mm_and_si128(_mm_slli_epi16(m128iData, iBitsShift),
				_mm_set1_epi8(static_cast<char>(0xFFU << iBitsShift)));
			const auto m128iHi = _mm_and_si128(_mm_srli_epi16(m128iData, 8 - iBitsShift),
				_mm_set1_epi8(static_cast<char>(0xFFU >> (8 - iBitsShift))));
			m128iData = _mm_or_si128(m128iLo, m128iHi);
			break;
		}
		case OPER_ROTR: {
			const auto iBitsShift = static_cast<int>(static_cast<std::uint8_t>(i8OperData) & 7U);
			if (iBitsShift == 0) { return; }
			const auto m128iHi = _mm_and_si128(_mm_srli_epi16(m128iData, iBitsShift),
				_mm_set1_epi8(static_cast<char>(0xFFU >> iBitsShift)));
			const auto m128iLo = _mm_and_si128(_mm_slli_epi16(m128iData, 8 - iBitsShift),
				_mm_set1_epi8(static_cast<char>(0xFFU << (8 - iBitsShift))));
			m128iData = _mm_or_si128(m128iHi, m128iLo);
			break;
		}
		case OPER_BITREV: {
			const auto m128iLookup = _mm_setr_epi8(0x0, 0x8, 0x4, 0xC, 0x2, 0xA, 0x6, 0xE, 0x1, 0x9, 0x5, 0xD, 0x3, 0xB, 0x7, 0xF);
			const auto m128iMask = _mm_set1_epi8(0x0F);
			const auto m128iLo = _mm_and_si128(m128iData, m128iMask);
			const auto m128iHi = _mm_and_si128(_mm_srli_epi16(m128iData, 4), m128iMask);
			const auto m128iRevLo = _mm_slli_epi16(_mm_shuffle_epi8(m128iLookup, m128iLo), 4);
			const auto m128iRevHi = _mm_shuffle_epi8(m128iLookup, m128iHi);
			m128iData = _mm_or_si128(m128iRevLo, m128iRevHi);
			break;
		}
		default:
			ut::DBG_REPORT(L"Unsupported int8_t operation.");
			return;
		}

		_mm_storeu_si128(reinterpret_cast<__m128i*>(pData), m128iData);
	}

	void OperVec128_u8(std::byte* pData, const HEXMODIFY& hm) {
		auto m128iData = _mm_loadu_si128(reinterpret_cast<const __m128i*>(pData));
		const auto u8OperData = ut::LoadOperData<std::uint8_t>(hm);
		const auto m128iOper = _mm_set1_epi8(static_cast<char>(u8OperData));

		using enum EHexOperMode;
		switch (hm.eOperMode) {
		case OPER_ASSIGN: //Implemented as MODIFY_REPEAT.
			return;
		case OPER_ADD:
			m128iData = _mm_add_epi8(m128iData, m128iOper);
			break;
		case OPER_SUB:
			m128iData = _mm_sub_epi8(m128iData, m128iOper);
			break;
		case OPER_MUL: {
			const auto m128iEven = _mm_mullo_epi16(m128iData, m128iOper);
			const auto m128iOdd = _mm_mullo_epi16(_mm_srli_epi16(m128iData, 8), _mm_srli_epi16(m128iOper, 8));
			m128iData = _mm_or_si128(_mm_slli_epi16(m128iOdd, 8), _mm_and_si128(m128iEven, _mm_set1_epi16(0x00FF)));
			break;
		}
		case OPER_DIV: {
			if (u8OperData == 0) { return; }
			alignas(16) std::uint8_t u8Data[16];
			_mm_store_si128(reinterpret_cast<__m128i*>(u8Data), m128iData);
			m128iData = _mm_setr_epi8(u8Data[0] / u8OperData, u8Data[1] / u8OperData, u8Data[2] / u8OperData, u8Data[3] / u8OperData,
				u8Data[4] / u8OperData, u8Data[5] / u8OperData, u8Data[6] / u8OperData, u8Data[7] / u8OperData,
				u8Data[8] / u8OperData, u8Data[9] / u8OperData, u8Data[10] / u8OperData, u8Data[11] / u8OperData,
				u8Data[12] / u8OperData, u8Data[13] / u8OperData, u8Data[14] / u8OperData, u8Data[15] / u8OperData);
			break;
		}
		case OPER_CLAMP_MIN:
			m128iData = _mm_max_epu8(m128iData, m128iOper);
			break;
		case OPER_CLAMP_MAX:
			m128iData = _mm_min_epu8(m128iData, m128iOper);
			break;
		case OPER_SWAP: //Not needed for uint8_t.
			return;
		case OPER_OR:
			m128iData = _mm_or_si128(m128iData, m128iOper);
			break;
		case OPER_XOR:
			m128iData = _mm_xor_si128(m128iData, m128iOper);
			break;
		case OPER_AND:
			m128iData = _mm_and_si128(m128iData, m128iOper);
			break;
		case OPER_NOT:
			m128iData = _mm_xor_si128(m128iData, _mm_set1_epi8(-1));
			break;
		case OPER_SHL:
			if (u8OperData < 1) { return; }
			m128iData = (u8OperData >= 8) ? _mm_setzero_si128()
				: _mm_and_si128(_mm_slli_epi16(m128iData, u8OperData), _mm_set1_epi8(static_cast<char>(0xFFU << u8OperData)));
			break;
		case OPER_SHR: //Logical shift.
			if (u8OperData < 1) { return; }
			m128iData = (u8OperData >= 8) ? _mm_setzero_si128()
				: _mm_and_si128(_mm_srli_epi16(m128iData, u8OperData), _mm_set1_epi8(static_cast<char>(0xFFU >> u8OperData)));
			break;
		case OPER_ROTL: {
			const auto iBitsShift = static_cast<int>(u8OperData & 7U);
			if (iBitsShift == 0) { return; }
			const auto m128iLo = _mm_and_si128(_mm_slli_epi16(m128iData, iBitsShift),
				_mm_set1_epi8(static_cast<char>(0xFFU << iBitsShift)));
			const auto m128iHi = _mm_and_si128(_mm_srli_epi16(m128iData, 8 - iBitsShift),
				_mm_set1_epi8(static_cast<char>(0xFFU >> (8 - iBitsShift))));
			m128iData = _mm_or_si128(m128iLo, m128iHi);
			break;
		}
		case OPER_ROTR: {
			const auto iBitsShift = static_cast<int>(u8OperData & 7U);
			if (iBitsShift == 0) { return; }
			const auto m128iHi = _mm_and_si128(_mm_srli_epi16(m128iData, iBitsShift),
				_mm_set1_epi8(static_cast<char>(0xFFU >> iBitsShift)));
			const auto m128iLo = _mm_and_si128(_mm_slli_epi16(m128iData, 8 - iBitsShift),
				_mm_set1_epi8(static_cast<char>(0xFFU << (8 - iBitsShift))));
			m128iData = _mm_or_si128(m128iHi, m128iLo);
			break;
		}
		case OPER_BITREV: {
			const auto m128iLookup = _mm_setr_epi8(0x0, 0x8, 0x4, 0xC, 0x2, 0xA, 0x6, 0xE, 0x1, 0x9, 0x5, 0xD, 0x3, 0xB, 0x7, 0xF);
			const auto m128iMask = _mm_set1_epi8(0x0F);
			const auto m128iLo = _mm_and_si128(m128iData, m128iMask);
			const auto m128iHi = _mm_and_si128(_mm_srli_epi16(m128iData, 4), m128iMask);
			const auto m128iRevLo = _mm_slli_epi16(_mm_shuffle_epi8(m128iLookup, m128iLo), 4);
			const auto m128iRevHi = _mm_shuffle_epi8(m128iLookup, m128iHi);
			m128iData = _mm_or_si128(m128iRevLo, m128iRevHi);
			break;
		}
		default:
			ut::DBG_REPORT(L"Unsupported uint8_t operation.");
			return;
		}

		_mm_storeu_si128(reinterpret_cast<__m128i*>(pData), m128iData);
	}

	void OperVec128_i16(std::byte* pData, const HEXMODIFY& hm) {
		auto m128iData = _mm_loadu_si128(reinterpret_cast<const __m128i*>(pData));
		if (hm.fBigEndian) {
			m128iData = ByteSwapVec<std::int16_t>(m128iData);
		}

		const auto i16Oper = ut::LoadOperData<std::int16_t>(hm);
		const auto m128iOper = _mm_set1_epi16(i16Oper);

		using enum EHexOperMode;
		switch (hm.eOperMode) {
		case OPER_ASSIGN: //Implemented as MODIFY_REPEAT.
			return;
		case OPER_ADD:
			m128iData = _mm_add_epi16(m128iData, m128iOper);
			break;
		case OPER_SUB:
			m128iData = _mm_sub_epi16(m128iData, m128iOper);
			break;
		case OPER_MUL:
			m128iData = _mm_mullo_epi16(m128iData, m128iOper);
			break;
		case OPER_DIV: {
			if (i16Oper == 0) { return; }
			alignas(16) std::int16_t i16Data[8];
			_mm_store_si128(reinterpret_cast<__m128i*>(i16Data), m128iData);
			m128iData = _mm_setr_epi16(static_cast<std::int16_t>(static_cast<int>(i16Data[0]) / i16Oper),
				static_cast<std::int16_t>(static_cast<int>(i16Data[1]) / i16Oper),
				static_cast<std::int16_t>(static_cast<int>(i16Data[2]) / i16Oper),
				static_cast<std::int16_t>(static_cast<int>(i16Data[3]) / i16Oper),
				static_cast<std::int16_t>(static_cast<int>(i16Data[4]) / i16Oper),
				static_cast<std::int16_t>(static_cast<int>(i16Data[5]) / i16Oper),
				static_cast<std::int16_t>(static_cast<int>(i16Data[6]) / i16Oper),
				static_cast<std::int16_t>(static_cast<int>(i16Data[7]) / i16Oper));
			break;
		}
		case OPER_CLAMP_MIN:
			m128iData = _mm_max_epi16(m128iData, m128iOper);
			break;
		case OPER_CLAMP_MAX:
			m128iData = _mm_min_epi16(m128iData, m128iOper);
			break;
		case OPER_SWAP:
			m128iData = ByteSwapVec<std::int16_t>(m128iData);
			break;
		case OPER_OR:
			m128iData = _mm_or_si128(m128iData, m128iOper);
			break;
		case OPER_XOR:
			m128iData = _mm_xor_si128(m128iData, m128iOper);
			break;
		case OPER_AND:
			m128iData = _mm_and_si128(m128iData, m128iOper);
			break;
		case OPER_NOT:
			m128iData = _mm_xor_si128(m128iData, _mm_set1_epi8(-1));
			break;
		case OPER_SHL:
			if (i16Oper < 1) { return; }
			m128iData = _mm_slli_epi16(m128iData, i16Oper);
			break;
		case OPER_SHR:
			if (i16Oper < 1) { return; }
			m128iData = _mm_srai_epi16(m128iData, i16Oper); //Arithmetic shift.
			break;
		case OPER_ROTL: {
			const auto iBitsShift = static_cast<int>(static_cast<std::uint16_t>(i16Oper) & 15U);
			if (iBitsShift == 0) { return; }
			m128iData = _mm_or_si128(_mm_slli_epi16(m128iData, iBitsShift), _mm_srli_epi16(m128iData, 16 - iBitsShift));
			break;
		}
		case OPER_ROTR: {
			const auto iBitsShift = static_cast<int>(static_cast<std::uint16_t>(i16Oper) & 15U);
			if (iBitsShift == 0) { return; }
			m128iData = _mm_or_si128(_mm_srli_epi16(m128iData, iBitsShift), _mm_slli_epi16(m128iData, 16 - iBitsShift));
			break;
		}
		case OPER_BITREV: {
			const auto m128iLUT = _mm_setr_epi8(0x0, 0x8, 0x4, 0xC, 0x2, 0xA, 0x6, 0xE, 0x1, 0x9, 0x5, 0xD, 0x3, 0xB, 0x7, 0xF);
			const auto m128iMask = _mm_set1_epi8(0x0F);
			const auto m128iLoNib = _mm_and_si128(m128iData, m128iMask);
			const auto m128iHiNib = _mm_and_si128(_mm_srli_epi16(m128iData, 4), m128iMask);
			m128iData = _mm_or_si128(_mm_slli_epi16(_mm_shuffle_epi8(m128iLUT, m128iLoNib), 4), _mm_shuffle_epi8(m128iLUT, m128iHiNib));
			m128iData = ByteSwapVec<std::int16_t>(m128iData);
			break;
		}
		default:
			ut::DBG_REPORT(L"Unsupported int16_t operation.");
			return;
		}

		if (hm.fBigEndian) { //Swap bytes back.
			m128iData = ByteSwapVec<std::int16_t>(m128iData);
		}

		_mm_storeu_si128(reinterpret_cast<__m128i*>(pData), m128iData);
	}

	void OperVec128_u16(std::byte* pData, const HEXMODIFY& hm) {
		auto m128iData = _mm_loadu_si128(reinterpret_cast<const __m128i*>(pData));
		if (hm.fBigEndian) {
			m128iData = ByteSwapVec<std::uint16_t>(m128iData);
		}

		const auto u16OperData = ut::LoadOperData<std::uint16_t>(hm);
		const auto m128iOper = _mm_set1_epi16(static_cast<short>(u16OperData));

		using enum EHexOperMode;
		switch (hm.eOperMode) {
		case OPER_ASSIGN: //Implemented as MODIFY_REPEAT.
			return;
		case OPER_ADD:
			m128iData = _mm_add_epi16(m128iData, m128iOper);
			break;
		case OPER_SUB:
			m128iData = _mm_sub_epi16(m128iData, m128iOper);
			break;
		case OPER_MUL:
			m128iData = _mm_mullo_epi16(m128iData, m128iOper);
			break;
		case OPER_DIV: {
			if (u16OperData == 0) { return; }
			alignas(16) std::uint16_t u16Data[8];
			_mm_store_si128(reinterpret_cast<__m128i*>(u16Data), m128iData);
			m128iData = _mm_setr_epi16(u16Data[0] / u16OperData, u16Data[1] / u16OperData, u16Data[2] / u16OperData,
				u16Data[3] / u16OperData, u16Data[4] / u16OperData, u16Data[5] / u16OperData, u16Data[6] / u16OperData,
				u16Data[7] / u16OperData);
			break;
		}
		case OPER_CLAMP_MIN:
			m128iData = _mm_max_epu16(m128iData, m128iOper);
			break;
		case OPER_CLAMP_MAX:
			m128iData = _mm_min_epu16(m128iData, m128iOper);
			break;
		case OPER_SWAP:
			m128iData = ByteSwapVec<std::uint16_t>(m128iData);
			break;
		case OPER_OR:
			m128iData = _mm_or_si128(m128iData, m128iOper);
			break;
		case OPER_XOR:
			m128iData = _mm_xor_si128(m128iData, m128iOper);
			break;
		case OPER_AND:
			m128iData = _mm_and_si128(m128iData, m128iOper);
			break;
		case OPER_NOT:
			m128iData = _mm_xor_si128(m128iData, _mm_set1_epi8(-1));
			break;
		case OPER_SHL:
			if (u16OperData < 1) { return; }
			m128iData = _mm_slli_epi16(m128iData, u16OperData);
			break;
		case OPER_SHR:
			if (u16OperData < 1) { return; }
			m128iData = _mm_srli_epi16(m128iData, u16OperData); //Logical shift.
			break;
		case OPER_ROTL: {
			const auto iBitsShift = static_cast<int>(u16OperData & 15U);
			if (iBitsShift == 0) { return; }
			m128iData = _mm_or_si128(_mm_slli_epi16(m128iData, iBitsShift), _mm_srli_epi16(m128iData, 16 - iBitsShift));
			break;
		}
		case OPER_ROTR: {
			const auto iBitsShift = static_cast<int>(u16OperData & 15U);
			if (iBitsShift == 0) { return; }
			m128iData = _mm_or_si128(_mm_srli_epi16(m128iData, iBitsShift), _mm_slli_epi16(m128iData, 16 - iBitsShift));
			break;
		}
		case OPER_BITREV: {
			const auto m128iLUT = _mm_setr_epi8(0x0, 0x8, 0x4, 0xC, 0x2, 0xA, 0x6, 0xE, 0x1, 0x9, 0x5, 0xD, 0x3, 0xB, 0x7, 0xF);
			const auto m128iMask = _mm_set1_epi8(0x0F);
			const auto m128iLoNib = _mm_and_si128(m128iData, m128iMask);
			const auto m128iHiNib = _mm_and_si128(_mm_srli_epi16(m128iData, 4), m128iMask);
			m128iData = _mm_or_si128(_mm_slli_epi16(_mm_shuffle_epi8(m128iLUT, m128iLoNib), 4), _mm_shuffle_epi8(m128iLUT, m128iHiNib));
			m128iData = ByteSwapVec<std::uint16_t>(m128iData);
			break;
		}
		default:
			ut::DBG_REPORT(L"Unsupported uint16_t operation.");
			return;
		}

		if (hm.fBigEndian) { //Swap bytes back.
			m128iData = ByteSwapVec<std::uint16_t>(m128iData);
		}

		_mm_storeu_si128(reinterpret_cast<__m128i*>(pData), m128iData);
	}

	void OperVec128_i32(std::byte* pData, const HEXMODIFY& hm) {
		auto m128iData = _mm_loadu_si128(reinterpret_cast<const __m128i*>(pData));
		if (hm.fBigEndian) {
			m128iData = ByteSwapVec<std::int32_t>(m128iData);
		}

		const auto i32Oper = ut::LoadOperData<std::int32_t>(hm);
		const auto m128iOper = _mm_set1_epi32(i32Oper);

		using enum EHexOperMode;
		switch (hm.eOperMode) {
		case OPER_ASSIGN: //Implemented as MODIFY_REPEAT.
			return;
		case OPER_ADD:
			m128iData = _mm_add_epi32(m128iData, m128iOper);
			break;
		case OPER_SUB:
			m128iData = _mm_sub_epi32(m128iData, m128iOper);
			break;
		case OPER_MUL:
			m128iData = _mm_mullo_epi32(m128iData, m128iOper);
			break;
		case OPER_DIV: {
			if (i32Oper == 0) { return; }
			alignas(16) std::int32_t i32Data[4];
			_mm_store_si128(reinterpret_cast<__m128i*>(i32Data), m128iData);
			m128iData = _mm_setr_epi32(i32Data[0] / i32Oper, i32Data[1] / i32Oper, i32Data[2] / i32Oper, i32Data[3] / i32Oper);
			break;
		}
		case OPER_CLAMP_MIN:
			m128iData = _mm_max_epi32(m128iData, m128iOper);
			break;
		case OPER_CLAMP_MAX:
			m128iData = _mm_min_epi32(m128iData, m128iOper);
			break;
		case OPER_SWAP:
			m128iData = ByteSwapVec<std::int32_t>(m128iData);
			break;
		case OPER_OR:
			m128iData = _mm_or_si128(m128iData, m128iOper);
			break;
		case OPER_XOR:
			m128iData = _mm_xor_si128(m128iData, m128iOper);
			break;
		case OPER_AND:
			m128iData = _mm_and_si128(m128iData, m128iOper);
			break;
		case OPER_NOT:
			m128iData = _mm_xor_si128(m128iData, _mm_set1_epi8(-1));
			break;
		case OPER_SHL:
			if (i32Oper < 1) { return; }
			m128iData = _mm_slli_epi32(m128iData, i32Oper);
			break;
		case OPER_SHR:
			if (i32Oper < 1) { return; }
			m128iData = _mm_srai_epi32(m128iData, i32Oper); //Arithmetic shift.
			break;
		case OPER_ROTL: {
			const int iBitsShift = static_cast<int>(static_cast<std::uint32_t>(i32Oper) & 31U);
			if (iBitsShift == 0) { return; }
			m128iData = _mm_or_si128(_mm_slli_epi32(m128iData, iBitsShift), _mm_srli_epi32(m128iData, 32 - iBitsShift));
			break;
		}
		case OPER_ROTR: {
			const int iBitsShift = static_cast<int>(static_cast<std::uint32_t>(i32Oper) & 31U);
			if (iBitsShift == 0) { return; }
			m128iData = _mm_or_si128(_mm_srli_epi32(m128iData, iBitsShift), _mm_slli_epi32(m128iData, 32 - iBitsShift));
			break;
		}
		case OPER_BITREV: {
			const auto m128iLUT = _mm_setr_epi8(0x0, 0x8, 0x4, 0xC, 0x2, 0xA, 0x6, 0xE, 0x1, 0x9, 0x5, 0xD, 0x3, 0xB, 0x7, 0xF);
			const auto m128iMask = _mm_set1_epi8(0x0F);
			const auto m128iLoNib = _mm_and_si128(m128iData, m128iMask);
			const auto m128iHiNib = _mm_and_si128(_mm_srli_epi16(m128iData, 4), m128iMask);
			//Reverse bits within each byte.
			m128iData = _mm_or_si128(_mm_slli_epi16(_mm_shuffle_epi8(m128iLUT, m128iLoNib), 4), _mm_shuffle_epi8(m128iLUT, m128iHiNib));
			//Reverse byte order within each 32-bit lane.
			m128iData = ByteSwapVec<std::int32_t>(m128iData);
			break;
		}
		default:
			ut::DBG_REPORT(L"Unsupported int32_t operation.");
			return;
		}

		if (hm.fBigEndian) { //Swap bytes back.
			m128iData = ByteSwapVec<std::int32_t>(m128iData);
		}

		_mm_storeu_si128(reinterpret_cast<__m128i*>(pData), m128iData);
	}

	void OperVec128_u32(std::byte* pData, const HEXMODIFY& hm) {
		auto m128iData = _mm_loadu_si128(reinterpret_cast<const __m128i*>(pData));
		if (hm.fBigEndian) {
			m128iData = ByteSwapVec<std::uint32_t>(m128iData);
		}

		const auto u32OperData = ut::LoadOperData<std::uint32_t>(hm);
		const auto m128iOper = _mm_set1_epi32(static_cast<int>(u32OperData));

		using enum EHexOperMode;
		switch (hm.eOperMode) {
		case OPER_ASSIGN: //Implemented as MODIFY_REPEAT.
			return;
		case OPER_ADD:
			m128iData = _mm_add_epi32(m128iData, m128iOper);
			break;
		case OPER_SUB:
			m128iData = _mm_sub_epi32(m128iData, m128iOper);
			break;
		case OPER_MUL:
			m128iData = _mm_mullo_epi32(m128iData, m128iOper);
			break;
		case OPER_DIV: {
			if (u32OperData == 0) { return; }
			alignas(16) std::uint32_t u32Data[4];
			_mm_store_si128(reinterpret_cast<__m128i*>(u32Data), m128iData);
			m128iData = _mm_setr_epi32(static_cast<int>(u32Data[0] / u32OperData), static_cast<int>(u32Data[1] / u32OperData),
				static_cast<int>(u32Data[2] / u32OperData), static_cast<int>(u32Data[3] / u32OperData));
			break;
		}
		case OPER_CLAMP_MIN:
			m128iData = _mm_max_epu32(m128iData, m128iOper);
			break;
		case OPER_CLAMP_MAX:
			m128iData = _mm_min_epu32(m128iData, m128iOper);
			break;
		case OPER_SWAP:
			m128iData = ByteSwapVec<std::uint32_t>(m128iData);
			break;
		case OPER_OR:
			m128iData = _mm_or_si128(m128iData, m128iOper);
			break;
		case OPER_XOR:
			m128iData = _mm_xor_si128(m128iData, m128iOper);
			break;
		case OPER_AND:
			m128iData = _mm_and_si128(m128iData, m128iOper);
			break;
		case OPER_NOT:
			m128iData = _mm_xor_si128(m128iData, _mm_set1_epi8(-1));
			break;
		case OPER_SHL:
			if (u32OperData < 1) { return; }
			m128iData = _mm_slli_epi32(m128iData, static_cast<int>(u32OperData));
			break;
		case OPER_SHR:
			if (u32OperData < 1) { return; }
			m128iData = _mm_srli_epi32(m128iData, static_cast<int>(u32OperData)); //Logical shift.
			break;
		case OPER_ROTL: {
			const int iBitsShift = static_cast<int>(u32OperData & 31U);
			if (iBitsShift == 0) { return; }
			m128iData = _mm_or_si128(_mm_slli_epi32(m128iData, iBitsShift), _mm_srli_epi32(m128iData, 32 - iBitsShift));
			break;
		}
		case OPER_ROTR: {
			const int iBitsShift = static_cast<int>(u32OperData & 31U);
			if (iBitsShift == 0) { return; }
			m128iData = _mm_or_si128(_mm_srli_epi32(m128iData, iBitsShift), _mm_slli_epi32(m128iData, 32 - iBitsShift));
			break;
		}
		case OPER_BITREV: {
			const auto m128iLUT = _mm_setr_epi8(0x0, 0x8, 0x4, 0xC, 0x2, 0xA, 0x6, 0xE, 0x1, 0x9, 0x5, 0xD, 0x3, 0xB, 0x7, 0xF);
			const auto m128iMask = _mm_set1_epi8(0x0F);
			const auto m128iLoNib = _mm_and_si128(m128iData, m128iMask);
			const auto m128iHiNib = _mm_and_si128(_mm_srli_epi16(m128iData, 4), m128iMask);
			//Reverse bits within each byte.
			m128iData = _mm_or_si128(_mm_slli_epi16(_mm_shuffle_epi8(m128iLUT, m128iLoNib), 4), _mm_shuffle_epi8(m128iLUT, m128iHiNib));
			//Reverse byte order within each 32-bit lane.
			m128iData = ByteSwapVec<std::uint32_t>(m128iData);
			break;
		}
		default:
			ut::DBG_REPORT(L"Unsupported uint32_t operation.");
			return;
		}

		if (hm.fBigEndian) { //Swap bytes back.
			m128iData = ByteSwapVec<std::uint32_t>(m128iData);
		}

		_mm_storeu_si128(reinterpret_cast<__m128i*>(pData), m128iData);
	}

	void OperVec128_i64(std::byte* pData, const HEXMODIFY& hm) {
		auto m128iData = _mm_loadu_si128(reinterpret_cast<const __m128i*>(pData));
		if (hm.fBigEndian) {
			m128iData = ByteSwapVec<std::int64_t>(m128iData);
		}

		const auto i64Oper = ut::LoadOperData<std::int64_t>(hm);
		const auto m128iOper = _mm_set1_epi64x(i64Oper);

		using enum EHexOperMode;
		switch (hm.eOperMode) {
		case OPER_ASSIGN: //Implemented as MODIFY_REPEAT.
			return;
		case OPER_ADD:
			m128iData = _mm_add_epi64(m128iData, m128iOper);
			break;
		case OPER_SUB:
			m128iData = _mm_sub_epi64(m128iData, m128iOper);
			break;
		case OPER_MUL: {
			//Emulate _mm_mullo_epi64: (a_lo * b_lo) + (((a_hi * b_lo) + (a_lo * b_hi)) << 32).
			const auto m128iDataHi = _mm_srli_epi64(m128iData, 32);
			const auto m128iOperHi = _mm_srli_epi64(m128iOper, 32);
			const auto m128iProdLo = _mm_mul_epu32(m128iData, m128iOper);
			const auto m128iCross1 = _mm_mullo_epi32(m128iDataHi, m128iOper);
			const auto m128iCross2 = _mm_mullo_epi32(m128iData, m128iOperHi);
			const auto m128iCross = _mm_slli_epi64(_mm_add_epi32(m128iCross1, m128iCross2), 32);
			m128iData = _mm_add_epi64(m128iProdLo, m128iCross);
			break;
		}
		case OPER_DIV: {
			if (i64Oper == 0) { return; }
			alignas(16) std::int64_t i64Data[2];
			_mm_store_si128(reinterpret_cast<__m128i*>(i64Data), m128iData);
			m128iData = _mm_setr_epi64x(i64Data[0] / i64Oper, i64Data[1] / i64Oper);
			break;
		}
		case OPER_CLAMP_MIN: {
			const auto m128iMask = _mm_cmpgt_epi64(m128iData, m128iOper);
			m128iData = _mm_blendv_epi8(m128iOper, m128iData, m128iMask);
			break;
		}
		case OPER_CLAMP_MAX: {
			const auto m128iMask = _mm_cmpgt_epi64(m128iOper, m128iData);
			m128iData = _mm_blendv_epi8(m128iOper, m128iData, m128iMask);
			break;
		}
		case OPER_SWAP:
			m128iData = ByteSwapVec<std::int64_t>(m128iData);
			break;
		case OPER_OR:
			m128iData = _mm_or_si128(m128iData, m128iOper);
			break;
		case OPER_XOR:
			m128iData = _mm_xor_si128(m128iData, m128iOper);
			break;
		case OPER_AND:
			m128iData = _mm_and_si128(m128iData, m128iOper);
			break;
		case OPER_NOT:
			m128iData = _mm_xor_si128(m128iData, _mm_set1_epi8(-1));
			break;
		case OPER_SHL:
			if (i64Oper < 1) { return; }
			m128iData = (i64Oper >= 64) ? _mm_setzero_si128() : _mm_slli_epi64(m128iData, static_cast<int>(i64Oper));
			break;
		case OPER_SHR: {
			if (i64Oper < 1) { return; }
			const int iBitsShift = (i64Oper >= 64) ? 63 : static_cast<int>(i64Oper);
			const auto m128iSign = _mm_cmpgt_epi64(_mm_setzero_si128(), m128iData);
			const auto m128iLogical = _mm_srli_epi64(m128iData, iBitsShift);
			const auto m128iSignFill = _mm_slli_epi64(m128iSign, 64 - iBitsShift);
			m128iData = _mm_or_si128(m128iLogical, m128iSignFill);
			break;
		}
		case OPER_ROTL: {
			const int iBitsShift = static_cast<int>(static_cast<std::uint64_t>(i64Oper) & 63ULL);
			if (iBitsShift == 0) { return; }
			m128iData = _mm_or_si128(_mm_slli_epi64(m128iData, iBitsShift), _mm_srli_epi64(m128iData, 64 - iBitsShift));
			break;
		}
		case OPER_ROTR: {
			const int iBitsShift = static_cast<int>(static_cast<std::uint64_t>(i64Oper) & 63ULL);
			if (iBitsShift == 0) { return; }
			m128iData = _mm_or_si128(_mm_srli_epi64(m128iData, iBitsShift), _mm_slli_epi64(m128iData, 64 - iBitsShift));
			break;
		}
		case OPER_BITREV: {
			const auto m128iLUT = _mm_setr_epi8(0x0, 0x8, 0x4, 0xC, 0x2, 0xA, 0x6, 0xE, 0x1, 0x9, 0x5, 0xD, 0x3, 0xB, 0x7, 0xF);
			const auto m128iMask = _mm_set1_epi8(0x0F);
			const auto m128iLoNib = _mm_and_si128(m128iData, m128iMask);
			const auto m128iHiNib = _mm_and_si128(_mm_srli_epi16(m128iData, 4), m128iMask);
			//Reverse bits within each byte.
			m128iData = _mm_or_si128(_mm_slli_epi16(_mm_shuffle_epi8(m128iLUT, m128iLoNib), 4), _mm_shuffle_epi8(m128iLUT, m128iHiNib));
			//Reverse byte order within each 64-bit lane.
			m128iData = ByteSwapVec<std::int64_t>(m128iData);
			break;
		}
		default:
			ut::DBG_REPORT(L"Unsupported int64_t operation.");
			return;
		}

		if (hm.fBigEndian) { //Swap bytes back.
			m128iData = ByteSwapVec<std::int64_t>(m128iData);
		}

		_mm_storeu_si128(reinterpret_cast<__m128i*>(pData), m128iData);
	}

	void OperVec128_u64(std::byte* pData, const HEXMODIFY& hm) {
		auto m128iData = _mm_loadu_si128(reinterpret_cast<const __m128i*>(pData));
		if (hm.fBigEndian) {
			m128iData = ByteSwapVec<std::uint64_t>(m128iData);
		}

		const auto u64OperData = ut::LoadOperData<std::uint64_t>(hm);
		const auto m128iOper = _mm_set1_epi64x(static_cast<long long>(u64OperData));

		using enum EHexOperMode;
		switch (hm.eOperMode) {
		case OPER_ASSIGN: //Implemented as MODIFY_REPEAT.
			return;
		case OPER_ADD:
			m128iData = _mm_add_epi64(m128iData, m128iOper);
			break;
		case OPER_SUB:
			m128iData = _mm_sub_epi64(m128iData, m128iOper);
			break;
		case OPER_MUL: {
			//Emulate _mm_mullo_epi64: (a_lo * b_lo) + (((a_hi * b_lo) + (a_lo * b_hi)) << 32).
			const auto m128iDataHi = _mm_srli_epi64(m128iData, 32);
			const auto m128iOperHi = _mm_srli_epi64(m128iOper, 32);
			const auto m128iProdLo = _mm_mul_epu32(m128iData, m128iOper);
			const auto m128iCross1 = _mm_mullo_epi32(m128iDataHi, m128iOper);
			const auto m128iCross2 = _mm_mullo_epi32(m128iData, m128iOperHi);
			const auto m128iCross = _mm_slli_epi64(_mm_add_epi32(m128iCross1, m128iCross2), 32);
			m128iData = _mm_add_epi64(m128iProdLo, m128iCross);
			break;
		}
		case OPER_DIV: {
			if (u64OperData == 0) { return; }
			alignas(16) std::uint64_t u64Data[2];
			_mm_store_si128(reinterpret_cast<__m128i*>(u64Data), m128iData);
			m128iData = _mm_setr_epi64x(
				static_cast<long long>(u64Data[0] / u64OperData),
				static_cast<long long>(u64Data[1] / u64OperData));
			break;
		}
		case OPER_CLAMP_MIN: {
			const auto m128iSignBit = _mm_set1_epi64x(static_cast<long long>(0x8000000000000000ULL));
			const auto m128iDataFlip = _mm_xor_si128(m128iData, m128iSignBit);
			const auto m128iOperFlip = _mm_xor_si128(m128iOper, m128iSignBit);
			const auto m128iMask = _mm_cmpgt_epi64(m128iDataFlip, m128iOperFlip);
			m128iData = _mm_blendv_epi8(m128iOper, m128iData, m128iMask);
			break;
		}
		case OPER_CLAMP_MAX: {
			const auto m128iSignBit = _mm_set1_epi64x(static_cast<long long>(0x8000000000000000ULL));
			const auto m128iDataFlip = _mm_xor_si128(m128iData, m128iSignBit);
			const auto m128iOperFlip = _mm_xor_si128(m128iOper, m128iSignBit);
			const auto m128iMask = _mm_cmpgt_epi64(m128iOperFlip, m128iDataFlip);
			m128iData = _mm_blendv_epi8(m128iOper, m128iData, m128iMask);
			break;
		}
		case OPER_SWAP:
			m128iData = ByteSwapVec<std::uint64_t>(m128iData);
			break;
		case OPER_OR:
			m128iData = _mm_or_si128(m128iData, m128iOper);
			break;
		case OPER_XOR:
			m128iData = _mm_xor_si128(m128iData, m128iOper);
			break;
		case OPER_AND:
			m128iData = _mm_and_si128(m128iData, m128iOper);
			break;
		case OPER_NOT:
			m128iData = _mm_xor_si128(m128iData, _mm_set1_epi8(-1));
			break;
		case OPER_SHL:
			if (u64OperData < 1) { return; }
			m128iData = _mm_slli_epi64(m128iData, static_cast<int>(u64OperData));
			break;
		case OPER_SHR:
			if (u64OperData < 1) { return; }
			m128iData = _mm_srli_epi64(m128iData, static_cast<int>(u64OperData)); //Logical shift.
			break;
		case OPER_ROTL: {
			const int iBitsShift = static_cast<int>(u64OperData & 63ULL);
			if (iBitsShift == 0) { return; }
			m128iData = _mm_or_si128(_mm_slli_epi64(m128iData, iBitsShift), _mm_srli_epi64(m128iData, 64 - iBitsShift));
			break;
		}
		case OPER_ROTR: {
			const int iBitsShift = static_cast<int>(u64OperData & 63ULL);
			if (iBitsShift == 0) { return; }
			m128iData = _mm_or_si128(_mm_srli_epi64(m128iData, iBitsShift), _mm_slli_epi64(m128iData, 64 - iBitsShift));
			break;
		}
		case OPER_BITREV: {
			const auto m128iLUT = _mm_setr_epi8(0x0, 0x8, 0x4, 0xC, 0x2, 0xA, 0x6, 0xE, 0x1, 0x9, 0x5, 0xD, 0x3, 0xB, 0x7, 0xF);
			const auto m128iMask = _mm_set1_epi8(0x0F);
			const auto m128iLoNib = _mm_and_si128(m128iData, m128iMask);
			const auto m128iHiNib = _mm_and_si128(_mm_srli_epi16(m128iData, 4), m128iMask);
			//Reverse bits within each byte.
			m128iData = _mm_or_si128(_mm_slli_epi16(_mm_shuffle_epi8(m128iLUT, m128iLoNib), 4), _mm_shuffle_epi8(m128iLUT, m128iHiNib));
			//Reverse byte order within each 64-bit lane.
			m128iData = ByteSwapVec<std::uint64_t>(m128iData);
			break;
		}
		default:
			ut::DBG_REPORT(L"Unsupported uint64_t operation.");
			return;
		}

		if (hm.fBigEndian) { //Swap bytes back.
			m128iData = ByteSwapVec<std::uint64_t>(m128iData);
		}

		_mm_storeu_si128(reinterpret_cast<__m128i*>(pData), m128iData);
	}

	void OperVec128_f(std::byte* pData, const HEXMODIFY& hm) {
		//Loading with integrals to avoid strict aliasing and alignment UB for floats.
		//Then casting to floats with the _mm_castsi128_ps, which is a no-op.
		auto m128iData = _mm_loadu_si128(reinterpret_cast<const __m128i*>(pData));
		if (hm.fBigEndian) {
			m128iData = ByteSwapVec<std::uint32_t>(m128iData);
		}
		auto m128Data = _mm_castsi128_ps(m128iData);

		const auto flOperData = ut::LoadOperData<float>(hm);
		if (!std::isfinite(flOperData)) { return; }

		const auto m128Oper = _mm_set_ps1(flOperData);

		using enum EHexOperMode;
		switch (hm.eOperMode) {
		case OPER_ASSIGN: //Implemented as MODIFY_REPEAT.
			return;
		case OPER_ADD:
			m128Data = _mm_add_ps(m128Data, m128Oper);
			break;
		case OPER_SUB:
			m128Data = _mm_sub_ps(m128Data, m128Oper);
			break;
		case OPER_MUL:
			m128Data = _mm_mul_ps(m128Data, m128Oper);
			break;
		case OPER_DIV:
			if (flOperData == 0.F) { return; }
			m128Data = _mm_div_ps(m128Data, m128Oper);
			break;
		case OPER_CLAMP_MIN:
			m128Data = _mm_max_ps(m128Data, m128Oper);
			break;
		case OPER_CLAMP_MAX:
			m128Data = _mm_min_ps(m128Data, m128Oper);
			break;
		case OPER_SWAP:
			m128Data = ByteSwapVec(m128Data);
			break;
		default:
			ut::DBG_REPORT(L"Unsupported float operation.");
			return;
		}

		m128iData = _mm_castps_si128(m128Data); //No-op.
		if (hm.fBigEndian) { //Swap bytes back.
			m128iData = ByteSwapVec<std::uint32_t>(m128iData);
		}

		_mm_storeu_si128(reinterpret_cast<__m128i*>(pData), m128iData);
	}

	void OperVec128_d(std::byte* pData, const HEXMODIFY& hm) {
		//Loading with integrals to avoid strict aliasing and alignment UB for doubles.
		//Then casting to doubles with the _mm_castsi128_pd, which is a no-op.
		auto m128iData = _mm_loadu_si128(reinterpret_cast<const __m128i*>(pData));
		if (hm.fBigEndian) {
			m128iData = ByteSwapVec<std::uint64_t>(m128iData);
		}
		auto m128dData = _mm_castsi128_pd(m128iData);

		const auto dblOperData = ut::LoadOperData<double>(hm);
		if (!std::isfinite(dblOperData)) { return; }

		const auto m128dOper = _mm_set1_pd(dblOperData);

		using enum EHexOperMode;
		switch (hm.eOperMode) {
		case OPER_ASSIGN: //Implemented as MODIFY_REPEAT.
			return;
		case OPER_ADD:
			m128dData = _mm_add_pd(m128dData, m128dOper);
			break;
		case OPER_SUB:
			m128dData = _mm_sub_pd(m128dData, m128dOper);
			break;
		case OPER_MUL:
			m128dData = _mm_mul_pd(m128dData, m128dOper);
			break;
		case OPER_DIV:
			if (dblOperData == 0.) { return; }
			m128dData = _mm_div_pd(m128dData, m128dOper);
			break;
		case OPER_CLAMP_MIN:
			m128dData = _mm_max_pd(m128dData, m128dOper);
			break;
		case OPER_CLAMP_MAX:
			m128dData = _mm_min_pd(m128dData, m128dOper);
			break;
		case OPER_SWAP:
			m128dData = ByteSwapVec(m128dData);
			break;
		default:
			ut::DBG_REPORT(L"Unsupported double operation.");
			return;
		}

		m128iData = _mm_castpd_si128(m128dData); //No-op.
		if (hm.fBigEndian) { //Swap bytes back.
			m128iData = ByteSwapVec<std::uint64_t>(m128iData);
		}

		_mm_storeu_si128(reinterpret_cast<__m128i*>(pData), m128iData);
	}

	void OperVec256_i8(std::byte* pData, const HEXMODIFY& hm) {
		auto m256iData = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(pData));
		const auto i8OperData = ut::LoadOperData<std::int8_t>(hm);
		const auto m256iOper = _mm256_set1_epi8(i8OperData);

		using enum EHexOperMode;
		switch (hm.eOperMode) {
		case OPER_ASSIGN: //Implemented as MODIFY_REPEAT.
			return;
		case OPER_ADD:
			m256iData = _mm256_add_epi8(m256iData, m256iOper);
			break;
		case OPER_SUB:
			m256iData = _mm256_sub_epi8(m256iData, m256iOper);
			break;
		case OPER_MUL: {
			const auto m256iEven = _mm256_mullo_epi16(m256iData, m256iOper);
			const auto m256iOdd = _mm256_mullo_epi16(_mm256_srli_epi16(m256iData, 8), _mm256_srli_epi16(m256iOper, 8));
			m256iData = _mm256_or_si256(_mm256_slli_epi16(m256iOdd, 8), _mm256_srli_epi16(_mm256_slli_epi16(m256iEven, 8), 8));
			break;
		}
		case OPER_DIV: {
			if (i8OperData == 0) { return; }
			alignas(32) std::int8_t i8Data[32];
			_mm256_store_si256(reinterpret_cast<__m256i*>(i8Data), m256iData);
			m256iData = _mm256_setr_epi8(i8Data[0] / i8OperData, i8Data[1] / i8OperData, i8Data[2] / i8OperData, i8Data[3] / i8OperData,
				i8Data[4] / i8OperData, i8Data[5] / i8OperData, i8Data[6] / i8OperData, i8Data[7] / i8OperData, i8Data[8] / i8OperData,
				i8Data[9] / i8OperData, i8Data[10] / i8OperData, i8Data[11] / i8OperData, i8Data[12] / i8OperData, i8Data[13] / i8OperData,
				i8Data[14] / i8OperData, i8Data[15] / i8OperData, i8Data[16] / i8OperData, i8Data[17] / i8OperData, i8Data[18] / i8OperData,
				i8Data[19] / i8OperData, i8Data[20] / i8OperData, i8Data[21] / i8OperData, i8Data[22] / i8OperData, i8Data[23] / i8OperData,
				i8Data[24] / i8OperData, i8Data[25] / i8OperData, i8Data[26] / i8OperData, i8Data[27] / i8OperData, i8Data[28] / i8OperData,
				i8Data[29] / i8OperData, i8Data[30] / i8OperData, i8Data[31] / i8OperData);
			break;
		}
		case OPER_CLAMP_MIN:
			m256iData = _mm256_max_epi8(m256iData, m256iOper);
			break;
		case OPER_CLAMP_MAX:
			m256iData = _mm256_min_epi8(m256iData, m256iOper);
			break;
		case OPER_SWAP: //Not needed for the int8_t.
			return;
		case OPER_OR:
			m256iData = _mm256_or_si256(m256iData, m256iOper);
			break;
		case OPER_XOR:
			m256iData = _mm256_xor_si256(m256iData, m256iOper);
			break;
		case OPER_AND:
			m256iData = _mm256_and_si256(m256iData, m256iOper);
			break;
		case OPER_NOT:
			m256iData = _mm256_xor_si256(m256iData, _mm256_set1_epi8(-1));
			break;
		case OPER_SHL:
			if (i8OperData < 1) { return; }
			m256iData = (i8OperData >= 8) ? _mm256_setzero_si256()
				: _mm256_and_si256(_mm256_slli_epi16(m256iData, i8OperData), _mm256_set1_epi8(static_cast<char>(0xFFU << i8OperData)));
			break;
		case OPER_SHR: {
			if (i8OperData < 1) { return; }
			const auto iBitsShift = (i8OperData >= 8) ? 7 : i8OperData;
			//High bytes of each 16-bit word: arithmetic shift right by s, keep high byte.
			const auto m256iHi = _mm256_and_si256(_mm256_srai_epi16(m256iData, iBitsShift),
				_mm256_set1_epi16(static_cast<short>(0xFF00)));
			//Low bytes of each 16-bit word: shift left 8 to sign-align, arithmetic shift right by (8 + s).
			const auto m256iLo = _mm256_and_si256(_mm256_srai_epi16(_mm256_slli_epi16(m256iData, 8), 8 + iBitsShift),
				_mm256_set1_epi16(0x00FF));
			m256iData = _mm256_or_si256(m256iHi, m256iLo);
			break;
		}
		case OPER_ROTL: {
			const auto iBitsShift = static_cast<int>(static_cast<std::uint8_t>(i8OperData) & 7U);
			if (iBitsShift == 0) { return; }
			const auto m256iLo = _mm256_and_si256(_mm256_slli_epi16(m256iData, iBitsShift),
				_mm256_set1_epi8(static_cast<char>(0xFFU << iBitsShift)));
			const auto m256iHi = _mm256_and_si256(_mm256_srli_epi16(m256iData, 8 - iBitsShift),
				_mm256_set1_epi8(static_cast<char>(0xFFU >> (8 - iBitsShift))));
			m256iData = _mm256_or_si256(m256iLo, m256iHi);
			break;
		}
		case OPER_ROTR: {
			const int iBitsShift = static_cast<int>(static_cast<std::uint8_t>(i8OperData) & 7U);
			if (iBitsShift == 0) { return; }
			const auto m256iHi = _mm256_and_si256(_mm256_srli_epi16(m256iData, iBitsShift),
				_mm256_set1_epi8(static_cast<char>(0xFFU >> iBitsShift)));
			const auto m256iLo = _mm256_and_si256(_mm256_slli_epi16(m256iData, 8 - iBitsShift),
				_mm256_set1_epi8(static_cast<char>(0xFFU << (8 - iBitsShift))));
			m256iData = _mm256_or_si256(m256iHi, m256iLo);
			break;
		}
		case OPER_BITREV: {
			const auto m256iLUT = _mm256_setr_epi8(
				0x0, 0x8, 0x4, 0xC, 0x2, 0xA, 0x6, 0xE, 0x1, 0x9, 0x5, 0xD, 0x3, 0xB, 0x7, 0xF,
				0x0, 0x8, 0x4, 0xC, 0x2, 0xA, 0x6, 0xE, 0x1, 0x9, 0x5, 0xD, 0x3, 0xB, 0x7, 0xF);
			const auto m256iMask = _mm256_set1_epi8(0x0F);
			const auto m256iLoNib = _mm256_and_si256(m256iData, m256iMask);
			const auto m256iHiNib = _mm256_and_si256(_mm256_srli_epi16(m256iData, 4), m256iMask);
			m256iData = _mm256_or_si256(_mm256_slli_epi16(_mm256_shuffle_epi8(m256iLUT, m256iLoNib), 4),
				_mm256_shuffle_epi8(m256iLUT, m256iHiNib));
			break;
		}
		default:
			ut::DBG_REPORT(L"Unsupported int8_t operation.");
			return;
		}

		_mm256_storeu_si256(reinterpret_cast<__m256i*>(pData), m256iData);
	}

	void OperVec256_u8(std::byte* pData, const HEXMODIFY& hm) {
		auto m256iData = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(pData));
		const auto u8Oper = ut::LoadOperData<std::uint8_t>(hm);
		const auto m256iOper = _mm256_set1_epi8(static_cast<char>(u8Oper));

		using enum EHexOperMode;
		switch (hm.eOperMode) {
		case OPER_ASSIGN: //Implemented as MODIFY_REPEAT.
			return;
		case OPER_ADD:
			m256iData = _mm256_add_epi8(m256iData, m256iOper);
			break;
		case OPER_SUB:
			m256iData = _mm256_sub_epi8(m256iData, m256iOper);
			break;
		case OPER_MUL: {
			const auto m256iEven = _mm256_mullo_epi16(m256iData, m256iOper);
			const auto m256iOdd = _mm256_mullo_epi16(_mm256_srli_epi16(m256iData, 8), _mm256_srli_epi16(m256iOper, 8));
			m256iData = _mm256_or_si256(_mm256_slli_epi16(m256iOdd, 8), _mm256_srli_epi16(_mm256_slli_epi16(m256iEven, 8), 8));
			break;
		}
		case OPER_DIV: {
			if (u8Oper == 0) { return; }
			alignas(32) std::uint8_t u8Data[32];
			_mm256_store_si256(reinterpret_cast<__m256i*>(u8Data), m256iData);
			m256iData = _mm256_setr_epi8(u8Data[0] / u8Oper, u8Data[1] / u8Oper, u8Data[2] / u8Oper,
				u8Data[3] / u8Oper, u8Data[4] / u8Oper, u8Data[5] / u8Oper, u8Data[6] / u8Oper,
				u8Data[7] / u8Oper, u8Data[8] / u8Oper, u8Data[9] / u8Oper, u8Data[10] / u8Oper,
				u8Data[11] / u8Oper, u8Data[12] / u8Oper, u8Data[13] / u8Oper, u8Data[14] / u8Oper,
				u8Data[15] / u8Oper, u8Data[16] / u8Oper, u8Data[17] / u8Oper, u8Data[18] / u8Oper,
				u8Data[19] / u8Oper, u8Data[20] / u8Oper, u8Data[21] / u8Oper, u8Data[22] / u8Oper,
				u8Data[23] / u8Oper, u8Data[24] / u8Oper, u8Data[25] / u8Oper, u8Data[26] / u8Oper,
				u8Data[27] / u8Oper, u8Data[28] / u8Oper, u8Data[29] / u8Oper, u8Data[30] / u8Oper,
				u8Data[31] / u8Oper);
			break;
		}
		case OPER_CLAMP_MIN:
			m256iData = _mm256_max_epu8(m256iData, m256iOper);
			break;
		case OPER_CLAMP_MAX:
			m256iData = _mm256_min_epu8(m256iData, m256iOper);
			break;
		case OPER_SWAP: //Not needed for the uint8_t.
			return;
		case OPER_OR:
			m256iData = _mm256_or_si256(m256iData, m256iOper);
			break;
		case OPER_XOR:
			m256iData = _mm256_xor_si256(m256iData, m256iOper);
			break;
		case OPER_AND:
			m256iData = _mm256_and_si256(m256iData, m256iOper);
			break;
		case OPER_NOT:
			m256iData = _mm256_xor_si256(m256iData, _mm256_set1_epi8(-1));
			break;
		case OPER_SHL:
			if (u8Oper < 1) { return; }
			m256iData = (u8Oper >= 8) ? _mm256_setzero_si256()
				: _mm256_and_si256(_mm256_slli_epi16(m256iData, u8Oper), _mm256_set1_epi8(static_cast<char>(0xFFU << u8Oper)));
			break;
		case OPER_SHR:
			if (u8Oper < 1) { return; }
			m256iData = _mm256_and_si256(_mm256_srli_epi16(m256iData, u8Oper),
				_mm256_set1_epi8(static_cast<char>(0xFFU >> u8Oper)));
			break;
		case OPER_ROTL: {
			const int iBitsShift = static_cast<int>(u8Oper & 7U);
			if (iBitsShift == 0) { return; }
			const auto m256iLo = _mm256_and_si256(_mm256_slli_epi16(m256iData, iBitsShift),
				_mm256_set1_epi8(static_cast<char>(0xFFU << iBitsShift)));
			const auto m256iHi = _mm256_and_si256(_mm256_srli_epi16(m256iData, 8 - iBitsShift),
				_mm256_set1_epi8(static_cast<char>(0xFFU >> (8 - iBitsShift))));
			m256iData = _mm256_or_si256(m256iLo, m256iHi);
			break;
		}
		case OPER_ROTR: {
			const int iBitsShift = static_cast<int>(u8Oper & 7U);
			if (iBitsShift == 0) { return; }
			const auto m256iHi = _mm256_and_si256(_mm256_srli_epi16(m256iData, iBitsShift),
				_mm256_set1_epi8(static_cast<char>(0xFFU >> iBitsShift)));
			const auto m256iLo = _mm256_and_si256(_mm256_slli_epi16(m256iData, 8 - iBitsShift),
				_mm256_set1_epi8(static_cast<char>(0xFFU << (8 - iBitsShift))));
			m256iData = _mm256_or_si256(m256iHi, m256iLo);
			break;
		}
		case OPER_BITREV: {
			const auto m256iLUT = _mm256_setr_epi8(
				0x0, 0x8, 0x4, 0xC, 0x2, 0xA, 0x6, 0xE, 0x1, 0x9, 0x5, 0xD, 0x3, 0xB, 0x7, 0xF,
				0x0, 0x8, 0x4, 0xC, 0x2, 0xA, 0x6, 0xE, 0x1, 0x9, 0x5, 0xD, 0x3, 0xB, 0x7, 0xF);
			const auto m256iMask = _mm256_set1_epi8(0x0F);
			const auto m256iLoNib = _mm256_and_si256(m256iData, m256iMask);
			const auto m256iHiNib = _mm256_and_si256(_mm256_srli_epi16(m256iData, 4), m256iMask);
			m256iData = _mm256_or_si256(_mm256_slli_epi16(_mm256_shuffle_epi8(m256iLUT, m256iLoNib), 4),
				_mm256_shuffle_epi8(m256iLUT, m256iHiNib));
			break;
		}
		default:
			ut::DBG_REPORT(L"Unsupported uint8_t operation.");
			return;
		}

		_mm256_storeu_si256(reinterpret_cast<__m256i*>(pData), m256iData);
	}

	void OperVec256_i16(std::byte* pData, const HEXMODIFY& hm) {
		auto m256iData = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(pData));
		if (hm.fBigEndian) {
			m256iData = ByteSwapVec<std::int16_t>(m256iData);
		}

		const auto i16OperData = ut::LoadOperData<std::int16_t>(hm);
		const auto m256iOper = _mm256_set1_epi16(i16OperData);

		using enum EHexOperMode;
		switch (hm.eOperMode) {
		case OPER_ASSIGN: //Implemented as MODIFY_REPEAT.
			return;
		case OPER_ADD:
			m256iData = _mm256_add_epi16(m256iData, m256iOper);
			break;
		case OPER_SUB:
			m256iData = _mm256_sub_epi16(m256iData, m256iOper);
			break;
		case OPER_MUL:
			m256iData = _mm256_mullo_epi16(m256iData, m256iOper);
			break;
		case OPER_DIV: {
			if (i16OperData == 0) { return; }
			alignas(32) std::int16_t i16Data[16];
			_mm256_store_si256(reinterpret_cast<__m256i*>(i16Data), m256iData);
			m256iData = _mm256_setr_epi16(i16Data[0] / i16OperData, i16Data[1] / i16OperData, i16Data[2] / i16OperData,
				i16Data[3] / i16OperData, i16Data[4] / i16OperData, i16Data[5] / i16OperData, i16Data[6] / i16OperData,
				i16Data[7] / i16OperData, i16Data[8] / i16OperData, i16Data[9] / i16OperData, i16Data[10] / i16OperData,
				i16Data[11] / i16OperData, i16Data[12] / i16OperData, i16Data[13] / i16OperData, i16Data[14] / i16OperData,
				i16Data[15] / i16OperData);
			break;
		}
		case OPER_CLAMP_MIN:
			m256iData = _mm256_max_epi16(m256iData, m256iOper);
			break;
		case OPER_CLAMP_MAX:
			m256iData = _mm256_min_epi16(m256iData, m256iOper);
			break;
		case OPER_SWAP:
			m256iData = ByteSwapVec<std::int16_t>(m256iData);
			break;
		case OPER_OR:
			m256iData = _mm256_or_si256(m256iData, m256iOper);
			break;
		case OPER_XOR:
			m256iData = _mm256_xor_si256(m256iData, m256iOper);
			break;
		case OPER_AND:
			m256iData = _mm256_and_si256(m256iData, m256iOper);
			break;
		case OPER_NOT:
			m256iData = _mm256_xor_si256(m256iData, _mm256_set1_epi8(-1));
			break;
		case OPER_SHL:
			if (i16OperData < 1) { return; }
			m256iData = _mm256_slli_epi16(m256iData, i16OperData);
			break;
		case OPER_SHR:
			if (i16OperData < 1) { return; }
			m256iData = _mm256_srai_epi16(m256iData, i16OperData); //Arithmetic shift.
			break;
		case OPER_ROTL: {
			const int iBitsShift = static_cast<int>(static_cast<std::uint16_t>(i16OperData) & 15U);
			if (iBitsShift == 0) { return; }
			m256iData = _mm256_or_si256(_mm256_slli_epi16(m256iData, iBitsShift), _mm256_srli_epi16(m256iData, 16 - iBitsShift));
			break;
		}
		case OPER_ROTR: {
			const int iBitsShift = static_cast<int>(static_cast<std::uint16_t>(i16OperData) & 15U);
			if (iBitsShift == 0) { return; }
			m256iData = _mm256_or_si256(_mm256_srli_epi16(m256iData, iBitsShift), _mm256_slli_epi16(m256iData, 16 - iBitsShift));
			break;
		}
		case OPER_BITREV: {
			const auto m256iLUT = _mm256_setr_epi8(0x0, 0x8, 0x4, 0xC, 0x2, 0xA, 0x6, 0xE, 0x1, 0x9, 0x5, 0xD, 0x3, 0xB, 0x7, 0xF,
				0x0, 0x8, 0x4, 0xC, 0x2, 0xA, 0x6, 0xE, 0x1, 0x9, 0x5, 0xD, 0x3, 0xB, 0x7, 0xF);
			const auto m256iMask = _mm256_set1_epi8(0x0F);
			const auto m256iLoNib = _mm256_and_si256(m256iData, m256iMask);
			const auto m256iHiNib = _mm256_and_si256(_mm256_srli_epi16(m256iData, 4), m256iMask);
			//Reverse bits within each byte.
			m256iData = _mm256_or_si256(_mm256_slli_epi16(_mm256_shuffle_epi8(m256iLUT, m256iLoNib), 4),
				_mm256_shuffle_epi8(m256iLUT, m256iHiNib));
			//Reverse byte order within each 16-bit lane.
			m256iData = ByteSwapVec<std::int16_t>(m256iData);
			break;
		}
		default:
			ut::DBG_REPORT(L"Unsupported int16_t operation.");
			return;
		}

		if (hm.fBigEndian) { //Swap bytes back.
			m256iData = ByteSwapVec<std::int16_t>(m256iData);
		}

		_mm256_storeu_si256(reinterpret_cast<__m256i*>(pData), m256iData);
	}

	void OperVec256_u16(std::byte* pData, const HEXMODIFY& hm) {
		auto m256iData = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(pData));
		if (hm.fBigEndian) {
			m256iData = ByteSwapVec<std::uint16_t>(m256iData);
		}

		const auto u16OperData = ut::LoadOperData<std::uint16_t>(hm);
		const auto m256iOper = _mm256_set1_epi16(static_cast<short>(u16OperData));

		using enum EHexOperMode;
		switch (hm.eOperMode) {
		case OPER_ASSIGN: //Implemented as MODIFY_REPEAT.
			return;
		case OPER_ADD:
			m256iData = _mm256_add_epi16(m256iData, m256iOper);
			break;
		case OPER_SUB:
			m256iData = _mm256_sub_epi16(m256iData, m256iOper);
			break;
		case OPER_MUL:
			m256iData = _mm256_mullo_epi16(m256iData, m256iOper);
			break;
		case OPER_DIV: {
			if (u16OperData == 0) { return; }
			alignas(32) std::uint16_t u16Data[16];
			_mm256_store_si256(reinterpret_cast<__m256i*>(u16Data), m256iData);
			m256iData = _mm256_setr_epi16(u16Data[0] / u16OperData, u16Data[1] / u16OperData, u16Data[2] / u16OperData,
				u16Data[3] / u16OperData, u16Data[4] / u16OperData, u16Data[5] / u16OperData, u16Data[6] / u16OperData,
				u16Data[7] / u16OperData, u16Data[8] / u16OperData, u16Data[9] / u16OperData, u16Data[10] / u16OperData,
				u16Data[11] / u16OperData, u16Data[12] / u16OperData, u16Data[13] / u16OperData, u16Data[14] / u16OperData,
				u16Data[15] / u16OperData);
			break;
		}
		case OPER_CLAMP_MIN:
			m256iData = _mm256_max_epu16(m256iData, m256iOper);
			break;
		case OPER_CLAMP_MAX:
			m256iData = _mm256_min_epu16(m256iData, m256iOper);
			break;
		case OPER_SWAP:
			m256iData = ByteSwapVec<std::uint16_t>(m256iData);
			break;
		case OPER_OR:
			m256iData = _mm256_or_si256(m256iData, m256iOper);
			break;
		case OPER_XOR:
			m256iData = _mm256_xor_si256(m256iData, m256iOper);
			break;
		case OPER_AND:
			m256iData = _mm256_and_si256(m256iData, m256iOper);
			break;
		case OPER_NOT:
			m256iData = _mm256_xor_si256(m256iData, _mm256_set1_epi8(-1));
			break;
		case OPER_SHL:
			if (u16OperData < 1) { return; }
			m256iData = _mm256_slli_epi16(m256iData, u16OperData);
			break;
		case OPER_SHR:
			if (u16OperData < 1) { return; }
			m256iData = _mm256_srli_epi16(m256iData, u16OperData); //Logical shift.
			break;
		case OPER_ROTL: {
			const int iBitsShift = static_cast<int>(u16OperData & 15U);
			if (iBitsShift == 0) { return; }
			m256iData = _mm256_or_si256(_mm256_slli_epi16(m256iData, iBitsShift), _mm256_srli_epi16(m256iData, 16 - iBitsShift));
			break;
		}
		case OPER_ROTR: {
			const int iBitsShift = static_cast<int>(u16OperData & 15U);
			if (iBitsShift == 0) { return; }
			m256iData = _mm256_or_si256(_mm256_srli_epi16(m256iData, iBitsShift), _mm256_slli_epi16(m256iData, 16 - iBitsShift));
			break;
		}
		case OPER_BITREV: {
			const auto m256iLUT = _mm256_setr_epi8(0x0, 0x8, 0x4, 0xC, 0x2, 0xA, 0x6, 0xE, 0x1, 0x9, 0x5, 0xD, 0x3, 0xB, 0x7, 0xF,
				0x0, 0x8, 0x4, 0xC, 0x2, 0xA, 0x6, 0xE, 0x1, 0x9, 0x5, 0xD, 0x3, 0xB, 0x7, 0xF);
			const auto m256iMask = _mm256_set1_epi8(0x0F);
			const auto m256iLoNib = _mm256_and_si256(m256iData, m256iMask);
			const auto m256iHiNib = _mm256_and_si256(_mm256_srli_epi16(m256iData, 4), m256iMask);
			//Reverse bits within each byte.
			m256iData = _mm256_or_si256(_mm256_slli_epi16(_mm256_shuffle_epi8(m256iLUT, m256iLoNib), 4),
				_mm256_shuffle_epi8(m256iLUT, m256iHiNib));
			//Reverse byte order within each 16-bit lane.
			m256iData = ByteSwapVec<std::uint16_t>(m256iData);
			break;
		}
		default:
			ut::DBG_REPORT(L"Unsupported uint16_t operation.");
			return;
		}

		if (hm.fBigEndian) { //Swap bytes back.
			m256iData = ByteSwapVec<std::uint16_t>(m256iData);
		}

		_mm256_storeu_si256(reinterpret_cast<__m256i*>(pData), m256iData);
	}

	void OperVec256_i32(std::byte* pData, const HEXMODIFY& hm) {
		auto m256iData = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(pData));
		if (hm.fBigEndian) {
			m256iData = ByteSwapVec<std::int32_t>(m256iData);
		}

		const auto i32OperData = ut::LoadOperData<std::int32_t>(hm);
		const auto m256iOper = _mm256_set1_epi32(i32OperData);

		using enum EHexOperMode;
		switch (hm.eOperMode) {
		case OPER_ASSIGN: //Implemented as MODIFY_REPEAT.
			return;
		case OPER_ADD:
			m256iData = _mm256_add_epi32(m256iData, m256iOper);
			break;
		case OPER_SUB:
			m256iData = _mm256_sub_epi32(m256iData, m256iOper);
			break;
		case OPER_MUL:
			m256iData = _mm256_mullo_epi32(m256iData, m256iOper);
			break;
		case OPER_DIV: {
			if (i32OperData == 0) { return; }
			alignas(32) std::int32_t i32Data[8];
			_mm256_store_si256(reinterpret_cast<__m256i*>(i32Data), m256iData);
			m256iData = _mm256_setr_epi32(i32Data[0] / i32OperData, i32Data[1] / i32OperData, i32Data[2] / i32OperData,
				i32Data[3] / i32OperData, i32Data[4] / i32OperData, i32Data[5] / i32OperData, i32Data[6] / i32OperData,
				i32Data[7] / i32OperData);
			break;
		}
		case OPER_CLAMP_MIN:
			m256iData = _mm256_max_epi32(m256iData, m256iOper);
			break;
		case OPER_CLAMP_MAX:
			m256iData = _mm256_min_epi32(m256iData, m256iOper);
			break;
		case OPER_SWAP:
			m256iData = ByteSwapVec<std::int32_t>(m256iData);
			break;
		case OPER_OR:
			m256iData = _mm256_or_si256(m256iData, m256iOper);
			break;
		case OPER_XOR:
			m256iData = _mm256_xor_si256(m256iData, m256iOper);
			break;
		case OPER_AND:
			m256iData = _mm256_and_si256(m256iData, m256iOper);
			break;
		case OPER_NOT:
			m256iData = _mm256_xor_si256(m256iData, _mm256_set1_epi8(-1));
			break;
		case OPER_SHL:
			if (i32OperData < 1) { return; }
			m256iData = _mm256_slli_epi32(m256iData, i32OperData);
			break;
		case OPER_SHR:
			if (i32OperData < 1) { return; }
			m256iData = _mm256_srai_epi32(m256iData, i32OperData); //Arithmetic shift.
			break;
		case OPER_ROTL: {
			const int iBitsShift = static_cast<int>(static_cast<std::uint32_t>(i32OperData) & 31U);
			if (iBitsShift == 0) { return; }
			m256iData = _mm256_or_si256(_mm256_slli_epi32(m256iData, iBitsShift), _mm256_srli_epi32(m256iData, 32 - iBitsShift));
			break;
		}
		case OPER_ROTR: {
			const int iBitsShift = static_cast<int>(static_cast<std::uint32_t>(i32OperData) & 31U);
			if (iBitsShift == 0) { return; }
			m256iData = _mm256_or_si256(_mm256_srli_epi32(m256iData, iBitsShift), _mm256_slli_epi32(m256iData, 32 - iBitsShift));
			break;
		}
		case OPER_BITREV: {
			const auto m256iLUT = _mm256_setr_epi8(0x0, 0x8, 0x4, 0xC, 0x2, 0xA, 0x6, 0xE, 0x1, 0x9, 0x5, 0xD, 0x3, 0xB, 0x7, 0xF,
				0x0, 0x8, 0x4, 0xC, 0x2, 0xA, 0x6, 0xE, 0x1, 0x9, 0x5, 0xD, 0x3, 0xB, 0x7, 0xF);
			const auto m256iMask = _mm256_set1_epi8(0x0F);
			const auto m256iLoNib = _mm256_and_si256(m256iData, m256iMask);
			const auto m256iHiNib = _mm256_and_si256(_mm256_srli_epi16(m256iData, 4), m256iMask);
			//Reverse bits within each byte.
			m256iData = _mm256_or_si256(_mm256_slli_epi16(_mm256_shuffle_epi8(m256iLUT, m256iLoNib), 4),
				_mm256_shuffle_epi8(m256iLUT, m256iHiNib));
			//Reverse byte order within each 32-bit lane.
			m256iData = ByteSwapVec<std::int32_t>(m256iData);
			break;
		}
		default:
			ut::DBG_REPORT(L"Unsupported int32_t operation.");
			return;
		}

		if (hm.fBigEndian) { //Swap bytes back.
			m256iData = ByteSwapVec<std::int32_t>(m256iData);
		}

		_mm256_storeu_si256(reinterpret_cast<__m256i*>(pData), m256iData);
	}

	void OperVec256_u32(std::byte* pData, const HEXMODIFY& hm) {
		auto m256iData = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(pData));
		if (hm.fBigEndian) {
			m256iData = ByteSwapVec<std::uint32_t>(m256iData);
		}

		const auto u32OperData = ut::LoadOperData<std::uint32_t>(hm);
		const auto m256iOper = _mm256_set1_epi32(static_cast<int>(u32OperData));

		using enum EHexOperMode;
		switch (hm.eOperMode) {
		case OPER_ASSIGN: //Implemented as MODIFY_REPEAT.
			return;
		case OPER_ADD:
			m256iData = _mm256_add_epi32(m256iData, m256iOper);
			break;
		case OPER_SUB:
			m256iData = _mm256_sub_epi32(m256iData, m256iOper);
			break;
		case OPER_MUL:
			m256iData = _mm256_mullo_epi32(m256iData, m256iOper);
			break;
		case OPER_DIV: {
			if (u32OperData == 0) { return; }
			alignas(32) std::uint32_t u32Data[8];
			_mm256_store_si256(reinterpret_cast<__m256i*>(u32Data), m256iData);
			m256iData = _mm256_setr_epi32(static_cast<int>(u32Data[0] / u32OperData), static_cast<int>(u32Data[1] / u32OperData),
				static_cast<int>(u32Data[2] / u32OperData), static_cast<int>(u32Data[3] / u32OperData),
				static_cast<int>(u32Data[4] / u32OperData), static_cast<int>(u32Data[5] / u32OperData),
				static_cast<int>(u32Data[6] / u32OperData), static_cast<int>(u32Data[7] / u32OperData));
			break;
		}
		case OPER_CLAMP_MIN:
			m256iData = _mm256_max_epu32(m256iData, m256iOper);
			break;
		case OPER_CLAMP_MAX:
			m256iData = _mm256_min_epu32(m256iData, m256iOper);
			break;
		case OPER_SWAP:
			m256iData = ByteSwapVec<std::uint32_t>(m256iData);
			break;
		case OPER_OR:
			m256iData = _mm256_or_si256(m256iData, m256iOper);
			break;
		case OPER_XOR:
			m256iData = _mm256_xor_si256(m256iData, m256iOper);
			break;
		case OPER_AND:
			m256iData = _mm256_and_si256(m256iData, m256iOper);
			break;
		case OPER_NOT:
			m256iData = _mm256_xor_si256(m256iData, _mm256_set1_epi8(-1));
			break;
		case OPER_SHL:
			if (u32OperData < 1) { return; }
			m256iData = _mm256_slli_epi32(m256iData, static_cast<int>(u32OperData));
			break;
		case OPER_SHR:
			if (u32OperData < 1) { return; }
			m256iData = _mm256_srli_epi32(m256iData, static_cast<int>(u32OperData)); //Logical shift.
			break;
		case OPER_ROTL: {
			const int iBitsShift = static_cast<int>(u32OperData & 31U);
			if (iBitsShift == 0) { return; }
			m256iData = _mm256_or_si256(_mm256_slli_epi32(m256iData, iBitsShift), _mm256_srli_epi32(m256iData, 32 - iBitsShift));
			break;
		}
		case OPER_ROTR: {
			const int iBitsShift = static_cast<int>(u32OperData & 31U);
			if (iBitsShift == 0) { return; }
			m256iData = _mm256_or_si256(_mm256_srli_epi32(m256iData, iBitsShift), _mm256_slli_epi32(m256iData, 32 - iBitsShift));
			break;
		}
		case OPER_BITREV: {
			const auto m256iLUT = _mm256_setr_epi8(0x0, 0x8, 0x4, 0xC, 0x2, 0xA, 0x6, 0xE, 0x1, 0x9, 0x5, 0xD, 0x3, 0xB, 0x7, 0xF,
				0x0, 0x8, 0x4, 0xC, 0x2, 0xA, 0x6, 0xE, 0x1, 0x9, 0x5, 0xD, 0x3, 0xB, 0x7, 0xF);
			const auto m256iMask = _mm256_set1_epi8(0x0F);
			const auto m256iLoNib = _mm256_and_si256(m256iData, m256iMask);
			const auto m256iHiNib = _mm256_and_si256(_mm256_srli_epi16(m256iData, 4), m256iMask);
			//Reverse bits within each byte.
			m256iData = _mm256_or_si256(_mm256_slli_epi16(_mm256_shuffle_epi8(m256iLUT, m256iLoNib), 4),
				_mm256_shuffle_epi8(m256iLUT, m256iHiNib));
			//Reverse byte order within each 32-bit lane.
			m256iData = ByteSwapVec<std::uint32_t>(m256iData);
			break;
		}
		default:
			ut::DBG_REPORT(L"Unsupported uint32_t operation.");
			return;
		}

		if (hm.fBigEndian) { //Swap bytes back.
			m256iData = ByteSwapVec<std::uint32_t>(m256iData);
		}

		_mm256_storeu_si256(reinterpret_cast<__m256i*>(pData), m256iData);
	}

	void OperVec256_i64(std::byte* pData, const HEXMODIFY& hm) {
		auto m256iData = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(pData));
		if (hm.fBigEndian) {
			m256iData = ByteSwapVec<std::int64_t>(m256iData);
		}

		const auto i64OperData = ut::LoadOperData<std::int64_t>(hm);
		const auto m256iOper = _mm256_set1_epi64x(i64OperData);

		using enum EHexOperMode;
		switch (hm.eOperMode) {
		case OPER_ASSIGN: //Implemented as MODIFY_REPEAT.
			return;
		case OPER_ADD:
			m256iData = _mm256_add_epi64(m256iData, m256iOper);
			break;
		case OPER_SUB:
			m256iData = _mm256_sub_epi64(m256iData, m256iOper);
			break;
		case OPER_MUL: {
			//Emulate _mm256_mullo_epi64: (a_lo * b_lo) + (((a_hi * b_lo) + (a_lo * b_hi)) << 32).
			const auto m256iDataHi = _mm256_srli_epi64(m256iData, 32);
			const auto m256iOperHi = _mm256_srli_epi64(m256iOper, 32);
			const auto m256iProdLo = _mm256_mul_epu32(m256iData, m256iOper);
			const auto m256iCross1 = _mm256_mullo_epi32(m256iDataHi, m256iOper);
			const auto m256iCross2 = _mm256_mullo_epi32(m256iData, m256iOperHi);
			const auto m256iCross = _mm256_slli_epi64(_mm256_add_epi32(m256iCross1, m256iCross2), 32);
			m256iData = _mm256_add_epi64(m256iProdLo, m256iCross);
			break;
		}
		case OPER_DIV: {
			if (i64OperData == 0) { return; }
			alignas(32) std::int64_t i64Data[4];
			_mm256_store_si256(reinterpret_cast<__m256i*>(i64Data), m256iData);
			m256iData = _mm256_setr_epi64x(i64Data[0] / i64OperData, i64Data[1] / i64OperData,
				i64Data[2] / i64OperData, i64Data[3] / i64OperData);
			break;
		}
		case OPER_CLAMP_MIN: {
			const auto m256iMask = _mm256_cmpgt_epi64(m256iData, m256iOper);
			m256iData = _mm256_blendv_epi8(m256iOper, m256iData, m256iMask);
			break;
		}
		case OPER_CLAMP_MAX: {
			const auto m256iMask = _mm256_cmpgt_epi64(m256iOper, m256iData);
			m256iData = _mm256_blendv_epi8(m256iOper, m256iData, m256iMask);
			break;
		}
		case OPER_SWAP:
			m256iData = ByteSwapVec<std::int64_t>(m256iData);
			break;
		case OPER_OR:
			m256iData = _mm256_or_si256(m256iData, m256iOper);
			break;
		case OPER_XOR:
			m256iData = _mm256_xor_si256(m256iData, m256iOper);
			break;
		case OPER_AND:
			m256iData = _mm256_and_si256(m256iData, m256iOper);
			break;
		case OPER_NOT:
			m256iData = _mm256_xor_si256(m256iData, _mm256_set1_epi8(-1));
			break;
		case OPER_SHL:
			if (i64OperData < 1) { return; }
			m256iData = _mm256_slli_epi64(m256iData, static_cast<int>(i64OperData));
			break;
		case OPER_SHR: {
			if (i64OperData < 1) { return; }
			const int iBitsShift = (i64OperData >= 64) ? 63 : static_cast<int>(i64OperData);
			const auto m256iSign = _mm256_cmpgt_epi64(_mm256_setzero_si256(), m256iData);
			const auto m256iLogical = _mm256_srli_epi64(m256iData, iBitsShift);
			const auto m256iSignFill = _mm256_slli_epi64(m256iSign, 64 - iBitsShift);
			m256iData = _mm256_or_si256(m256iLogical, m256iSignFill);
			break;
		}
		case OPER_ROTL: {
			const int iBitsShift = static_cast<int>(static_cast<std::uint64_t>(i64OperData) & 63ULL);
			if (iBitsShift == 0) { return; }
			m256iData = _mm256_or_si256(_mm256_slli_epi64(m256iData, iBitsShift), _mm256_srli_epi64(m256iData, 64 - iBitsShift));
			break;
		}
		case OPER_ROTR: {
			const int iBitsShift = static_cast<int>(static_cast<std::uint64_t>(i64OperData) & 63ULL);
			if (iBitsShift == 0) { return; }
			m256iData = _mm256_or_si256(_mm256_srli_epi64(m256iData, iBitsShift), _mm256_slli_epi64(m256iData, 64 - iBitsShift));
			break;
		}
		case OPER_BITREV: {
			const auto m256iLUT = _mm256_setr_epi8(0x0, 0x8, 0x4, 0xC, 0x2, 0xA, 0x6, 0xE, 0x1, 0x9, 0x5, 0xD, 0x3, 0xB, 0x7, 0xF,
				0x0, 0x8, 0x4, 0xC, 0x2, 0xA, 0x6, 0xE, 0x1, 0x9, 0x5, 0xD, 0x3, 0xB, 0x7, 0xF);
			const auto m256iMask = _mm256_set1_epi8(0x0F);
			const auto m256iLoNib = _mm256_and_si256(m256iData, m256iMask);
			const auto m256iHiNib = _mm256_and_si256(_mm256_srli_epi16(m256iData, 4), m256iMask);
			//Reverse bits within each byte.
			m256iData = _mm256_or_si256(_mm256_slli_epi16(_mm256_shuffle_epi8(m256iLUT, m256iLoNib), 4),
				_mm256_shuffle_epi8(m256iLUT, m256iHiNib));
			//Reverse byte order within each 64-bit lane.
			m256iData = ByteSwapVec<std::int64_t>(m256iData);
			break;
		}
		default:
			ut::DBG_REPORT(L"Unsupported int64_t operation.");
			return;
		}

		if (hm.fBigEndian) { //Swap bytes back.
			m256iData = ByteSwapVec<std::int64_t>(m256iData);
		}

		_mm256_storeu_si256(reinterpret_cast<__m256i*>(pData), m256iData);
	}

	void OperVec256_u64(std::byte* pData, const HEXMODIFY& hm) {
		auto m256iData = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(pData));
		if (hm.fBigEndian) {
			m256iData = ByteSwapVec<std::uint64_t>(m256iData);
		}

		const auto u64OperData = ut::LoadOperData<std::uint64_t>(hm);
		const auto m256iOper = _mm256_set1_epi64x(static_cast<long long>(u64OperData));

		using enum EHexOperMode;
		switch (hm.eOperMode) {
		case OPER_ASSIGN: //Implemented as MODIFY_REPEAT.
			return;
		case OPER_ADD:
			m256iData = _mm256_add_epi64(m256iData, m256iOper);
			break;
		case OPER_SUB:
			m256iData = _mm256_sub_epi64(m256iData, m256iOper);
			break;
		case OPER_MUL: {
			//Emulate _mm256_mullo_epi64: (a_lo * b_lo) + (((a_hi * b_lo) + (a_lo * b_hi)) << 32).
			const auto m256iDataHi = _mm256_srli_epi64(m256iData, 32);
			const auto m256iOperHi = _mm256_srli_epi64(m256iOper, 32);
			const auto m256iProdLo = _mm256_mul_epu32(m256iData, m256iOper);
			const auto m256iCross1 = _mm256_mullo_epi32(m256iDataHi, m256iOper);
			const auto m256iCross2 = _mm256_mullo_epi32(m256iData, m256iOperHi);
			const auto m256iCross = _mm256_slli_epi64(_mm256_add_epi32(m256iCross1, m256iCross2), 32);
			m256iData = _mm256_add_epi64(m256iProdLo, m256iCross);
			break;
		}
		case OPER_DIV: {
			if (u64OperData == 0) { return; }
			alignas(32) std::uint64_t u64Data[4];
			_mm256_store_si256(reinterpret_cast<__m256i*>(u64Data), m256iData);
			m256iData = _mm256_setr_epi64x(static_cast<long long>(u64Data[0] / u64OperData), static_cast<long long>(u64Data[1] / u64OperData),
				static_cast<long long>(u64Data[2] / u64OperData), static_cast<long long>(u64Data[3] / u64OperData));
			break;
		}
		case OPER_CLAMP_MIN: {
			const auto m256iSignBit = _mm256_set1_epi64x(static_cast<long long>(0x8000000000000000ULL));
			const auto m256iDataFlip = _mm256_xor_si256(m256iData, m256iSignBit);
			const auto m256iOperFlip = _mm256_xor_si256(m256iOper, m256iSignBit);
			const auto m256iMask = _mm256_cmpgt_epi64(m256iDataFlip, m256iOperFlip);
			m256iData = _mm256_blendv_epi8(m256iOper, m256iData, m256iMask);
			break;
		}
		case OPER_CLAMP_MAX: {
			const auto m256iSignBit = _mm256_set1_epi64x(static_cast<long long>(0x8000000000000000ULL));
			const auto m256iDataFlip = _mm256_xor_si256(m256iData, m256iSignBit);
			const auto m256iOperFlip = _mm256_xor_si256(m256iOper, m256iSignBit);
			const auto m256iMask = _mm256_cmpgt_epi64(m256iOperFlip, m256iDataFlip);
			m256iData = _mm256_blendv_epi8(m256iOper, m256iData, m256iMask);
			break;
		}
		case OPER_SWAP:
			m256iData = ByteSwapVec<std::uint64_t>(m256iData);
			break;
		case OPER_OR:
			m256iData = _mm256_or_si256(m256iData, m256iOper);
			break;
		case OPER_XOR:
			m256iData = _mm256_xor_si256(m256iData, m256iOper);
			break;
		case OPER_AND:
			m256iData = _mm256_and_si256(m256iData, m256iOper);
			break;
		case OPER_NOT:
			m256iData = _mm256_xor_si256(m256iData, _mm256_set1_epi8(-1));
			break;
		case OPER_SHL:
			if (u64OperData < 1) { return; }
			m256iData = _mm256_slli_epi64(m256iData, static_cast<int>(u64OperData));
			break;
		case OPER_SHR:
			if (u64OperData < 1) { return; }
			m256iData = _mm256_srli_epi64(m256iData, static_cast<int>(u64OperData)); //Logical shift.
			break;
		case OPER_ROTL: {
			const int iBitsShift = static_cast<int>(u64OperData & 63ULL);
			if (iBitsShift == 0) { return; }
			m256iData = _mm256_or_si256(_mm256_slli_epi64(m256iData, iBitsShift), _mm256_srli_epi64(m256iData, 64 - iBitsShift));
			break;
		}
		case OPER_ROTR: {
			const int iBitsShift = static_cast<int>(u64OperData & 63ULL);
			if (iBitsShift == 0) { return; }
			m256iData = _mm256_or_si256(_mm256_srli_epi64(m256iData, iBitsShift), _mm256_slli_epi64(m256iData, 64 - iBitsShift));
			break;
		}
		case OPER_BITREV: {
			const auto m256iLUT = _mm256_setr_epi8(0x0, 0x8, 0x4, 0xC, 0x2, 0xA, 0x6, 0xE, 0x1, 0x9, 0x5, 0xD, 0x3, 0xB, 0x7, 0xF,
				0x0, 0x8, 0x4, 0xC, 0x2, 0xA, 0x6, 0xE, 0x1, 0x9, 0x5, 0xD, 0x3, 0xB, 0x7, 0xF);
			const auto m256iMask = _mm256_set1_epi8(0x0F);
			const auto m256iLoNib = _mm256_and_si256(m256iData, m256iMask);
			const auto m256iHiNib = _mm256_and_si256(_mm256_srli_epi16(m256iData, 4), m256iMask);
			//Reverse bits within each byte.
			m256iData = _mm256_or_si256(_mm256_slli_epi16(_mm256_shuffle_epi8(m256iLUT, m256iLoNib), 4),
				_mm256_shuffle_epi8(m256iLUT, m256iHiNib));
			//Reverse byte order within each 64-bit lane.
			m256iData = ByteSwapVec<std::uint64_t>(m256iData);
			break;
		}
		default:
			ut::DBG_REPORT(L"Unsupported uint64_t operation.");
			return;
		}

		if (hm.fBigEndian) { //Swap bytes back.
			m256iData = ByteSwapVec<std::uint64_t>(m256iData);
		}

		_mm256_storeu_si256(reinterpret_cast<__m256i*>(pData), m256iData);
	}

	void OperVec256_f(std::byte* pData, const HEXMODIFY& hm) {
		//Loading with integrals to avoid strict aliasing and alignment UB for floats.
		//Then casting to floats with _mm256_castsi256_ps, which is a no-op.
		auto m256iData = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(pData));
		if (hm.fBigEndian) {
			m256iData = ByteSwapVec<std::uint32_t>(m256iData);
		}
		auto m256Data = _mm256_castsi256_ps(m256iData);

		const auto flOperData = ut::LoadOperData<float>(hm);
		if (!std::isfinite(flOperData)) { return; }

		const auto m256Oper = _mm256_set1_ps(flOperData);

		using enum EHexOperMode;
		switch (hm.eOperMode) {
		case OPER_ASSIGN: //Implemented as MODIFY_REPEAT.
			return;
		case OPER_ADD:
			m256Data = _mm256_add_ps(m256Data, m256Oper);
			break;
		case OPER_SUB:
			m256Data = _mm256_sub_ps(m256Data, m256Oper);
			break;
		case OPER_MUL:
			m256Data = _mm256_mul_ps(m256Data, m256Oper);
			break;
		case OPER_DIV:
			if (flOperData == 0.F) { return; }
			m256Data = _mm256_div_ps(m256Data, m256Oper);
			break;
		case OPER_CLAMP_MIN:
			m256Data = _mm256_max_ps(m256Data, m256Oper);
			break;
		case OPER_CLAMP_MAX:
			m256Data = _mm256_min_ps(m256Data, m256Oper);
			break;
		case OPER_SWAP:
			m256Data = ByteSwapVec(m256Data);
			break;
		default:
			ut::DBG_REPORT(L"Unsupported float operation.");
			return;
		}

		m256iData = _mm256_castps_si256(m256Data); //No-op.
		if (hm.fBigEndian) { //Swap bytes back.
			m256iData = ByteSwapVec<std::uint32_t>(m256iData);
		}

		_mm256_storeu_si256(reinterpret_cast<__m256i*>(pData), m256iData);
	}

	void OperVec256_d(std::byte* pData, const HEXMODIFY& hm) {
		//Loading with integrals to avoid strict aliasing and alignment UB for doubles.
		//Then casting to doubles with _mm256_castsi256_pd, which is a no-op.
		auto m256iData = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(pData));
		if (hm.fBigEndian) {
			m256iData = ByteSwapVec<std::uint64_t>(m256iData);
		}
		auto m256dData = _mm256_castsi256_pd(m256iData);

		const auto dblOperData = ut::LoadOperData<double>(hm);
		if (!std::isfinite(dblOperData)) { return; }

		const auto m256dOper = _mm256_set1_pd(dblOperData);

		using enum EHexOperMode;
		switch (hm.eOperMode) {
		case OPER_ASSIGN: //Implemented as MODIFY_REPEAT.
			return;
		case OPER_ADD:
			m256dData = _mm256_add_pd(m256dData, m256dOper);
			break;
		case OPER_SUB:
			m256dData = _mm256_sub_pd(m256dData, m256dOper);
			break;
		case OPER_MUL:
			m256dData = _mm256_mul_pd(m256dData, m256dOper);
			break;
		case OPER_DIV:
			if (dblOperData == 0.) { return; }
			m256dData = _mm256_div_pd(m256dData, m256dOper);
			break;
		case OPER_CLAMP_MIN:
			m256dData = _mm256_max_pd(m256dData, m256dOper);
			break;
		case OPER_CLAMP_MAX:
			m256dData = _mm256_min_pd(m256dData, m256dOper);
			break;
		case OPER_SWAP:
			m256dData = ByteSwapVec(m256dData);
			break;
		default:
			ut::DBG_REPORT(L"Unsupported double operation.");
			return;
		}

		m256iData = _mm256_castpd_si256(m256dData); //No-op.
		if (hm.fBigEndian) { //Swap bytes back.
			m256iData = ByteSwapVec<std::uint64_t>(m256iData);
		}

		_mm256_storeu_si256(reinterpret_cast<__m256i*>(pData), m256iData);
	}

	template<EVecType eVecType>
	void ModifyOperVec(std::byte* pData, const HEXMODIFY& hm, [[maybe_unused]] SpanCByte) {
		assert(pData != nullptr);
		using enum EHexDataType;

		if constexpr (eVecType == EVecType::VECTOR_128) {
			switch (hm.eDataType) {
			case DATA_INT8:   OperVec128_i8(pData, hm); break;
			case DATA_UINT8:  OperVec128_u8(pData, hm); break;
			case DATA_INT16:  OperVec128_i16(pData, hm); break;
			case DATA_UINT16: OperVec128_u16(pData, hm); break;
			case DATA_INT32:  OperVec128_i32(pData, hm); break;
			case DATA_UINT32: OperVec128_u32(pData, hm); break;
			case DATA_INT64:  OperVec128_i64(pData, hm); break;
			case DATA_UINT64: OperVec128_u64(pData, hm); break;
			case DATA_FLOAT:  OperVec128_f(pData, hm); break;
			case DATA_DOUBLE: OperVec128_d(pData, hm); break;
			default: break;
			}
		}
		else if constexpr (eVecType == EVecType::VECTOR_256) {
			switch (hm.eDataType) {
			case DATA_INT8:   OperVec256_i8(pData, hm); break;
			case DATA_UINT8:  OperVec256_u8(pData, hm); break;
			case DATA_INT16:  OperVec256_i16(pData, hm); break;
			case DATA_UINT16: OperVec256_u16(pData, hm); break;
			case DATA_INT32:  OperVec256_i32(pData, hm); break;
			case DATA_UINT32: OperVec256_u32(pData, hm); break;
			case DATA_INT64:  OperVec256_i64(pData, hm); break;
			case DATA_UINT64: OperVec256_u64(pData, hm); break;
			case DATA_FLOAT:  OperVec256_f(pData, hm); break;
			case DATA_DOUBLE: OperVec256_d(pData, hm); break;
			default: break;
			}
		}
	}
#elif defined(_M_ARM64) //^^^ _M_IX86 || _M_X64 / vvv _M_ARM64
	template<typename T>
	void OperScalarT(std::byte* pData, const HEXMODIFY& hm) {
		constexpr auto uChunksData = 16U / sizeof(T);
		const T tOperData = ut::LoadOperData<T>(hm);

		using enum EHexOperMode;
		if constexpr (std::is_floating_point_v<T>) {
			if (hm.eOperMode != OPER_SWAP && !std::isfinite(tOperData)) {
				return;
			}
		}

		for (auto i = 0U; i < uChunksData; ++i) {
			auto* const pElem = pData + (i * sizeof(T));
			auto tVal = ut::LoadUnaligned<T>(pElem);
			if constexpr (sizeof(T) > 1) {
				if (hm.fBigEndian) {
					tVal = ut::ByteSwap(tVal);
				}
			}

			if constexpr (std::is_integral_v<T>) { //Operations only for integral types.
				switch (hm.eOperMode) {
				case OPER_OR:
					tVal |= tOperData;
					break;
				case OPER_XOR:
					tVal ^= tOperData;
					break;
				case OPER_AND:
					tVal &= tOperData;
					break;
				case OPER_NOT:
					tVal = ~tVal;
					break;
				case OPER_SHL:
					if (tOperData < 1) { return; }
					tVal = (static_cast<std::make_unsigned_t<T>>(tOperData) >= sizeof(T) * 8)
						? T { 0 } : static_cast<T>(tVal << tOperData);
					break;
				case OPER_SHR:
					if (tOperData < 1) { return; }
					if constexpr (std::is_unsigned_v<T>) {
						tVal = (tOperData >= sizeof(T) * 8) ? T { 0 } : static_cast<T>(tVal >> tOperData);
					}
					else {
						const auto iShift = (std::min)(static_cast<std::make_unsigned_t<T>>(tOperData),
							static_cast<std::make_unsigned_t<T>>(sizeof(T) * 8 - 1));
						tVal = static_cast<T>(tVal >> iShift);
					}
					break;
				case OPER_ROTL:
					tVal = std::rotl(static_cast<std::make_unsigned_t<T>>(tVal), static_cast<int>(tOperData));
					break;
				case OPER_ROTR:
					tVal = std::rotr(static_cast<std::make_unsigned_t<T>>(tVal), static_cast<int>(tOperData));
					break;
				case OPER_BITREV:
					tVal = ut::BitReverse(tVal);
					break;
				default:
					break;
				}
			}

			switch (hm.eOperMode) { //Operations for integral and floating types.
			case OPER_ASSIGN: //Implemented as MODIFY_REPEAT.
				return;
			case OPER_ADD:
				tVal += tOperData;
				break;
			case OPER_SUB:
				tVal -= tOperData;
				break;
			case OPER_MUL:
				tVal *= tOperData;
				break;
			case OPER_DIV:
				if (tOperData == T { 0 }) { return; }
				tVal /= tOperData;
				break;
			case OPER_CLAMP_MIN:
				if constexpr (std::is_floating_point_v<T>) {
					tVal = std::fmax(tVal, tOperData);
				}
				else {
					tVal = (std::max)(tVal, tOperData);
				}
				break;
			case OPER_CLAMP_MAX:
				if constexpr (std::is_floating_point_v<T>) {
					tVal = std::fmin(tVal, tOperData);
				}
				else {
					tVal = (std::min)(tVal, tOperData);
				}
				break;
			case OPER_SWAP:
				if constexpr (sizeof(T) > 1) {
					tVal = ut::ByteSwap(tVal);
				}
				break;
			default:
				break;
			}

			if constexpr (sizeof(T) > 1) {
				if (hm.fBigEndian) { //Swap bytes back.
					tVal = ut::ByteSwap(tVal);
				}
			}

			std::memcpy(pElem, &tVal, sizeof(T));
		}
	}

	template<EVecType eVecType>
	void ModifyOperVec(std::byte* pData, const HEXMODIFY& hm, [[maybe_unused]] SpanCByte) {
		assert(pData != nullptr);
		using enum EHexDataType;

		switch (hm.eDataType) {
		case DATA_INT8:   OperScalarT<std::int8_t>(pData, hm); break;
		case DATA_UINT8:  OperScalarT<std::uint8_t>(pData, hm); break;
		case DATA_INT16:  OperScalarT<std::int16_t>(pData, hm); break;
		case DATA_UINT16: OperScalarT<std::uint16_t>(pData, hm); break;
		case DATA_INT32:  OperScalarT<std::int32_t>(pData, hm); break;
		case DATA_UINT32: OperScalarT<std::uint32_t>(pData, hm); break;
		case DATA_INT64:  OperScalarT<std::int64_t>(pData, hm); break;
		case DATA_UINT64: OperScalarT<std::uint64_t>(pData, hm); break;
		case DATA_FLOAT:  OperScalarT<float>(pData, hm); break;
		case DATA_DOUBLE: OperScalarT<double>(pData, hm); break;
		default: break;
		}
	}
#endif //^^^ _M_ARM64
}