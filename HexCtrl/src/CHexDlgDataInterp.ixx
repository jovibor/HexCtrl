/****************************************************************************************
* Copyright © 2018-present Jovibor https://github.com/jovibor/                          *
* Hex Control for Windows applications.                                                 *
* Official git repository: https://github.com/jovibor/HexCtrl/                          *
* This software is available under "The HexCtrl License", see the LICENSE file.         *
****************************************************************************************/
module;
#include <SDKDDKVer.h>
#include "../HexCtrl.h"
#include "res/HexCtrlRes.h"
#include <Windows.h>
#include <commctrl.h>
#include <uxtheme.h>
#include <algorithm>
#include <bit>
#include <concepts>
#include <format>
#include <limits>
export module HEXCTRL:CHexDlgDataInterp;

import :HexUtility;

namespace HEXCTRL::INTERNAL {
	class CHexDlgDataInterp final : LISTEX::IListExVirtual {
	public:
		void ClearData();
		void CreateDlg()const;
		void DestroyDlg();
		void DisableHighlight();
		[[nodiscard]] auto GetDlgItemHandle(EHexDlgItem eItem)const -> HWND;
		[[nodiscard]] auto GetHighlightSize()const -> std::uint32_t;
		[[nodiscard]] auto GetHWND()const -> HWND;
		void Initialize(IHexCtrl &HexCtrl, HINSTANCE hInstRes);
		[[nodiscard]] bool HasHighlight()const;
		[[nodiscard]] bool PreTranslateMsg(MSG* pMsg);
		[[nodiscard]] auto ProcessMsg(const MSG& msg) -> INT_PTR;
		void SetColorTheme(const HEXTHEMECOLORS* pTheme);
		void SetDlgProperties(std::uint64_t u64Flags);
		void ShowWindow(int iCmdShow);
		void UpdateData(); //Public method with window visibility check.
	private:
		struct LISTDATA; union UMSDOSDateTime; union UDTTM; enum class EName : std::uint8_t;
		[[nodiscard]] auto GetCurrFieldName()const -> EName;
		[[nodiscard]] auto GetCurrFieldSize()const -> std::uint8_t;
		[[nodiscard]] auto GetFieldSize(EName eName)const -> std::uint8_t;
		[[nodiscard]] auto GetHexCtrl()const -> IHexCtrl*;
		[[nodiscard]] auto GetListData(EName eName) -> LISTDATA*; //Non-const overload.
		[[nodiscard]] auto GetListData(EName eName)const -> const LISTDATA*; //Const overload.
		[[nodiscard]] auto GetListData(int iItem) -> LISTDATA*;
		[[nodiscard]] bool IsBigEndian()const;
		[[nodiscard]] bool IsNoEsc()const;
		[[nodiscard]] bool IsShowAsHex()const;
		void OnCancel();
		void OnCheckHex();
		void OnCheckBigEndian();
		auto OnListExGetColors(HWND hWnd, int iItem, int iSubItem) -> std::optional<LISTEX::LISTEXCOLOR> override;
		void RedrawHexCtrl()const;
		[[nodiscard]] bool SetDataBinary(std::wstring_view wsv)const;
		template<ut::TSize1248 T>
		[[nodiscard]] bool SetDataNUMBER(std::wstring_view wsv)const;
		template<typename T>
			requires (std::same_as<T, __time32_t> || std::same_as<T, __time64_t>)
		[[nodiscard]] bool SetDataTimeT(std::wstring_view wsv)const;
		[[nodiscard]] bool SetDataFILETIME(std::wstring_view wsv)const;
		[[nodiscard]] bool SetDataOLEDATETIME(std::wstring_view wsv)const;
		[[nodiscard]] bool SetDataJAVATIME(std::wstring_view wsv)const;
		[[nodiscard]] bool SetDataMSDOSTIME(std::wstring_view wsv)const;
		[[nodiscard]] bool SetDataMSDTTMTIME(std::wstring_view wsv)const;
		[[nodiscard]] bool SetDataSYSTEMTIME(std::wstring_view wsv)const;
		[[nodiscard]] bool SetDataGUID(std::wstring_view wsv)const;
		[[nodiscard]] bool SetDataGUIDTIME(std::wstring_view wsv)const;
		[[nodiscard]] bool SetDataASCII(std::wstring_view wsv)const;
		[[nodiscard]] bool SetDataUTF8(std::wstring_view wsv)const;
		[[nodiscard]] bool SetDataUTF16(std::wstring_view wsv)const;
		template <ut::TSize1248 T>
		void SetTData(T tData)const;
		void ShowListDataBinary(SpanCByte spn);
		template<ut::TSize1248 T>
		void ShowListDataNUMBER(EName eName, SpanCByte spn);
		template<typename T>
			requires (std::same_as<T, __time32_t> || std::same_as<T, __time64_t>)
		void ShowListDataTimeT(EName eName, SpanCByte spn);
		void ShowListDataFILETIME(SpanCByte spn);
		void ShowListDataOLEDATETIME(SpanCByte spn);
		void ShowListDataJAVATIME(SpanCByte spn);
		void ShowListDataMSDOSTIME(SpanCByte spn);
		void ShowListDataMSDTTMTIME(SpanCByte spn);
		void ShowListDataSYSTEMTIME(SpanCByte spn);
		void ShowListDataGUID(SpanCByte spn);
		void ShowListDataGUIDTIME(SpanCByte spn);
		void ShowListDataASCII(SpanCByte spn);
		void ShowListDataUTF8(SpanCByte spn);
		void ShowListDataUTF16(SpanCByte spn);
		void UpdateDateTimeFormat();
		void UpdateHighlightSize();
		void UpdateListData(); //Internal method without any window checks.
		auto WMActivate(const MSG& msg) -> INT_PTR;
		auto WMClose() -> INT_PTR;
		auto WMCommand(const MSG& msg) -> INT_PTR;
		auto WMDestroy() -> INT_PTR;
		auto WMDPIChanged(const MSG& msg) -> INT_PTR;
		auto WMGetDPIScaledSize(const MSG& msg) -> INT_PTR;
		auto WMInitDialog(const MSG& msg) -> INT_PTR;
		auto WMMouseActivate(const MSG& msg) -> INT_PTR;
		auto WMNotify(const MSG& msg) -> INT_PTR;
		void WMNotifyListEditBegin(NMHDR* pNMHDR);
		void WMNotifyListGetDispInfo(NMHDR* pNMHDR);
		void WMNotifyListItemChanged(NMHDR* pNMHDR);
		void WMNotifyListSetData(NMHDR* pNMHDR);
		[[nodiscard]] static bool IsSingleUnicodeCodePoint(std::wstring_view wsv)noexcept;
	private:
		HINSTANCE m_hInstRes { };
		GDIUT::CWnd m_Wnd;
		GDIUT::CWndBtn m_WndBtnHex; //Check-box "Hex numbers".
		GDIUT::CWndBtn m_WndBtnBE;  //Check-box "Big endian".
		GDIUT::CDynLayout m_DynLayout;
		GDIUT::CColorTheming m_ColorTheme;
		LISTEX::CListEx m_ListEx;
		std::vector<LISTDATA> m_vecData;
		IHexCtrl* m_pHexCtrl { };
		std::uint64_t m_u64Offset { };
		std::uint64_t m_u64Flags { }; //Data from SetDlgProperties.
		std::uint32_t m_u32HighlightSize { }; //Size of the data to highlight in the HexCtrl.
		std::uint32_t m_u32DateFormat { };    //Date format.
		wchar_t m_wchDateSepar { }; //Date separator.
		EName m_eCurrField { };     //Currently selected field in the list.
		bool m_fHighlight { false };
	};
}

using namespace HEXCTRL::INTERNAL;

//MS-DOS Date+Time structure (as used in FAT file system directory entry).
//https://msdn.microsoft.com/en-us/library/ms724274(v=vs.85).aspx
union CHexDlgDataInterp::UMSDOSDateTime {
	struct {
		WORD wTime;	//Time component.
		WORD wDate;	//Date component.
	} TimeDate;
	DWORD dwTimeDate;
};

//Microsoft UDTTM time (as used by Microsoft Compound Document format).
//https://docs.microsoft.com/en-us/openspecs/office_file_formats/ms-doc/164c0c2e-6031-439e-88ad-69d00b69f414
union CHexDlgDataInterp::UDTTM {
	struct {
		unsigned long minute : 6; //6+5+5+4+9+3=32.
		unsigned long hour : 5;
		unsigned long dayofmonth : 5;
		unsigned long month : 4;
		unsigned long year : 9;
		unsigned long weekday : 3;
	} components;
	unsigned long dwValue;
};

enum class CHexDlgDataInterp::EName : std::uint8_t { //Members order equals m_vecData initialization order.
	NAME_BINARY = 0, NAME_INT8, NAME_UINT8, NAME_INT16, NAME_UINT16,
	NAME_INT32, NAME_UINT32, NAME_INT64, NAME_UINT64,
	NAME_FLOAT, NAME_DOUBLE, NAME_TIME32T, NAME_TIME64T,
	NAME_FILETIME, NAME_OLEDATETIME, NAME_JAVATIME, NAME_MSDOSTIME,
	NAME_MSDTTMTIME, NAME_SYSTEMTIME, NAME_GUIDTIME, NAME_GUID, NAME_ASCII, NAME_UTF8, NAME_UTF16
};

