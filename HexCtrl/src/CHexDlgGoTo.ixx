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
export module HEXCTRL:CHexDlgGoTo;

import :HexUtility;

namespace HEXCTRL::INTERNAL {
	class CHexDlgGoTo final {
	public:
		void CreateDlg()const;
		void DestroyDlg();
		void Initialize(IHexCtrl &HexCtrl, HINSTANCE hInstRes);
		[[nodiscard]] auto GetHWND()const -> HWND;
		[[nodiscard]] bool IsRepeatAvail()const;
		[[nodiscard]] bool PreTranslateMsg(MSG* pMsg);
		[[nodiscard]] auto ProcessMsg(const MSG& msg) -> INT_PTR;
		void Repeat(bool fFwd = true); //fFwd: true - forward, false - backward.
		void SetColorTheme(const HEXTHEMECOLORS* pTheme);
		void SetDlgProperties(std::uint64_t u64Flags);
		void ShowWindow(int iCmdShow);
	private:
		enum class EGoMode : std::uint8_t;
		[[nodiscard]] auto GetHexCtrl()const -> IHexCtrl*;
		[[nodiscard]] auto GetGoMode()const -> EGoMode;
		void GoTo(bool fForward);
		[[nodiscard]] bool IsNoEsc()const;
		void OnCancel();
		void OnOK();
		void UpdateComboMode();
		auto WMActivate(const MSG& msg) -> INT_PTR;
		auto WMClose() -> INT_PTR;
		auto WMCommand(const MSG& msg) -> INT_PTR;
		auto WMDestroy() -> INT_PTR;
		auto WMInitDialog(const MSG& msg) -> INT_PTR;
		auto WMMouseActivate(const MSG& msg) -> INT_PTR;
	private:
		HINSTANCE m_hInstRes { };
		GDIUT::CWnd m_Wnd;
		GDIUT::CWndCombo m_WndCmbMode;
		GDIUT::CColorTheming m_ColorTheme;
		IHexCtrl* m_pHexCtrl { };
		std::uint64_t m_u64Flags { }; //Data from SetDlgProperties.
		bool m_fRepeat { false }; //Is repeat available.
	};
}

using namespace HEXCTRL::INTERNAL;

enum class CHexDlgGoTo::EGoMode : std::uint8_t {
	MODE_OFFSET_FLAT, MODE_OFFSET_VIRTUAL, MODE_OFFSETFWD, MODE_OFFSETBACK, MODE_OFFSETEND,
	MODE_PAGE, MODE_PAGEFWD, MODE_PAGEBACK, MODE_PAGEEND
};

void CHexDlgGoTo::CreateDlg()const {
	//m_Wnd is set in the WMInitDialog().
	if (const auto hWnd = ::CreateDialogParamW(m_hInstRes, MAKEINTRESOURCEW(IDD_HEXCTRL_GOTO),
		m_pHexCtrl->GetHWND(), GDIUT::DlgProc<CHexDlgGoTo>, reinterpret_cast<LPARAM>(this));
		hWnd == nullptr) {
		ut::DBG_REPORT(L"CreateDialogParamW failed.");
	}
}

void CHexDlgGoTo::DestroyDlg() {
	if (m_Wnd.IsWindow()) {
		m_Wnd.DestroyWindow();
	}
}

void CHexDlgGoTo::Initialize(IHexCtrl &HexCtrl, HINSTANCE hInstRes) {
	m_pHexCtrl = &HexCtrl;
	m_hInstRes = hInstRes;
}

auto CHexDlgGoTo::GetHWND()const->HWND {
	return m_Wnd;
}

bool CHexDlgGoTo::IsRepeatAvail()const {
	return m_fRepeat;
}

bool CHexDlgGoTo::PreTranslateMsg(MSG* pMsg) {
	return !m_Wnd.IsNull() && m_Wnd.IsDlgMessage(pMsg);
}

auto CHexDlgGoTo::ProcessMsg(const MSG& msg)->INT_PTR {
	if (INT_PTR lRes { }; m_ColorTheme.ProcessMsg(msg, lRes)) {
		return lRes;
	}

	switch (msg.message) {
	case WM_ACTIVATE: return WMActivate(msg);
	case WM_CLOSE: return WMClose();
	case WM_COMMAND: return WMCommand(msg);
	case WM_DESTROY: return WMDestroy();
	case WM_INITDIALOG: return WMInitDialog(msg);
	case WM_MOUSEACTIVATE: return WMMouseActivate(msg);
	default:
		return 0;
	}
}

void CHexDlgGoTo::Repeat(bool fFwd) {
	if (!IsRepeatAvail()) {
		return;
	}

	GoTo(fFwd);
}

void CHexDlgGoTo::SetColorTheme(const HEXTHEMECOLORS* pTheme) {
	m_ColorTheme.Apply(m_Wnd, pTheme);
}

void CHexDlgGoTo::SetDlgProperties(std::uint64_t u64Flags) {
	m_u64Flags = u64Flags;
}

void CHexDlgGoTo::ShowWindow(int iCmdShow) {
	if (!m_Wnd.IsWindow()) {
		CreateDlg();
	}

	m_Wnd.ShowWindow(iCmdShow);
}


