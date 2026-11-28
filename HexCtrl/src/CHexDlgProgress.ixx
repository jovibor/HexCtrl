/****************************************************************************************
* Copyright © 2018-present Jovibor https://github.com/jovibor/                          *
* Hex Control for Windows applications.                                                 *
* Official git repository: https://github.com/jovibor/HexCtrl/                          *
* This software is available under "The HexCtrl License", see the LICENSE file.         *
****************************************************************************************/
module;
#include <SDKDDKVer.h>
#include "res/HexCtrlRes.h"
#include <Windows.h>
#include <atomic>
#include <cassert>
#include <format>
#include <string>
export module HEXCTRL:CHexDlgProgress;

import :HexUtility;
using namespace HEXCTRL::INTERNAL;

namespace HEXCTRL::INTERNAL {
	class CHexDlgProgress final {
	public:
		explicit CHexDlgProgress(std::wstring_view wsvOperName, std::wstring_view wsvCountName,
			std::uint64_t ullMin, std::uint64_t ullMax);
		auto DoModal(HWND hWndParent, HINSTANCE hInstRes) -> INT_PTR;
		[[nodiscard]] bool IsCanceled()const;
		void OnCancel();
		[[nodiscard]] auto ProcessMsg(const MSG& msg) -> INT_PTR;
		void SetCount(std::uint64_t u64Count);
		void SetCurrent(std::uint64_t u64Count); //Set current data in the whole data diapason.
	private:
		auto WMClose() -> INT_PTR;
		auto WMCommand(const MSG& msg) -> INT_PTR;
		auto WMCtlColorStatic(const MSG& msg) -> INT_PTR;
		auto WMInitDialog(const MSG& msg) -> INT_PTR;
		auto WMTimer(const MSG& msg) -> INT_PTR;
	private:
		static constexpr auto m_iRange1000 { 1000 };
		static constexpr UINT_PTR m_uIDTCancelCheck { 0x1 };
		static constexpr auto m_uElapse { 100U }; //Milliseconds for the timer.
		GDIUT::CWnd m_Wnd;
		GDIUT::CWnd m_WndOper;          //Static Operation.
		GDIUT::CWnd m_WndCount;         //Static Count.
		GDIUT::CWndProgBar m_stProgBar; //Progress bar.
		std::wstring m_wstrOperName;
		std::wstring m_wstrCountName;     //Count name (e.g. Found, Replaced, etc...).
		std::uint64_t m_ullMin { };       //Minimum data amount. 
		std::uint64_t m_ullPrev { };      //Previous data in bytes.
		std::uint64_t m_ullMax { };       //Max data amount.
		std::uint64_t m_ullThousands { }; //How many thousands in the whole data diapason.
		std::atomic<std::uint64_t> m_atomCurr { };  //Current data amount processed.
		std::atomic<std::uint64_t> m_atomCount { }; //Count of found/replaced items.
		std::atomic<bool> m_fatomCancel { false };  //"Cancel" button pressed.
	};
}

CHexDlgProgress::CHexDlgProgress(std::wstring_view wsvOperName, std::wstring_view wsvCountName,
	std::uint64_t ullMin, std::uint64_t ullMax) : m_wstrOperName(wsvOperName), m_wstrCountName(wsvCountName),
	m_ullMin(ullMin), m_ullPrev(ullMin), m_atomCurr(ullMin), m_ullMax(ullMax) {
	assert(ullMin <= ullMax);
}

auto CHexDlgProgress::DoModal(HWND hWndParent, HINSTANCE hInstRes)->INT_PTR {
	return ::DialogBoxParamW(hInstRes, MAKEINTRESOURCEW(IDD_HEXCTRL_PROGRESS),
		hWndParent, GDIUT::DlgProc<CHexDlgProgress>, reinterpret_cast<LPARAM>(this));
}

bool CHexDlgProgress::IsCanceled()const {
	return m_fatomCancel.load(std::memory_order_relaxed);
}

void CHexDlgProgress::OnCancel() {
	m_fatomCancel.store(true, std::memory_order_relaxed);
}

auto CHexDlgProgress::ProcessMsg(const MSG& msg)->INT_PTR {
	switch (msg.message) {
	case WM_CLOSE: return WMClose();
	case WM_COMMAND: return WMCommand(msg);
	case WM_CTLCOLORSTATIC: return WMCtlColorStatic(msg);
	case WM_INITDIALOG: return WMInitDialog(msg);
	case WM_TIMER: return WMTimer(msg);
	default:
		return 0;
	}
}

void CHexDlgProgress::SetCount(std::uint64_t u64Count) {
	m_atomCount.store(u64Count, std::memory_order_relaxed);
}

void CHexDlgProgress::SetCurrent(std::uint64_t u64Curr) {
	m_atomCurr.store(u64Curr, std::memory_order_relaxed);
}


//Private methods.

auto CHexDlgProgress::WMClose()->INT_PTR {
	OnCancel();
	return TRUE;
}