struct CHexDlgDataInterp::LISTDATA {
	std::wstring wstrTypeName;
	std::wstring wstrValue;
	EName        eName { };
	std::uint8_t u8Size { };
	bool         fAllowEdit { true };
};


void CHexDlgDataInterp::ClearData() {
	if (!m_Wnd.IsWindow()) {
		return;
	}

	for (auto& field : m_vecData) {
		field.wstrValue.clear();
		field.fAllowEdit = false;
	}

	m_u32HighlightSize = 0;
	m_fHighlight = false;
	m_ListEx.RedrawWindow();
}

void CHexDlgDataInterp::CreateDlg()const {
	//m_Wnd is set in the WMInitDialog().
	if (const auto hWnd = ::CreateDialogParamW(m_hInstRes, MAKEINTRESOURCEW(IDD_HEXCTRL_DATAINTERP),
		m_pHexCtrl->GetHWND(), GDIUT::DlgProc<CHexDlgDataInterp>, reinterpret_cast<LPARAM>(this));
		hWnd == nullptr) {
		ut::DBG_REPORT(L"CreateDialogParamW failed.");
	}
}

void CHexDlgDataInterp::DestroyDlg() {
	if (m_Wnd.IsWindow()) {
		m_Wnd.DestroyWindow();
	}
}

void CHexDlgDataInterp::DisableHighlight() {
	if (HasHighlight()) {
		m_fHighlight = false;
		RedrawHexCtrl();
	}
}

auto CHexDlgDataInterp::GetDlgItemHandle(EHexDlgItem eItem)const->HWND {
	if (!m_Wnd.IsWindow()) {
		return { };
	}

	using enum EHexDlgItem;
	switch (eItem) {
	case DATAINTERP_CHK_HEX:
		return m_WndBtnHex;
	case DATAINTERP_CHK_BE:
		return m_WndBtnBE;
	default:
		return { };
	}
}

auto CHexDlgDataInterp::GetHighlightSize()const->std::uint32_t {
	return m_u32HighlightSize;
}

auto CHexDlgDataInterp::GetHWND()const->HWND {
	return m_Wnd;
}

void CHexDlgDataInterp::Initialize(IHexCtrl &HexCtrl, HINSTANCE hInstRes) {
	m_pHexCtrl = &HexCtrl;
	m_hInstRes = hInstRes;
}

bool CHexDlgDataInterp::HasHighlight()const {
	return m_fHighlight && m_u32HighlightSize > 0;
}

bool CHexDlgDataInterp::PreTranslateMsg(MSG* pMsg) {
	return !m_Wnd.IsNull() && m_Wnd.IsDlgMessage(pMsg);
}

auto CHexDlgDataInterp::ProcessMsg(const MSG& msg)->INT_PTR {
	if (INT_PTR lRes { }; m_ColorTheme.ProcessMsg(msg, lRes)) {
		return lRes;
	}

	switch (msg.message) {
	case WM_ACTIVATE: return WMActivate(msg);
	case WM_COMMAND: return WMCommand(msg);
	case WM_CLOSE: return WMClose();
	case WM_DESTROY: return WMDestroy();
	case WM_DPICHANGED: return WMDPIChanged(msg);
	case WM_GETDPISCALEDSIZE: return WMGetDPIScaledSize(msg);
	case WM_INITDIALOG: return WMInitDialog(msg);
	case WM_MOUSEACTIVATE: return WMMouseActivate(msg);
	case WM_NOTIFY: return WMNotify(msg);
	default:
		return 0;
	}
}

void CHexDlgDataInterp::SetColorTheme(const HEXTHEMECOLORS* pTheme) {
	m_ColorTheme.Apply(m_Wnd, pTheme);

	if (m_ListEx.IsCreated()) {
		m_ListEx.SetColors(GDIUT::CColorTheming::GetListExColors(pTheme));
		::SetWindowTheme(m_ListEx, pTheme != nullptr ? pTheme->pwszThemeExplorer : nullptr, nullptr);
	}
}

void CHexDlgDataInterp::SetDlgProperties(std::uint64_t u64Flags) {
	m_u64Flags = u64Flags;
}

void CHexDlgDataInterp::ShowWindow(int iCmdShow) {
	if (!m_Wnd.IsWindow()) {
		CreateDlg();
	}

	m_Wnd.ShowWindow(iCmdShow);
}

void CHexDlgDataInterp::UpdateData() {
	if (!m_Wnd.IsWindow() || !m_Wnd.IsWindowVisible()) {
		return;
	}

	UpdateListData();
}


//Private methods.

auto CHexDlgDataInterp::GetCurrFieldName()const->EName {
	return m_eCurrField;
}

auto CHexDlgDataInterp::GetCurrFieldSize()const->std::uint8_t {
	return GetFieldSize(GetCurrFieldName());
}

auto CHexDlgDataInterp::GetFieldSize(EName eName)const->std::uint8_t {
	return GetListData(eName)->u8Size;
}

auto CHexDlgDataInterp::GetHexCtrl()const->IHexCtrl* {
	return m_pHexCtrl;
}

auto CHexDlgDataInterp::GetListData(EName eName)->LISTDATA* {
	return &m_vecData[static_cast<std::uint8_t>(eName)];
}

auto CHexDlgDataInterp::GetListData(EName eName)const->const LISTDATA* {
	return &m_vecData[static_cast<std::uint8_t>(eName)];
}

auto CHexDlgDataInterp::GetListData(int iItem)->LISTDATA* {
	return GetListData(static_cast<EName>(iItem));
}

bool CHexDlgDataInterp::IsBigEndian()const {
	return m_WndBtnBE.IsChecked();
}

bool CHexDlgDataInterp::IsNoEsc()const {
	return (m_u64Flags & HEXCTRL_FLAG_DLG_NOESC) != 0;
}

bool CHexDlgDataInterp::IsShowAsHex()const {
	return m_WndBtnHex.IsChecked();
}

void CHexDlgDataInterp::OnCancel() {
	if (IsNoEsc()) //Not closing Dialog on Escape key.
		return;

	WMClose();
}

void CHexDlgDataInterp::OnCheckHex() {
	UpdateListData();
	RedrawHexCtrl();
}

void CHexDlgDataInterp::OnCheckBigEndian() {
	OnCheckHex(); //They are the same.
}

auto CHexDlgDataInterp::OnListExGetColors(HWND hWnd, int iItem, int iSubItem)->std::optional<LISTEX::LISTEXCOLOR> {
	if (iItem < 0 || iSubItem < 0 || hWnd != m_ListEx || iItem >= static_cast<int>(m_vecData.size())) {
		return std::nullopt;
	}

	const auto pField = GetListData(iItem);
	const auto pTheme = m_ColorTheme.GetTheme();

	if (pField->eName == EName::NAME_BINARY) {
		if (pTheme != nullptr) {
			return LISTEX::LISTEXCOLOR { .clrBk { pTheme->clrDIListSpecialBk }, .clrText { pTheme->clrDIListSpecialText } };
		}
		return LISTEX::LISTEXCOLOR { .clrBk { RGB(240, 255, 255) } };
	}

	if (!pField->fAllowEdit) {
		if (pTheme != nullptr) {
			return LISTEX::LISTEXCOLOR { .clrBk { pTheme->clrDIListDisabledBk }, .clrText { pTheme->clrDIListDisabledText } };
		}
		return LISTEX::LISTEXCOLOR { .clrBk { RGB(245, 245, 245) } };
	}

	return std::nullopt;
}

void CHexDlgDataInterp::RedrawHexCtrl()const {
	if (m_pHexCtrl != nullptr && m_pHexCtrl->IsCreated()) {
		m_pHexCtrl->Redraw();
	}
}