//Private methods.

auto CHexDlgGoTo::GetHexCtrl()const->IHexCtrl* {
	return m_pHexCtrl;
}

auto CHexDlgGoTo::GetGoMode()const->EGoMode {
	const auto iCurSel = m_WndCmbMode.GetCurSel();
	if (iCurSel == CB_ERR) {
		return EGoMode::MODE_OFFSET_FLAT;
	}

	const auto dwData = m_WndCmbMode.GetItemData(iCurSel);
	if (dwData == static_cast<DWORD_PTR>(CB_ERR)) {
		return EGoMode::MODE_OFFSET_FLAT;
	}

	return static_cast<EGoMode>(dwData);
}

void CHexDlgGoTo::GoTo(bool fForward) {
	m_fRepeat = false;
	const auto pHexCtrl = GetHexCtrl();

	if (!pHexCtrl->IsCreated() || !pHexCtrl->IsDataSet()) {
		return;
	}

	const auto wndEdit = m_Wnd.GetDlgItem(IDC_HEXCTRL_GOTO_EDIT_GOTO);
	if (wndEdit.IsWndTextEmpty()) {
		wndEdit.SetFocus();
		return;
	}

	const auto optGoTo = stn::StrToUInt64(wndEdit.GetWndText());
	if (!optGoTo) {
		::MessageBoxW(m_Wnd, L"Incorrect number", L"Error", MB_ICONERROR);
		wndEdit.SetFocus();
		wndEdit.SendMsg(EM_SETSEL, 0, -1);
		return;
	}

	const auto u64GoTo = *optGoTo;
	const auto u64OffsetCurr = pHexCtrl->GetCaretPos();
	const auto u64DataSize = pHexCtrl->GetDataSize();
	if (u64DataSize == 0 || u64OffsetCurr >= u64DataSize) {
		return;
	}

	const auto u64PageSize = pHexCtrl->GetPageSize();
	const auto u64PageRem = u64PageSize > 0 ? (u64DataSize % u64PageSize) : 0ULL;
	auto u64OffsetResult { 0ULL };

	auto lmbAddOffset = [&](std::uint64_t u64Delta) -> bool {
		if (u64Delta >= u64DataSize - u64OffsetCurr) {
			return false;
		}
		u64OffsetResult = u64OffsetCurr + u64Delta;
		return true;
		};

	auto lmbSubOffset = [&](std::uint64_t u64Delta) -> bool {
		if (u64Delta > u64OffsetCurr) {
			return false;
		}
		u64OffsetResult = u64OffsetCurr - u64Delta;
		return true;
		};

	using enum EGoMode;
	switch (GetGoMode()) {
	case MODE_OFFSET_VIRTUAL: {
		const auto optFlat = pHexCtrl->MapVirtualToFlat(u64GoTo); //Always use flat offset.
		if (!optFlat || *optFlat >= u64DataSize) {
			return;
		}
		u64OffsetResult = *optFlat;
		break;
	}
	case MODE_OFFSET_FLAT:
		if (u64GoTo >= u64DataSize) {
			return;
		}
		u64OffsetResult = u64GoTo;
		break;
	case MODE_OFFSETFWD:
		if (!(fForward ? lmbAddOffset(u64GoTo) : lmbSubOffset(u64GoTo))) {
			return;
		}
		break;
	case MODE_OFFSETBACK:
		if (!(fForward ? lmbSubOffset(u64GoTo) : lmbAddOffset(u64GoTo))) {
			return;
		}
		break;
	case MODE_OFFSETEND:
		if (u64GoTo >= u64DataSize) {
			return;
		}
		u64OffsetResult = u64DataSize - u64GoTo - 1;
		break;
	case MODE_PAGE:
		if (u64PageSize == 0 || u64GoTo > (u64DataSize - 1) / u64PageSize) {
			return;
		}
		u64OffsetResult = u64GoTo * u64PageSize;
		break;
	case MODE_PAGEFWD:
		if (u64PageSize == 0 || u64GoTo > u64DataSize / u64PageSize) {
			return;
		}
		if (!(fForward ? lmbAddOffset(u64GoTo * u64PageSize) : lmbSubOffset(u64GoTo * u64PageSize))) {
			return;
		}
		break;
	case MODE_PAGEBACK:
		if (u64PageSize == 0 || u64GoTo > u64DataSize / u64PageSize) {
			return;
		}
		if (!(fForward ? lmbSubOffset(u64GoTo * u64PageSize) : lmbAddOffset(u64GoTo * u64PageSize))) {
			return;
		}
		break;
	case MODE_PAGEEND: {
		if (u64PageSize == 0) {
			return;
		}
		const auto u64LastPageSize = u64PageRem > 0 ? u64PageRem : u64PageSize;
		if (u64LastPageSize > u64DataSize) {
			return;
		}
		const auto u64LastPageStart = u64DataSize - u64LastPageSize;
		if (u64GoTo > u64LastPageStart / u64PageSize) {
			return;
		}
		u64OffsetResult = u64LastPageStart - u64GoTo * u64PageSize;
		break;
	}
	default:
		return;
	}

	m_fRepeat = true;
	pHexCtrl->SetCaretPos(u64OffsetResult);
	if (!pHexCtrl->IsOffsetVisible(u64OffsetResult)) {
		pHexCtrl->GoToOffset(u64OffsetResult);
	}
}