auto CHexDlgProgress::WMCommand(const MSG& msg)->INT_PTR {
	const auto uCtrlID = LOWORD(msg.wParam);
	switch (uCtrlID) {
	case IDOK:
	case IDCANCEL:
		OnCancel();
		break;
	default:
		return FALSE;
	}
	return TRUE;
}

auto CHexDlgProgress::WMCtlColorStatic(const MSG& msg)->INT_PTR {
	if (const auto hWndFrom = reinterpret_cast<HWND>(msg.lParam); hWndFrom == m_WndCount) {
		const auto hDC = reinterpret_cast<HDC>(msg.wParam);
		::SetTextColor(hDC, RGB(0, 200, 0));
		::SetBkColor(hDC, ::GetSysColor(COLOR_3DFACE));
		return reinterpret_cast<INT_PTR>(::GetSysColorBrush(COLOR_3DFACE));
	}

	return FALSE; //Default handler.
}

auto CHexDlgProgress::WMInitDialog(const MSG& msg)->INT_PTR {
	m_Wnd.Attach(msg.hwnd);

	//If m_fatomCancel is already true when the dialog initializes (meaning the worker thread
	//finished before DoModal created the window), calling EndDialog(IDCANCEL) immediately
	//avoids SetTimer and waiting up to 100 ms for the first WM_TIMER tick.
	if (IsCanceled()) {
		m_Wnd.EndDialog(IDCANCEL);
		return TRUE;
	}

	m_stProgBar.Attach(m_Wnd.GetDlgItem(IDC_HEXCTRL_CALLBACK_PROGBAR));
	m_Wnd.SetWndText(m_wstrOperName.data());
	m_WndOper.Attach(m_Wnd.GetDlgItem(IDC_HEXCTRL_CALLBACK_STAT_OPER));
	m_WndOper.SetWndText(m_wstrOperName.data());
	m_WndCount.Attach(m_Wnd.GetDlgItem(IDC_HEXCTRL_CALLBACK_STAT_COUNT));
	m_WndCount.SetWndText(L"");
	m_Wnd.SetTimer(m_uIDTCancelCheck, m_uElapse, nullptr);

	m_stProgBar.SetRange(0, m_iRange1000);
	m_stProgBar.SetPos(0);

	//How many thousands in the whole diapason.
	const auto ullDiapason = m_ullMax - m_ullMin;
	m_ullThousands = ullDiapason >= m_iRange1000 ? ullDiapason / m_iRange1000 : 1;

	return TRUE;
}

auto CHexDlgProgress::WMTimer(const MSG& msg)->INT_PTR {
	if (msg.wParam != m_uIDTCancelCheck)
		return FALSE;

	if (IsCanceled()) {
		m_Wnd.KillTimer(m_uIDTCancelCheck);
		m_Wnd.EndDialog(IDCANCEL);
		return TRUE;
	}

	const auto u64CurrRaw = m_atomCurr.load(std::memory_order_relaxed);
	const auto u64Curr = (u64CurrRaw > m_ullMin) ? (u64CurrRaw - m_ullMin) : 0ULL;

	//How many thousandth parts have already been passed.
	const auto iPos = static_cast<int>((std::min)(u64Curr / m_ullThousands, static_cast<std::uint64_t>(m_iRange1000)));
	m_stProgBar.SetPos(iPos);

	constexpr auto uBInKB { 1024U };          //Bytes in KB.
	constexpr auto uBInMB { uBInKB * 1024U }; //Bytes in MB.
	constexpr auto uBInGB { uBInMB * 1024U }; //Bytes in GB.
	constexpr auto uTicksInSec = 1000U / m_uElapse;
	const auto u64Delta = (u64CurrRaw > m_ullPrev) ? (u64CurrRaw - m_ullPrev) : 0ULL;
	const auto u64SpeedBS = u64Delta * uTicksInSec;
	m_ullPrev = u64CurrRaw;

	std::wstring wstrDisplay;
	if (u64SpeedBS < uBInMB) { //Less than 1 MB/s.
		wstrDisplay = std::format(L"{} {} KB/s", m_wstrOperName, u64SpeedBS / uBInKB);
	}
	else if (u64SpeedBS < uBInGB) { //Less than 1 GB/s.
		wstrDisplay = std::format(L"{} {} MB/s", m_wstrOperName, u64SpeedBS / uBInMB);
	}
	else { //More than or equal to 1 GB/s.
		wstrDisplay = std::format(L"{} {:.2f} GB/s", m_wstrOperName, u64SpeedBS / static_cast<double>(uBInGB));
	}
	m_WndOper.SetWndText(wstrDisplay);

	if (const auto u64Count = m_atomCount.load(std::memory_order_relaxed); u64Count > 0) {
		m_WndCount.SetWndText(std::format(ut::GetLocale(), L"{} {:L}", m_wstrCountName, u64Count));
	}

	return TRUE;
}