bool CHexDlgDataInterp::SetDataBinary(std::wstring_view wsv)const {
	const auto pListCurr = GetListData(GetCurrFieldName());
	const auto u32SizeBits = static_cast<std::uint32_t>(pListCurr->u8Size) * 8;
	std::wstring wstr { wsv };
	std::erase(wstr, L' ');
	if (wstr.size() != u32SizeBits || wstr.find_first_not_of(L"01") != std::wstring::npos)
		return false;

	using enum EName;
	switch (GetCurrFieldName()) {
	case NAME_INT8: case NAME_UINT8: case NAME_ASCII:
		SetTData(*stn::StrToUInt8(wstr, 2));
		return true;
	case NAME_INT16: case NAME_UINT16:
		SetTData(*stn::StrToUInt16(wstr, 2));
		return true;
	case NAME_INT32: case NAME_UINT32:
	case NAME_FLOAT: case NAME_TIME32T:
	case NAME_MSDOSTIME: case NAME_MSDTTMTIME:
		SetTData(*stn::StrToUInt32(wstr, 2));
		return true;
	case NAME_INT64: case NAME_UINT64:
	case NAME_DOUBLE: case NAME_TIME64T:
	case NAME_FILETIME:	case NAME_OLEDATETIME: case NAME_JAVATIME:
		SetTData(*stn::StrToUInt64(wstr, 2));
		return true;
	case NAME_UTF8: //UTF-8 is endianness agnostic.
		switch (pListCurr->u8Size) {
		case 1:
			SetTData(*stn::StrToUInt8(wstr, 2));
			return true;
		case 2:
			ut::SetIHexTData(*m_pHexCtrl, m_u64Offset, ut::ByteSwap(*stn::StrToUInt16(wstr, 2)));
			return true;
		case 3: {
			const auto u32 = *stn::StrToUInt32(wstr, 2); //Convert to UInt32, then take first 3 bytes.
			const std::byte arrBytes[3] { static_cast<std::byte>(u32 >> 16), static_cast<std::byte>(u32 >> 8),
				static_cast<std::byte>(u32) };
			ut::SetIHexTData(*m_pHexCtrl, m_u64Offset, arrBytes);
			return true;
		}
		case 4:
			ut::SetIHexTData(*m_pHexCtrl, m_u64Offset, ut::ByteSwap(*stn::StrToUInt32(wstr, 2)));
			return true;
		default:
			return false;
		}
	case NAME_UTF16:
		switch (pListCurr->u8Size) {
		case 2:
			SetTData(*stn::StrToUInt16(wstr, 2));
			return true;
		case 4: {
			const auto opt160 = stn::StrToUInt16(wstr.substr(0, 16), 2); //High surrogate.
			const auto opt161 = stn::StrToUInt16(wstr.substr(16), 2);    //Low surrogate.
			ut::SetIHexTData(*m_pHexCtrl, m_u64Offset, IsBigEndian() ? ut::ByteSwap(*opt160) : *opt160);
			ut::SetIHexTData(*m_pHexCtrl, m_u64Offset + sizeof(std::uint16_t), IsBigEndian() ? ut::ByteSwap(*opt161) : *opt161);
			return true;
		}
		default:
			return false;
		}
	default:
		return false;
	}
}

template<ut::TSize1248 T>
bool CHexDlgDataInterp::SetDataNUMBER(std::wstring_view wsv)const {
	if (IsShowAsHex()) {
		using UT = //Interpret type as unsigned of the same size.
			std::conditional_t<sizeof(T) == 1, std::uint8_t,
			std::conditional_t<sizeof(T) == 2, std::uint16_t,
			std::conditional_t<sizeof(T) == 4, std::uint32_t, std::uint64_t>>>;
		if (const auto opt = stn::StrToNum<UT>(wsv, 16); opt) {
			SetTData(*opt);
			return true;
		}
	}
	else {
		if (const auto opt = stn::StrToNum<T>(wsv); opt) {
			SetTData(*opt);
			return true;
		}
	}

	return false;
}

template<typename T> requires (std::same_as<T, __time32_t> || std::same_as<T, __time64_t>)
bool CHexDlgDataInterp::SetDataTimeT(std::wstring_view wsv)const {
	if (const auto optTime = ut::StringToTimeT<T>(wsv, m_u32DateFormat); optTime) {
		SetTData(*optTime);
		return true;
	}

	return false;
}

bool CHexDlgDataInterp::SetDataFILETIME(std::wstring_view wsv)const {
	const auto optFileTime = ut::StringToFileTime(wsv, m_u32DateFormat);
	if (!optFileTime)
		return false;

	const ULARGE_INTEGER uliTime { .LowPart { optFileTime->dwLowDateTime }, .HighPart { optFileTime->dwHighDateTime } };
	SetTData(uliTime.QuadPart);

	return true;
}

bool CHexDlgDataInterp::SetDataOLEDATETIME(std::wstring_view wsv)const {
	auto optSysTime = ut::StringToSystemTime(wsv, m_u32DateFormat);
	if (!optSysTime)
		return false;

	DOUBLE dbl;
	if (::SystemTimeToVariantTime(&*optSysTime, &dbl) == FALSE)
		return false;

	SetTData(dbl);

	return true;
}

bool CHexDlgDataInterp::SetDataJAVATIME(std::wstring_view wsv)const {
	const auto optFileTime = ut::StringToFileTime(wsv, m_u32DateFormat);
	if (!optFileTime)
		return false;

	const auto u64Ticks = std::bit_cast<std::uint64_t>(*optFileTime);
	if (u64Ticks > static_cast<std::uint64_t>((std::numeric_limits<std::int64_t>::max)())) {
		return false;
	}

	//Number of milliseconds after/before January 1, 1970, 00:00:00 UTC.
	const auto i64JavaTicks = static_cast<std::int64_t>(u64Ticks);
	const auto i64DiffMillis = (i64JavaTicks - ut::g_i64FileTime1970Ticks) / static_cast<std::int64_t>(ut::g_u32FTTicksPerMS);
	SetTData(i64DiffMillis);

	return true;
}

bool CHexDlgDataInterp::SetDataMSDOSTIME(std::wstring_view wsv)const {
	const auto optFileTime = ut::StringToFileTime(wsv, m_u32DateFormat);
	if (!optFileTime)
		return false;

	UMSDOSDateTime msdosDateTime;
	if (::FileTimeToDosDateTime(&*optFileTime, &msdosDateTime.TimeDate.wDate, &msdosDateTime.TimeDate.wTime) == FALSE)
		return false;

	SetTData(msdosDateTime.dwTimeDate);

	return true;
}

bool CHexDlgDataInterp::SetDataMSDTTMTIME(std::wstring_view wsv)const {
	const auto optSysTime = ut::StringToSystemTime(wsv, m_u32DateFormat);
	if (!optSysTime)
		return false;

	if (optSysTime->wYear < 1900 || optSysTime->wYear > 2411) //9-bit year field holds 0..511 (1900..2411).
		return false;

	//Microsoft UDTTM time (as used by Microsoft Compound Document format).
	const UDTTM dttm { .components { .minute { optSysTime->wMinute }, .hour { optSysTime->wHour },
		.dayofmonth { optSysTime->wDay }, .month { optSysTime->wMonth }, .year { optSysTime->wYear - 1900UL },
		.weekday { optSysTime->wDayOfWeek } } };
	SetTData(dttm.dwValue);

	return true;
}

bool CHexDlgDataInterp::SetDataSYSTEMTIME(std::wstring_view wsv)const {
	const auto optSysTime = ut::StringToSystemTime(wsv, m_u32DateFormat);
	if (!optSysTime)
		return false;

	auto st = *optSysTime;
	if (IsBigEndian()) {
		st = ut::ByteSwap(st);
	}
	ut::SetIHexTData(*m_pHexCtrl, m_u64Offset, st);

	return true;
}

bool CHexDlgDataInterp::SetDataGUID(std::wstring_view wsv)const {
	if (wsv.size() != 38) { //{XXXXXXXX-XXXX-XXXX-XXXX-XXXXXXXXXXXX}
		return false;
	}

	wchar_t szGuid[39] { };
	std::ranges::copy(wsv, szGuid);

	GUID guid;
	if (::IIDFromString(szGuid, &guid) != S_OK) {
		return false;
	}

	if (IsBigEndian()) {
		guid = ut::ByteSwap(guid);
	}
	ut::SetIHexTData(*m_pHexCtrl, m_u64Offset, guid);

	return true;
}

bool CHexDlgDataInterp::SetDataGUIDTIME(std::wstring_view wsv)const {
	//This time is within NAME_GUID structure, and it depends on it.
	//We can not just set a NAME_GUIDTIME for data range if it's not 
	//a valid NAME_GUID range, so checking first.

	auto dqword = ut::GetIHexTData<GUID>(*m_pHexCtrl, m_u64Offset);
	if (IsBigEndian()) { //Swap before any processing.
		dqword = ut::ByteSwap(dqword);
	}

	const unsigned short unGuidVersion = (dqword.Data3 & 0xF000UL) >> 12;
	if (unGuidVersion != 1)
		return false;

	//RFC4122: The timestamp is a 60-bit value. For UUID version 1, this is represented by Coordinated Universal Time (UTC)
	//as a count of 100-nanosecond intervals since 00:00:00.00, 15 October 1582 (the date of Gregorian reform to the Christian calendar).
	//Both FILETIME and GUID time are based upon 100ns intervals.
	//FILETIME is based upon 1 Jan 1601 whilst GUID time is from 1582. Add 6653 days to convert to GUID time.
	//NB: 6653 days from 15 Oct 1582 to 1 Jan 1601.
	const auto optFTime = ut::StringToFileTime(wsv, m_u32DateFormat);
	if (!optFTime)
		return false;

	const auto u64FileTime = std::bit_cast<std::uint64_t>(*optFTime);
	constexpr auto u64AddTicks = static_cast<std::uint64_t>(ut::g_u32FTTicksPerSec)
		* static_cast<std::uint64_t>(ut::g_u32SecondsPerHour) * static_cast<std::uint64_t>(ut::g_u32HoursPerDay)
		* static_cast<std::uint64_t>(ut::g_u32FileTime1582OffsetDays);
	constexpr auto u64MaxUUIDTime = 0x0FFFFFFFFFFFFFFFULL; //60-bit maximum timestamp.
	if (u64FileTime > u64MaxUUIDTime - u64AddTicks)
		return false;

	const auto u64GUIDTime = u64FileTime + u64AddTicks;

	//Encode version 1 GUID with time.
	dqword.Data1 = static_cast<unsigned long>(u64GUIDTime & 0xFFFFFFFFULL);
	dqword.Data2 = static_cast<unsigned short>((u64GUIDTime >> 32) & 0xFFFFULL);
	dqword.Data3 = static_cast<unsigned short>(((u64GUIDTime >> 48) & 0x0FFFULL) | 0x1000ULL); //Including Type 1 flag (0x1000).

	if (IsBigEndian()) { //After processing swap back.
		dqword = ut::ByteSwap(dqword);
	}
	ut::SetIHexTData(*m_pHexCtrl, m_u64Offset, dqword);

	return true;
}