bool CHexDlgGoTo::IsNoEsc()const {
	return (m_u64Flags & HEXCTRL_FLAG_DLG_NOESC) != 0;
}

void CHexDlgGoTo::OnCancel() {
	if (IsNoEsc()) //Not closing Dialog on Escape key.
		return;

	WMClose();
}

void CHexDlgGoTo::OnOK() {
	GoTo(true);
}

void CHexDlgGoTo::UpdateComboMode() {
	const auto pHexCtrl = GetHexCtrl();
	const bool fShowVirtual = pHexCtrl->IsVirtual() || pHexCtrl->GetBaseAddress() != 0;
	const bool fShowPages = pHexCtrl->GetPageSize() > 0;

	const auto ePrevMode = GetGoMode();
	bool fHasVirtual { false };
	bool fHasPages { false };
	const auto iCount = m_WndCmbMode.GetCount();
	for (int i = 0; i < iCount; ++i) {
		const auto eMode = static_cast<EGoMode>(m_WndCmbMode.GetItemData(i));
		if (eMode == EGoMode::MODE_OFFSET_VIRTUAL) {
			fHasVirtual = true;
		}
		if (eMode == EGoMode::MODE_PAGE) {
			fHasPages = true;
		}
	}

	if (iCount > 0 && fShowVirtual == fHasVirtual && fShowPages == fHasPages) {
		return;
	}

	using enum EGoMode;
	m_WndCmbMode.SetRedraw(false);
	m_WndCmbMode.ResetContent();

	const auto lmbAdd = [&](const wchar_t* pwszText, EGoMode eMode) {
		const auto iIdx = m_WndCmbMode.AddString(pwszText);
		m_WndCmbMode.SetItemData(iIdx, static_cast<DWORD_PTR>(eMode));
		if (eMode == ePrevMode) {
			m_WndCmbMode.SetCurSel(iIdx);
		}
		};

	lmbAdd(fShowVirtual ? L"Offset flat" : L"Offset", MODE_OFFSET_FLAT);
	if (fShowVirtual) {
		lmbAdd(L"Offset virtual", MODE_OFFSET_VIRTUAL);
	}
	lmbAdd(L"Offset forward from the current", MODE_OFFSETFWD);
	lmbAdd(L"Offset back from the current", MODE_OFFSETBACK);
	lmbAdd(L"Offset from the end", MODE_OFFSETEND);

	if (fShowPages) {
		lmbAdd(L"Page", MODE_PAGE);
		lmbAdd(L"Page forward from the current", MODE_PAGEFWD);
		lmbAdd(L"Page back from the current", MODE_PAGEBACK);
		lmbAdd(L"Page from the end", MODE_PAGEEND);
	}

	if (m_WndCmbMode.GetCurSel() == CB_ERR) {
		m_WndCmbMode.SetCurSel(0);
		m_fRepeat = false;
	}

	m_WndCmbMode.SetRedraw(true);
	m_WndCmbMode.RedrawWindow();
}

auto CHexDlgGoTo::WMActivate(const MSG& msg)->INT_PTR {
	if (const auto pHex = GetHexCtrl();
		pHex != nullptr && pHex->IsCreated() && pHex->IsDataSet() && LOWORD(msg.wParam) == WA_ACTIVE) {
		UpdateComboMode();
	}

	return 0;
}

auto CHexDlgGoTo::WMClose()->INT_PTR {
	ShowWindow(SW_HIDE);
	return TRUE;
}

auto CHexDlgGoTo::WMCommand(const MSG& msg)->INT_PTR {
	const auto uCtrlID = LOWORD(msg.wParam);
	switch (uCtrlID) {
	case IDOK:
		OnOK();
		break;
	case IDCANCEL:
		OnCancel();
		break;
	default:
		return FALSE;
	}
	return TRUE;
}

auto CHexDlgGoTo::WMDestroy()->INT_PTR {
	m_u64Flags = { };
	m_ColorTheme.Release();
	m_Wnd.Detach();
	m_fRepeat = false;

	return TRUE;
}

auto CHexDlgGoTo::WMInitDialog(const MSG& msg)->INT_PTR {
	using enum EGoMode;
	m_Wnd.Attach(msg.hwnd);
	m_WndCmbMode.Attach(m_Wnd.GetDlgItem(IDC_HEXCTRL_GOTO_COMBO_MODE));
	UpdateComboMode();

	if (const auto pTheme = m_ColorTheme.GetTheme(); pTheme != nullptr) {
		SetColorTheme(pTheme);
	}

	return TRUE;
}

auto CHexDlgGoTo::WMMouseActivate([[maybe_unused]] const MSG& msg)->INT_PTR {
	if (const auto pHex = GetHexCtrl(); pHex != nullptr && pHex->IsCreated() && pHex->IsDataSet()) {
		UpdateComboMode();
	}

	return MA_ACTIVATE;
}