bool CHexDlgDataInterp::SetDataASCII(std::wstring_view wsv)const {
	if (wsv.size() != 1) {
		return false;
	}

	const auto wch = wsv[0];
	if (wch < 0x20 || wch > 0x7E) { //Unprintable.
		return false;
	}

	SetTData(static_cast<unsigned char>(wch));

	return true;
}

bool CHexDlgDataInterp::SetDataUTF8(std::wstring_view wsv)const {
	const auto u8Size = GetFieldSize(EName::NAME_UTF8);
	if (u8Size == 0 || !IsSingleUnicodeCodePoint(wsv)) {
		return false;
	}

	//New UTF-8 code point can occupy less bytes than the current.
	char buff[8] { };
	const auto iBytesToSet = ::WideCharToMultiByte(CP_UTF8, 0, wsv.data(), static_cast<int>(wsv.size()),
		buff, 8, nullptr, nullptr);
	if (iBytesToSet == 0 || iBytesToSet > u8Size) {
		return false;
	}

	SpanCByte spn { reinterpret_cast<const std::byte*>(buff), static_cast<std::size_t>(iBytesToSet) };
	ut::SetIHexTData(*m_pHexCtrl, m_u64Offset, spn);
	return true;
}

bool CHexDlgDataInterp::SetDataUTF16(std::wstring_view wsv)const {
	const auto u8Size = GetFieldSize(EName::NAME_UTF16);
	if (u8Size == 0 || (wsv.size() * sizeof(wchar_t)) > u8Size || !IsSingleUnicodeCodePoint(wsv)) {
		return false;
	}

	wchar_t buff[2] { IsBigEndian() ? ut::ByteSwap(wsv[0]) : wsv[0], 0 };
	auto dwSizeToSet = 2U;

	//New UTF-16 code point can occupy less bytes than the current.
	//If the current UTF-16 codepoint is 4 bytes in size, and new one is also 4 bytes, we set 4 bytes.
	//Otherwise just one wchar is set.
	if (u8Size == 4 && wsv.size() == 2) {
		buff[1] = { IsBigEndian() ? ut::ByteSwap(wsv[1]) : wsv[1] };
		dwSizeToSet = 4;
	}

	SpanCByte spn { reinterpret_cast<const std::byte*>(buff), dwSizeToSet };
	ut::SetIHexTData(*m_pHexCtrl, m_u64Offset, spn);

	return true;
}

template<ut::TSize1248 T>
void CHexDlgDataInterp::SetTData(T tData)const {
	ut::SetIHexTData(*m_pHexCtrl, m_u64Offset, IsBigEndian() ? ut::ByteSwap(tData) : tData);
}

void CHexDlgDataInterp::ShowListDataBinary(SpanCByte spn) {
	const auto pListCurr = GetListData(GetCurrFieldName());
	if (pListCurr->eName == EName::NAME_BINARY) //Show binary form only for other fields, not for self.
		return;

	const auto u8SizeCurr = pListCurr->u8Size;
	const auto& wstr = pListCurr->wstrTypeName;
	const auto pListBin = GetListData(EName::NAME_BINARY);
	std::wstring_view wsv { wstr };
	if (wsv.ends_with(L':')) {
		wsv.remove_suffix(1); //Name without end colon.
	}

	pListBin->wstrTypeName = std::format(L"Binary ({}):", wsv);

	//Show binary data only for 1-8 bytes sizes.
	if (u8SizeCurr == 0 || u8SizeCurr > 8 || spn.size() < u8SizeCurr) {
		pListBin->wstrValue = L"N/A";
		pListBin->fAllowEdit = false;
		return;
	}

	const auto lmbFormatBytes = [](SpanCByte spnBytes, bool fReverse) {
		std::wstring wstrBin;
		wstrBin.reserve(spnBytes.size() * 9);
		for (std::size_t i = 0; i < spnBytes.size(); ++i) {
			if (i > 0) {
				wstrBin += L' ';
			}
			const auto idx = fReverse ? (spnBytes.size() - 1 - i) : i;
			wstrBin += std::format(L"{:08b}", static_cast<std::uint8_t>(spnBytes[idx]));
		}
		return wstrBin;
		};

	using enum EName;
	switch (pListCurr->eName) {
	case NAME_INT8:
	case NAME_UINT8:
	case NAME_INT16:
	case NAME_UINT16:
	case NAME_INT32:
	case NAME_UINT32:
	case NAME_FLOAT:
	case NAME_TIME32T:
	case NAME_MSDOSTIME:
	case NAME_MSDTTMTIME:
	case NAME_INT64:
	case NAME_UINT64:
	case NAME_DOUBLE:
	case NAME_TIME64T:
	case NAME_FILETIME:
	case NAME_OLEDATETIME:
	case NAME_JAVATIME:
	case NAME_ASCII:
		pListBin->wstrValue = lmbFormatBytes(spn.subspan(0, u8SizeCurr), !IsBigEndian());
		pListBin->fAllowEdit = m_pHexCtrl->IsMutable();
		break;
	case NAME_UTF8:
		pListBin->wstrValue = lmbFormatBytes(spn.subspan(0, u8SizeCurr), false);
		pListBin->fAllowEdit = m_pHexCtrl->IsMutable();
		break;
	case NAME_UTF16:
		if (u8SizeCurr == 2) {
			pListBin->wstrValue = lmbFormatBytes(spn.subspan(0, 2), !IsBigEndian());
		}
		else if (u8SizeCurr == 4) {
			pListBin->wstrValue = std::format(L"{} {}",
				lmbFormatBytes(spn.subspan(0, 2), !IsBigEndian()),
				lmbFormatBytes(spn.subspan(2, 2), !IsBigEndian()));
		}
		pListBin->fAllowEdit = m_pHexCtrl->IsMutable();
		break;
	default:
		pListBin->wstrValue = L"N/A";
		pListBin->fAllowEdit = false;
		break;
	}
}

template<ut::TSize1248 T>
void CHexDlgDataInterp::ShowListDataNUMBER(EName eName, SpanCByte spn) {
	if (const auto pList = GetListData(eName); spn.size() >= sizeof(T)) {
		using UTF = std::conditional_t<std::is_same_v<T, float>, std::uint32_t, std::uint64_t>;
		using UT = typename std::conditional_t<std::is_integral_v<T>, std::make_unsigned<T>, std::type_identity<UTF>>::type;

		auto uVal = ut::LoadUnaligned<UT>(spn.data());
		if constexpr (sizeof(T) > 1) {
			if (IsBigEndian()) {
				uVal = ut::ByteSwap(uVal);
			}
		}

		if (IsShowAsHex()) {
			pList->wstrValue = std::format(L"0x{:0{}X}", uVal, sizeof(T) * 2);
		}
		else {
			pList->wstrValue = std::format(L"{}", std::bit_cast<T>(uVal));
		}
		pList->fAllowEdit = m_pHexCtrl->IsMutable();
	}
	else {
		pList->wstrValue.clear();
		pList->fAllowEdit = false;
	}
}

template<typename T> requires (std::same_as<T, __time32_t> || std::same_as<T, __time64_t>)
void CHexDlgDataInterp::ShowListDataTimeT(EName eName, SpanCByte spn) {
	if (const auto pList = GetListData(eName); spn.size() >= sizeof(T)) {
		using UT = std::make_unsigned_t<T>;
		auto uVal = ut::LoadUnaligned<UT>(spn.data());
		if (IsBigEndian()) {
			uVal = ut::ByteSwap(uVal);
		}

		pList->wstrValue = ut::TimeTToString(static_cast<T>(uVal), m_u32DateFormat, m_wchDateSepar);
		pList->fAllowEdit = m_pHexCtrl->IsMutable();
	}
	else {
		pList->wstrValue.clear();
		pList->fAllowEdit = false;
	}
}

void CHexDlgDataInterp::ShowListDataFILETIME(SpanCByte spn) {
	if (const auto pList = GetListData(EName::NAME_FILETIME); spn.size() >= sizeof(std::uint64_t)) {
		auto u64 = ut::LoadUnaligned<std::uint64_t>(spn.data());
		if (IsBigEndian()) {
			u64 = ut::ByteSwap(u64);
		}

		pList->wstrValue = ut::FileTimeToString(std::bit_cast<FILETIME>(u64), m_u32DateFormat, m_wchDateSepar);
		pList->fAllowEdit = m_pHexCtrl->IsMutable();
	}
	else {
		pList->wstrValue.clear();
		pList->fAllowEdit = false;
	}
}

void CHexDlgDataInterp::ShowListDataOLEDATETIME(SpanCByte spn) {
	if (const auto pList = GetListData(EName::NAME_OLEDATETIME); spn.size() >= sizeof(std::uint64_t)) {
		auto u64 = ut::LoadUnaligned<std::uint64_t>(spn.data());
		if (IsBigEndian()) { u64 = ut::ByteSwap(u64); }

		//OLE (including MS Office) date/time.
		//Implemented using an 8-byte floating-point number. 
		//Days are represented as whole number increments starting with 30 December 1899, midnight as time zero.
		//See: https://docs.microsoft.com/en-us/cpp/atl-mfc-shared/date-type?view=vs-2019
		std::wstring wstrTime = L"N/A";
		if (SYSTEMTIME stSysTime; ::VariantTimeToSystemTime(std::bit_cast<DATE>(u64), &stSysTime) == TRUE) {
			wstrTime = ut::SystemTimeToString(stSysTime, m_u32DateFormat, m_wchDateSepar);
		}
		pList->wstrValue = std::move(wstrTime);
		pList->fAllowEdit = m_pHexCtrl->IsMutable();
	}
	else {
		pList->wstrValue.clear();
		pList->fAllowEdit = false;
	}
}

void CHexDlgDataInterp::ShowListDataJAVATIME(SpanCByte spn) {
	if (const auto pList = GetListData(EName::NAME_JAVATIME); spn.size() >= sizeof(std::uint64_t)) {
		auto u64 = ut::LoadUnaligned<std::uint64_t>(spn.data());
		if (IsBigEndian()) {
			u64 = ut::ByteSwap(u64);
		}

		const auto i64JavaMs = static_cast<std::int64_t>(u64);
		constexpr auto i64TicksPerMs = static_cast<std::int64_t>(ut::g_u32FTTicksPerMS);
		constexpr auto i64MinMs = -ut::g_i64FileTime1970Ticks / i64TicksPerMs;
		constexpr auto i64MaxMs = ((std::numeric_limits<std::int64_t>::max)() - ut::g_i64FileTime1970Ticks) / i64TicksPerMs;

		if (i64JavaMs >= i64MinMs && i64JavaMs <= i64MaxMs) {
			const auto i64JavaTicks = ut::g_i64FileTime1970Ticks + (i64JavaMs * i64TicksPerMs);
			const auto ftJavaTime = std::bit_cast<FILETIME>(static_cast<std::uint64_t>(i64JavaTicks));
			pList->wstrValue = ut::FileTimeToString(ftJavaTime, m_u32DateFormat, m_wchDateSepar);
		}
		else {
			pList->wstrValue = L"N/A";
		}
		pList->fAllowEdit = m_pHexCtrl->IsMutable();
	}
	else {
		pList->wstrValue.clear();
		pList->fAllowEdit = false;
	}
}

void CHexDlgDataInterp::ShowListDataMSDOSTIME(SpanCByte spn) {
	if (const auto pList = GetListData(EName::NAME_MSDOSTIME); spn.size() >= sizeof(std::uint32_t)) {
		auto u32 = ut::LoadUnaligned<std::uint32_t>(spn.data());
		if (IsBigEndian()) {
			u32 = ut::ByteSwap(u32);
		}

		std::wstring wstrTime = L"N/A";
		const UMSDOSDateTime msdosDateTime { .dwTimeDate { u32 } };
		if (FILETIME ftMSDOS;
			::DosDateTimeToFileTime(msdosDateTime.TimeDate.wDate, msdosDateTime.TimeDate.wTime, &ftMSDOS) != FALSE) {
			wstrTime = ut::FileTimeToString(ftMSDOS, m_u32DateFormat, m_wchDateSepar);
		}
		pList->wstrValue = std::move(wstrTime);
		pList->fAllowEdit = m_pHexCtrl->IsMutable();
	}
	else {
		pList->wstrValue.clear();
		pList->fAllowEdit = false;
	}
}

void CHexDlgDataInterp::ShowListDataMSDTTMTIME(SpanCByte spn) {
	if (const auto pList = GetListData(EName::NAME_MSDTTMTIME); spn.size() >= sizeof(std::uint32_t)) {
		auto u32 = ut::LoadUnaligned<std::uint32_t>(spn.data());
		if (IsBigEndian()) {
			u32 = ut::ByteSwap(u32);
		}

		//Microsoft UDTTM time (as used by Microsoft Compound Document format).
		std::wstring wstrTime = L"N/A";
		const UDTTM dttm { .dwValue { u32 } };
		if (dttm.components.dayofmonth > 0 && dttm.components.dayofmonth < 32
			&& dttm.components.hour < 24 && dttm.components.minute < 60
			&& dttm.components.month>0 && dttm.components.month < 13 && dttm.components.weekday < 7) {
			const SYSTEMTIME stSysTime { .wYear { static_cast<WORD>(1900 + dttm.components.year) },
				.wMonth { static_cast<WORD>(dttm.components.month) }, .wDayOfWeek { static_cast<WORD>(dttm.components.weekday) },
				.wDay { static_cast<WORD>(dttm.components.dayofmonth) }, .wHour { static_cast<WORD>(dttm.components.hour) },
				.wMinute { static_cast<WORD>(dttm.components.minute) }, .wSecond { 0 }, .wMilliseconds { 0 } };

			wstrTime = ut::SystemTimeToString(stSysTime, m_u32DateFormat, m_wchDateSepar);
		}
		pList->wstrValue = std::move(wstrTime);
		pList->fAllowEdit = m_pHexCtrl->IsMutable();
	}
	else {
		pList->wstrValue.clear();
		pList->fAllowEdit = false;
	}
}

void CHexDlgDataInterp::ShowListDataSYSTEMTIME(SpanCByte spn) {
	if (const auto pList = GetListData(EName::NAME_SYSTEMTIME); spn.size() >= sizeof(SYSTEMTIME)) {
		auto st = ut::LoadUnaligned<SYSTEMTIME>(spn.data());
		if (IsBigEndian()) {
			st = ut::ByteSwap(st);
		}

		pList->wstrValue = ut::SystemTimeToString(st, m_u32DateFormat, m_wchDateSepar);
		pList->fAllowEdit = m_pHexCtrl->IsMutable();
	}
	else {
		pList->wstrValue.clear();
		pList->fAllowEdit = false;
	}
}

void CHexDlgDataInterp::ShowListDataGUID(SpanCByte spn) {
	if (const auto pList = GetListData(EName::NAME_GUID); spn.size() >= sizeof(GUID)) {
		auto guid = ut::LoadUnaligned<GUID>(spn.data());
		if (IsBigEndian()) {
			guid = ut::ByteSwap(guid);
		}

		pList->wstrValue = std::format(L"{{{:08X}-{:04X}-{:04X}-{:02X}{:02X}-{:02X}{:02X}{:02X}{:02X}{:02X}{:02X}}}",
			guid.Data1, guid.Data2, guid.Data3, guid.Data4[0],
			guid.Data4[1], guid.Data4[2], guid.Data4[3], guid.Data4[4],
			guid.Data4[5], guid.Data4[6], guid.Data4[7]);
		pList->fAllowEdit = m_pHexCtrl->IsMutable();
	}
	else {
		pList->wstrValue.clear();
		pList->fAllowEdit = false;
	}
}

void CHexDlgDataInterp::ShowListDataGUIDTIME(SpanCByte spn) {
	if (const auto pList = GetListData(EName::NAME_GUIDTIME); spn.size() >= sizeof(GUID)) {
		auto guid = ut::LoadUnaligned<GUID>(spn.data());
		if (IsBigEndian()) {
			guid = ut::ByteSwap(guid);
		}

		//Guid v1 Datetime UTC. The time structure within the NAME_GUID.
		//First, verify GUID is actually version 1 style.
		std::wstring wstrTime = L"N/A";
		const unsigned short unGuidVersion = (guid.Data3 & 0xF000UL) >> 12;
		if (unGuidVersion == 1) {
			//RFC4122: The timestamp is a 60-bit value. For UUID version 1, this is represented by Coordinated Universal Time (UTC)
			//as a count of 100-nanosecond intervals since 00:00:00.00, 15 October 1582 (the date of Gregorian reform to the Christian calendar).
			//Both FILETIME and GUID time are based upon 100ns intervals.
			//FILETIME is based upon 1 Jan 1601 whilst GUID time is from 1582. Subtract 6653 days to convert from GUID time.
			//NB: 6653 days from 15 Oct 1582 to 1 Jan 1601.
			const auto u64GUIDTime = (static_cast<std::uint64_t>(guid.Data3 & 0x0FFFU) << 48)
				| (static_cast<std::uint64_t>(guid.Data2) << 32)
				| static_cast<std::uint64_t>(guid.Data1);

			constexpr auto u64SubtractTicks = static_cast<std::uint64_t>(ut::g_u32FTTicksPerSec)
				* static_cast<std::uint64_t>(ut::g_u32SecondsPerHour) * static_cast<std::uint64_t>(ut::g_u32HoursPerDay)
				* static_cast<std::uint64_t>(ut::g_u32FileTime1582OffsetDays);

			if (u64GUIDTime >= u64SubtractTicks) {
				const auto ftGUIDTime = std::bit_cast<FILETIME>(u64GUIDTime - u64SubtractTicks);
				wstrTime = ut::FileTimeToString(ftGUIDTime, m_u32DateFormat, m_wchDateSepar);
			}
		}
		pList->wstrValue = std::move(wstrTime);
		pList->fAllowEdit = m_pHexCtrl->IsMutable();
	}
	else {
		pList->wstrValue.clear();
		pList->fAllowEdit = false;
	}
}

void CHexDlgDataInterp::ShowListDataASCII(SpanCByte spn) {
	if (const auto pList = GetListData(EName::NAME_ASCII); spn.size() >= sizeof(char)) {
		if (const auto ch = ut::LoadUnaligned<unsigned char>(spn.data()); ch < 0x20 || ch > 0x7E) {
			pList->wstrValue = L"N/A";
		}
		else {
			pList->wstrValue = ch;
		}
		pList->fAllowEdit = m_pHexCtrl->IsMutable();
	}
	else {
		pList->wstrValue.clear();
		pList->fAllowEdit = false;
	}
}

void CHexDlgDataInterp::ShowListDataUTF8(SpanCByte spn) {
	const auto pListUTF8 = GetListData(EName::NAME_UTF8);
	const auto lmbClear = [=] {
		pListUTF8->wstrValue = L"N/A";
		pListUTF8->fAllowEdit = false;
		pListUTF8->u8Size = 0; };

	if (spn.empty()) { lmbClear(); return; }

	//Code point bits distribution in code units (bytes):
	//[U+0000  -  U+007F]: 0yyyzzzz
	//[U+0080  -  U+07FF]: 110xxxyy 10yyzzzz
	//[U+0800  -  U+FFFF]: 1110wwww 10xxxxyy 10yyzzzz
	//[U+010000-U+10FFFF]: 11110uvv 10vvwwww 10xxxxyy 10yyzzzz

	//First code unit in the UTF-8 code point (bytes sequence).
	const auto u80 = static_cast<std::uint8_t>(spn[0]);

	//How many code units (bytes) this UTF-8 code point occupies.
	const auto u8UTF8Bytes = static_cast<std::uint8_t>((u80 & 0b10000000) == 0b00000000 ? 1U : ((u80 & 0b11100000) == 0b11000000 ? 2U
		: ((u80 & 0b11110000) == 0b11100000 ? 3U : ((u80 & 0b11111000) == 0b11110000 ? 4U : 0U))));
	if (u8UTF8Bytes == 0 || u8UTF8Bytes > spn.size()) { lmbClear(); return; }

	//Unicode code point number (U+XXXXXX), deliberately initialized with an invalid number.
	std::uint64_t u64CP { 0xFFFFFFFFU };
	switch (u8UTF8Bytes) {
	case 1:
		u64CP = u80 & 0b01111111;
		break;
	case 2:
		if (const auto u81 = static_cast<std::uint8_t>(spn[1]);	(u81 & 0b11000000) == 0b10000000) {
			u64CP = u80 & 0b00011111;
			u64CP = (u64CP << 6) | (u81 & 0b00111111);
		}
		break;
	case 3:
		if (const auto u81 = static_cast<std::uint8_t>(spn[1]), u82 = static_cast<std::uint8_t>(spn[2]);
			(u81 & 0b11000000) == 0b10000000 && (u82 & 0b11000000) == 0b10000000) {
			u64CP = u80 & 0b00001111;
			u64CP = (u64CP << 6) | (u81 & 0b00111111);
			u64CP = (u64CP << 6) | (u82 & 0b00111111);
		}
		break;
	case 4:
		if (const auto u81 = static_cast<std::uint8_t>(spn[1]), u82 = static_cast<std::uint8_t>(spn[2]),
			u83 = static_cast<std::uint8_t>(spn[3]);
			(u81 & 0b11000000) == 0b10000000 && (u82 & 0b11000000) == 0b10000000 && (u83 & 0b11000000) == 0b10000000) {
			u64CP = u80 & 0b00000111;
			u64CP = (u64CP << 6) | (u81 & 0b00111111);
			u64CP = (u64CP << 6) | (u82 & 0b00111111);
			u64CP = (u64CP << 6) | (u83 & 0b00111111);
		}
		break;
	default:
		break;
	}

	//The [U+D800-U+DFFF] code points range is for UTF-16 surrogate pairs encoding.
	//The official Unicode standard says that no UTF forms can encode these surrogate code points.
	//However, Windows allows unpaired surrogates in filenames and other places.
	//0x10FFFFU is the maximum valid Unicode code point number.
	if (u64CP > 0x10FFFFU) { lmbClear(); return; }

	wchar_t buff[4] { };
	const auto cch = ::MultiByteToWideChar(CP_UTF8, 0, reinterpret_cast<LPCCH>(spn.data()), u8UTF8Bytes, buff, 4);
	if (cch == 0) {
		lmbClear();
		return;
	}

	pListUTF8->wstrValue = std::format(L"{} (U+{:04X})", std::wstring_view { buff, static_cast<std::size_t>(cch) }, u64CP);
	pListUTF8->fAllowEdit = m_pHexCtrl->IsMutable();
	pListUTF8->u8Size = u8UTF8Bytes;
}

void CHexDlgDataInterp::ShowListDataUTF16(SpanCByte spn) {
	const auto pListUTF16 = GetListData(EName::NAME_UTF16);
	const auto lmbClear = [=] {
		pListUTF16->wstrValue = L"N/A";
		pListUTF16->fAllowEdit = false;
		pListUTF16->u8Size = 0; };

	if (spn.size() < sizeof(wchar_t)) { lmbClear(); return; }

	//First code unit in the UTF-16 code point. UTF-16 can occupy up to two wchar_t.
	auto u160 = ut::LoadUnaligned<std::uint16_t>(spn.data());
	if (IsBigEndian()) { u160 = ut::ByteSwap(u160); }

	//The [U+D800-U+DFFF] code points range is for UTF-16 surrogate pairs encoding.
	const auto u8UTF16Bytes = static_cast<std::uint8_t>(((u160 & 0xF800U) == 0xD800U) ? 4U : 2U);
	if (u8UTF16Bytes > spn.size()) { lmbClear(); return; }

	//Unicode code point number (U+XXXXXX), deliberately initialized with an invalid number.
	std::uint64_t u64CP { 0xFFFFFFFFU };
	std::uint16_t u161 { };
	switch (u8UTF16Bytes) {
	case 2:
		u64CP = u160;
		break;
	case 4:
		u161 = ut::LoadUnaligned<std::uint16_t>(spn.data() + sizeof(wchar_t));
		if (IsBigEndian()) { u161 = ut::ByteSwap(u161); }

		if ((u161 & 0xFC00U) == 0xDC00U) { //Is it valid UTF-16 low surrogate [0xDC00U-0xDFFFU]?
			u64CP = (static_cast<std::uint64_t>(u160 - 0xD800U) << 10) + (u161 - 0xDC00U) + 0x10000U;
		}
		break;
	default:
		break;
	}

	//0x10FFFFU is the maximum valid Unicode code point number.
	if (u64CP > 0x10FFFFU) { lmbClear(); return; }

	wchar_t buff[4] { u160, u161, 0, 0 };
	pListUTF16->wstrValue = std::format(L"{} (U+{:04X})", buff, u64CP);
	pListUTF16->fAllowEdit = m_pHexCtrl->IsMutable();
	pListUTF16->u8Size = u8UTF16Bytes;
}

void CHexDlgDataInterp::UpdateDateTimeFormat() {
	const auto [dwFormat, wchSepar] = GetHexCtrl()->GetDateInfo();
	m_u32DateFormat = dwFormat;
	m_wchDateSepar = wchSepar;
	const auto wstrTitle = L"Date/Time format is: " + ut::GetDateFormatString(m_u32DateFormat, m_wchDateSepar);
	m_Wnd.SetWndText(wstrTitle); //Update dialog title to reflect current date format.
	m_ListEx.RedrawWindow();
}

void CHexDlgDataInterp::UpdateHighlightSize() {
	if (m_pHexCtrl == nullptr || !m_pHexCtrl->IsCreated() || !m_pHexCtrl->IsDataSet()) {
		m_u32HighlightSize = 0;
		m_fHighlight = false;
		return;
	}

	const auto u64DataSize = m_pHexCtrl->GetDataSize();
	const auto u64Avail = m_u64Offset < u64DataSize ? (u64DataSize - m_u64Offset) : 0ULL;
	const auto u32Size = static_cast<std::uint32_t>((std::min)(u64Avail, static_cast<std::uint64_t>(GetCurrFieldSize())));
	m_u32HighlightSize = u32Size;
}

void CHexDlgDataInterp::UpdateListData() {
	const auto pHex = GetHexCtrl();
	if (!pHex->IsDataSet()) {
		ClearData();
		return;
	}

	const auto u64Offset = m_u64Offset = pHex->GetCaretPos();
	const auto u64DataSize = pHex->GetDataSize();
	const auto u64Avail = u64Offset < u64DataSize ? (u64DataSize - u64Offset) : 0ULL;
	const auto u32SizeToGet = static_cast<std::uint32_t>((std::min)(u64Avail, 16ULL));
	const auto spnData = u32SizeToGet > 0 ? pHex->GetData({ .ullOffset { u64Offset }, .ullSize { u32SizeToGet } }) : SpanByte { };

	using enum EName;
	ShowListDataNUMBER<std::int8_t>(NAME_INT8, spnData);
	ShowListDataNUMBER<std::uint8_t>(NAME_UINT8, spnData);
	ShowListDataNUMBER<std::int16_t>(NAME_INT16, spnData);
	ShowListDataNUMBER<std::uint16_t>(NAME_UINT16, spnData);
	ShowListDataNUMBER<std::int32_t>(NAME_INT32, spnData);
	ShowListDataNUMBER<std::uint32_t>(NAME_UINT32, spnData);
	ShowListDataNUMBER<float>(NAME_FLOAT, spnData);
	ShowListDataTimeT<__time32_t>(NAME_TIME32T, spnData);
	ShowListDataMSDOSTIME(spnData);
	ShowListDataMSDTTMTIME(spnData);
	ShowListDataNUMBER<std::int64_t>(NAME_INT64, spnData);
	ShowListDataNUMBER<std::uint64_t>(NAME_UINT64, spnData);
	ShowListDataNUMBER<double>(NAME_DOUBLE, spnData);
	ShowListDataTimeT<__time64_t>(NAME_TIME64T, spnData);
	ShowListDataFILETIME(spnData);
	ShowListDataOLEDATETIME(spnData);
	ShowListDataJAVATIME(spnData);
	ShowListDataSYSTEMTIME(spnData);
	ShowListDataGUID(spnData);
	ShowListDataGUIDTIME(spnData);
	ShowListDataASCII(spnData);
	ShowListDataUTF8(spnData);
	ShowListDataUTF16(spnData);
	ShowListDataBinary(spnData);
	UpdateHighlightSize();
	m_ListEx.RedrawWindow();
}

auto CHexDlgDataInterp::WMActivate(const MSG& msg)->INT_PTR {
	if (const auto pHex = GetHexCtrl();
		pHex != nullptr && pHex->IsCreated() && pHex->IsDataSet() && LOWORD(msg.wParam) == WA_ACTIVE) {
		UpdateDateTimeFormat();
		UpdateListData();
	}

	return 0;
}

auto CHexDlgDataInterp::WMClose()->INT_PTR {
	ShowWindow(SW_HIDE);
	return TRUE;
}

auto CHexDlgDataInterp::WMCommand(const MSG& msg)->INT_PTR {
	const auto uCtrlID = LOWORD(msg.wParam);
	const auto uCode = HIWORD(msg.wParam);   //Control code, zero for menu.

	if (uCode != BN_CLICKED) { return FALSE; }
	switch (uCtrlID) {
	case IDCANCEL: OnCancel(); break;
	case IDC_HEXCTRL_DATAINTERP_CHK_HEX: OnCheckHex(); break;
	case IDC_HEXCTRL_DATAINTERP_CHK_BE: OnCheckBigEndian(); break;
	default:
		return FALSE;
	}
	return TRUE;
}

auto CHexDlgDataInterp::WMDestroy()->INT_PTR {
	m_vecData.clear();
	m_u64Flags = { };
	m_DynLayout.Uninitialize();
	m_ColorTheme.Release();
	m_Wnd.Detach();
	m_u32HighlightSize = 0;
	m_fHighlight = false;

	return TRUE;
}

auto CHexDlgDataInterp::WMDPIChanged([[maybe_unused]] const MSG& msg)->INT_PTR {
	m_DynLayout.Enable(true);
	return 0;
}

auto CHexDlgDataInterp::WMGetDPIScaledSize([[maybe_unused]] const MSG& msg)->INT_PTR {
	//This message is sent to top-level windows with a DPI_AWARENESS_CONTEXT
	//of Per Monitor v2 before a WM_DPICHANGED message is sent.
	//We use it to temporarily disable all dynamic layout resizes,
	//to re-enable it later in the WM_DPICHANGED handler.

	m_DynLayout.Enable(false);
	return 0;
}

auto CHexDlgDataInterp::WMInitDialog(const MSG& msg)->INT_PTR {
	m_Wnd.Attach(msg.hwnd);
	m_WndBtnHex.Attach(m_Wnd.GetDlgItem(IDC_HEXCTRL_DATAINTERP_CHK_HEX));
	m_WndBtnBE.Attach(m_Wnd.GetDlgItem(IDC_HEXCTRL_DATAINTERP_CHK_BE));
	m_WndBtnHex.SetCheck(true);
	m_WndBtnBE.SetCheck(false);

	using enum EName;
	//The order of data initialization follows exactly EName members order,
	//to easily reference the vecor later as vector[eName], for the best performance.
	std::vector<LISTDATA> vecData {
		{ L"Binary:", L"", NAME_BINARY, 0U }, { L"int8:", L"", NAME_INT8, 1U },
		{ L"uint8:", L"", NAME_UINT8, 1U }, { L"int16:", L"", NAME_INT16, 2U },
		{ L"uint16:", L"", NAME_UINT16, 2U }, { L"int32:", L"", NAME_INT32, 4U },
		{ L"uint32:", L"", NAME_UINT32, 4U }, { L"int64:", L"", NAME_INT64, 8U },
		{ L"uint64:", L"", NAME_UINT64, 8U }, { L"float:", L"", NAME_FLOAT, 4U },
		{ L"double:", L"", NAME_DOUBLE, 8U }, { L"time32_t:", L"", NAME_TIME32T, 4U },
		{ L"time64_t:", L"", NAME_TIME64T, 8U }, { L"FILETIME:", L"", NAME_FILETIME, 8U },
		{ L"OLE time:", L"", NAME_OLEDATETIME, 8U }, { L"Java time:", L"", NAME_JAVATIME, 8U },
		{ L"MS-DOS time:", L"", NAME_MSDOSTIME, 4U }, { L"MS-UDTTM time:", L"", NAME_MSDTTMTIME, 4U },
		{ L"Windows SYSTEMTIME:", L"", NAME_SYSTEMTIME, 16U }, { L"GUID v1 UTC time:", L"", NAME_GUIDTIME, 16U },
		{ L"GUID:", L"", NAME_GUID, 16U }, { L"ASCII character:", L"", NAME_ASCII, 1U },
		{ L"UTF-8 code point:", L"", NAME_UTF8, 0U }, { L"UTF-16 code point:", L"", NAME_UTF16, 0U }
	};
	m_vecData = std::move(vecData);

	m_ListEx.Create({ .hWndParent { m_Wnd }, .pVirtual { this }, .uID { IDC_HEXCTRL_DATAINTERP_LIST }, .fDialogCtrl { true } });
	m_ListEx.SetExtendedStyle(LVS_EX_HEADERDRAGDROP | LVS_EX_FULLROWSELECT);
	const auto flDPIScale = GDIUT::GetDPIScaleForHWND(m_ListEx);
	m_ListEx.InsertColumn(0, L"Data type", LVCFMT_LEFT, std::lround(143 * flDPIScale));
	m_ListEx.InsertColumn(1, L"Value", LVCFMT_LEFT, std::lround(240 * flDPIScale), -1, LVCFMT_LEFT, true);
	m_ListEx.SetItemCountEx(static_cast<int>(m_vecData.size()), LVSICF_NOSCROLL);

	m_DynLayout.Initialize(m_Wnd);
	m_DynLayout.AddItem(IDC_HEXCTRL_DATAINTERP_LIST, GDIUT::CDynLayout::MoveNone(), GDIUT::CDynLayout::SizeHorzAndVert(100, 100));
	m_DynLayout.AddItem(IDC_HEXCTRL_DATAINTERP_CHK_HEX, GDIUT::CDynLayout::MoveVert(100), GDIUT::CDynLayout::SizeNone());
	m_DynLayout.AddItem(IDC_HEXCTRL_DATAINTERP_CHK_BE, GDIUT::CDynLayout::MoveVert(100), GDIUT::CDynLayout::SizeNone());
	m_DynLayout.Enable(true);

	UpdateDateTimeFormat();
	UpdateListData();

	if (const auto pTheme = m_ColorTheme.GetTheme(); pTheme != nullptr) {
		SetColorTheme(pTheme);
	}

	return TRUE;
}

auto CHexDlgDataInterp::WMMouseActivate([[maybe_unused]] const MSG& msg)->INT_PTR {
	//This handler is used for cases when dialog becomes WS_CHILD, where WM_ACTIVATE never fires.
	if (const auto pHex = GetHexCtrl(); pHex != nullptr && pHex->IsCreated() && pHex->IsDataSet()) {
		UpdateDateTimeFormat();
		UpdateListData();
	}

	return MA_ACTIVATE;
}

auto CHexDlgDataInterp::WMNotify(const MSG& msg)->INT_PTR {
	const auto pNMHDR = reinterpret_cast<NMHDR*>(msg.lParam);
	switch (pNMHDR->idFrom) {
	case IDC_HEXCTRL_DATAINTERP_LIST:
		switch (pNMHDR->code) {
		case LVN_GETDISPINFOW: WMNotifyListGetDispInfo(pNMHDR); return TRUE;
		case LVN_ITEMCHANGED: WMNotifyListItemChanged(pNMHDR); return TRUE;
		case LISTEX::LISTEX_MSG_EDITBEGIN: WMNotifyListEditBegin(pNMHDR); return TRUE;
		case LISTEX::LISTEX_MSG_SETDATA: WMNotifyListSetData(pNMHDR); return TRUE;
		default: break;
		}
		break;
	default: break;
	}

	return FALSE;
}

void CHexDlgDataInterp::WMNotifyListEditBegin(NMHDR* pNMHDR) {
	const auto pLDI = reinterpret_cast<LISTEX::PLISTEXDATAINFO>(pNMHDR);
	const auto iItem = pLDI->iItem;
	const auto iSubItem = pLDI->iSubItem;
	if (iItem < 0 || iSubItem != 1 || iItem >= static_cast<int>(m_vecData.size())) {
		pLDI->fAllowEdit = false;
		return;
	}

	const auto pField = GetListData(iItem);
	pLDI->fAllowEdit = m_pHexCtrl->IsDataSet() ? pField->fAllowEdit : false;
	if (pLDI->fAllowEdit && (pField->eName == EName::NAME_UTF8 || pField->eName == EName::NAME_UTF16)) {
		GDIUT::CWndEdit(pLDI->hWndEdit).SetCueBanner(L"Enter Unicode character:", true);
		if (const auto u = pField->wstrValue.find(L" (U+");	u != std::wstring::npos) {
			pLDI->wstrData = pField->wstrValue.substr(0, u); //To not show the "(U+...)" part in the edit box.
		}
	}
}

void CHexDlgDataInterp::WMNotifyListGetDispInfo(NMHDR* pNMHDR) {
	const auto pDispInfo = reinterpret_cast<NMLVDISPINFOW*>(pNMHDR);
	const auto pItem = &pDispInfo->item;
	if ((pItem->mask & LVIF_TEXT) == 0) {
		return;
	}

	const auto iItem = pItem->iItem;
	if (iItem < 0 || iItem >= static_cast<int>(m_vecData.size())) {
		return;
	}

	switch (pItem->iSubItem) {
	case 0: //Data type.
		pItem->pszText = GetListData(iItem)->wstrTypeName.data();
		break;
	case 1: //Value.
		pItem->pszText = GetListData(iItem)->wstrValue.data();
		break;
	default: break;
	}
}

void CHexDlgDataInterp::WMNotifyListItemChanged(NMHDR* pNMHDR) {
	if (pNMHDR->code == LVN_ITEMCHANGED) {
		const auto pLV = reinterpret_cast<LPNMLISTVIEW>(pNMHDR);
		if ((pLV->uChanged & LVIF_STATE) == 0 || (pLV->uNewState & LVIS_SELECTED) == 0) {
			return;
		}
	}

	const auto pLV = reinterpret_cast<LPNMLISTVIEW>(pNMHDR);
	const auto iItem = pLV->iItem;
	const auto iSubitem = pLV->iSubItem;
	if (iItem < 0 || iSubitem < 0 || !m_pHexCtrl->IsDataSet() || iItem >= static_cast<int>(m_vecData.size())) {
		return;
	}

	const auto pField = GetListData(iItem);
	if (pField->eName == EName::NAME_BINARY) //Do nothing if clicked at NAME_BINARY.
		return;

	m_eCurrField = pField->eName;
	const auto u64DataSize = m_pHexCtrl->GetDataSize();
	const auto u64Avail = m_u64Offset < u64DataSize ? (u64DataSize - m_u64Offset) : 0ULL;
	const auto u32SizeToGet = static_cast<std::uint32_t>((std::min)(u64Avail, static_cast<std::uint64_t>(pField->u8Size)));
	const auto spnData = u32SizeToGet > 0 ? m_pHexCtrl->GetData({ .ullOffset { m_u64Offset }, .ullSize { u32SizeToGet } }) : SpanByte { };
	m_u32HighlightSize = u32SizeToGet;
	ShowListDataBinary(spnData);
	m_ListEx.RedrawWindow();
	m_fHighlight = true;
	RedrawHexCtrl();
}

void CHexDlgDataInterp::WMNotifyListSetData(NMHDR* pNMHDR) {
	const auto pListDataInfo = reinterpret_cast<LISTEX::PLISTEXDATAINFO>(pNMHDR);
	const auto iItem = pListDataInfo->iItem;
	if (!m_pHexCtrl->IsCreated() || !m_pHexCtrl->IsDataSet() || !m_pHexCtrl->IsMutable()
		|| pListDataInfo->wstrData.empty() || iItem < 0 || iItem >= static_cast<int>(m_vecData.size())) {
		return;
	}

	const auto pField = GetListData(iItem);
	const auto u8RequiredSize = (pField->eName == EName::NAME_BINARY) ? GetCurrFieldSize() : pField->u8Size;
	const auto u64DataSize = m_pHexCtrl->GetDataSize();
	if (u8RequiredSize == 0 || m_u64Offset > u64DataSize || (u64DataSize - m_u64Offset) < u8RequiredSize) {
		return;
	}

	const std::wstring_view wsv = pListDataInfo->wstrData;

	using enum EName;
	bool fSuccess { false };
	switch (pField->eName) {
	case NAME_BINARY:
		fSuccess = SetDataBinary(wsv);
		break;
	case NAME_INT8:
		fSuccess = SetDataNUMBER<std::int8_t>(wsv);
		break;
	case NAME_UINT8:
		fSuccess = SetDataNUMBER<std::uint8_t>(wsv);
		break;
	case NAME_INT16:
		fSuccess = SetDataNUMBER<std::int16_t>(wsv);
		break;
	case NAME_UINT16:
		fSuccess = SetDataNUMBER<std::uint16_t>(wsv);
		break;
	case NAME_INT32:
		fSuccess = SetDataNUMBER<std::int32_t>(wsv);
		break;
	case NAME_UINT32:
		fSuccess = SetDataNUMBER<std::uint32_t>(wsv);
		break;
	case NAME_INT64:
		fSuccess = SetDataNUMBER<std::int64_t>(wsv);
		break;
	case NAME_UINT64:
		fSuccess = SetDataNUMBER<std::uint64_t>(wsv);
		break;
	case NAME_FLOAT:
		fSuccess = SetDataNUMBER<float>(wsv);
		break;
	case NAME_DOUBLE:
		fSuccess = SetDataNUMBER<double>(wsv);
		break;
	case NAME_TIME32T:
		fSuccess = SetDataTimeT<__time32_t>(wsv);
		break;
	case NAME_TIME64T:
		fSuccess = SetDataTimeT<__time64_t>(wsv);
		break;
	case NAME_FILETIME:
		fSuccess = SetDataFILETIME(wsv);
		break;
	case NAME_OLEDATETIME:
		fSuccess = SetDataOLEDATETIME(wsv);
		break;
	case NAME_JAVATIME:
		fSuccess = SetDataJAVATIME(wsv);
		break;
	case NAME_MSDOSTIME:
		fSuccess = SetDataMSDOSTIME(wsv);
		break;
	case NAME_MSDTTMTIME:
		fSuccess = SetDataMSDTTMTIME(wsv);
		break;
	case NAME_SYSTEMTIME:
		fSuccess = SetDataSYSTEMTIME(wsv);
		break;
	case NAME_GUIDTIME:
		fSuccess = SetDataGUIDTIME(wsv);
		break;
	case NAME_GUID:
		fSuccess = SetDataGUID(wsv);
		break;
	case NAME_ASCII:
		fSuccess = SetDataASCII(wsv);
		break;
	case NAME_UTF8:
		fSuccess = SetDataUTF8(wsv);
		break;
	case NAME_UTF16:
		fSuccess = SetDataUTF16(wsv);
		break;
	default:
		break;
	};

	if (!fSuccess) {
		::MessageBoxW(m_Wnd, L"Incorrect data format or out of range.", L"Data error...", MB_ICONERROR);
	}

	UpdateListData();
	RedrawHexCtrl();
}

bool CHexDlgDataInterp::IsSingleUnicodeCodePoint(std::wstring_view wsv)noexcept {
	if (wsv.size() == 1) {
		//Reject lone surrogates.
		return (wsv[0] < 0xD800U || wsv[0] > 0xDFFFU);
	}
	if (wsv.size() == 2) {
		//Must be a valid high surrogate followed by a low surrogate.
		return (wsv[0] >= 0xD800U && wsv[0] <= 0xDBFFU) && (wsv[1] >= 0xDC00U && wsv[1] <= 0xDFFFU);
	}
	return false;
}