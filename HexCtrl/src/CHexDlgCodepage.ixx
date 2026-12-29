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
#include <format>
#include <string>
#include <vector>
export module HEXCTRL:CHexDlgCodepage;

import :HexUtility;

namespace HEXCTRL::INTERNAL {
	class CHexDlgCodepage final : LISTEX::IListExVirtual {
	public:
		void AddCP(std::wstring_view wsv);
		void CreateDlg()const;
		void DestroyDlg();
		[[nodiscard]] auto GetHWND()const -> HWND;
		void Initialize(IHexCtrl &HexCtrl, HINSTANCE hInstRes);
		[[nodiscard]] bool PreTranslateMsg(MSG* pMsg);
		[[nodiscard]] auto ProcessMsg(const MSG& msg) -> INT_PTR;
		void SetColorTheme(const HEXTHEMECOLORS* pTheme);
		void SetDlgProperties(std::uint64_t u64Flags);
		void ShowWindow(int iCmdShow);
	private:
		void EnumCodePages();
		[[nodiscard]] auto GetHexCtrl()const -> IHexCtrl*;
		[[nodiscard]] bool IsNoEsc()const;
		void OnCancel();
		auto OnListExGetColors(HWND hWnd, int iItem, int iSubItem) -> std::optional<LISTEX::LISTEXCOLOR> override;
		void UpdateListSelection(bool fEnsureVisible = true);
		auto WMActivate(const MSG& msg) -> INT_PTR;
		auto WMClose() -> INT_PTR;
		auto WMCommand(const MSG& msg) -> INT_PTR;
		auto WMDestroy() -> INT_PTR;
		auto WMDPIChanged(const MSG& msg) -> INT_PTR;
		auto WMGetDPIScaledSize(const MSG& msg) -> INT_PTR;
		auto WMInitDialog(const MSG& msg) -> INT_PTR;
		auto WMMouseActivate(const MSG& msg) -> INT_PTR;
		auto WMNotify(const MSG& msg) -> INT_PTR;
		void WMNotifyListColumnClick();
		void WMNotifyListGetColor(NMHDR* pNMHDR);
		void WMNotifyListGetDispInfo(NMHDR* pNMHDR);
		void WMNotifyListItemChanged(NMHDR* pNMHDR);
		void WMNotifyListLinkClick(NMHDR* pNMHDR);
	private:
		struct CODEPAGE {
			int iCPID { };
			std::wstring wstrName;
			UINT uMaxChars { };
		};
		HINSTANCE m_hInstRes { };
		GDIUT::CWnd m_Wnd;
		GDIUT::CDynLayout m_DynLayout;
		GDIUT::CColorTheming m_ColorTheme;
		LISTEX::CListEx m_ListEx;
		std::vector<CODEPAGE> m_vecCodePage;
		IHexCtrl* m_pHexCtrl { };
		std::uint64_t m_u64Flags { }; //Data from SetDlgProperties.
	};
}

using namespace HEXCTRL::INTERNAL;

void CHexDlgCodepage::AddCP(std::wstring_view wsv) {
	if (const auto optCPID = stn::StrToUInt32(wsv); optCPID) {
		if (CPINFOEXW stCP; ::GetCPInfoExW(*optCPID, 0, &stCP) != FALSE) {
			m_vecCodePage.emplace_back(static_cast<int>(*optCPID), stCP.CodePageName, stCP.MaxCharSize);
		}
	}
}

void CHexDlgCodepage::CreateDlg()const {
	//m_Wnd is set in the WMInitDialog().
	if (const auto hWnd = ::CreateDialogParamW(m_hInstRes, MAKEINTRESOURCEW(IDD_HEXCTRL_CODEPAGE),
		GetHexCtrl()->GetHWND(), GDIUT::DlgProc<CHexDlgCodepage>, reinterpret_cast<LPARAM>(this));
		hWnd == nullptr) {
		ut::DBG_REPORT(L"CreateDialogParamW failed.");
	}
}

void CHexDlgCodepage::DestroyDlg() {
	if (m_Wnd.IsWindow()) {
		m_Wnd.DestroyWindow();
	}
}

auto CHexDlgCodepage::GetHWND()const->HWND {
	return m_Wnd;
}

void CHexDlgCodepage::Initialize(IHexCtrl &HexCtrl, HINSTANCE hInstRes) {
	m_pHexCtrl = &HexCtrl;
	m_hInstRes = hInstRes;
}

bool CHexDlgCodepage::PreTranslateMsg(MSG* pMsg) {
	return !m_Wnd.IsNull() && m_Wnd.IsDlgMessage(pMsg);
}

auto CHexDlgCodepage::ProcessMsg(const MSG& msg)->INT_PTR {
	if (INT_PTR lRes { }; m_ColorTheme.ProcessMsg(msg, lRes)) {
		return lRes;
	}

	switch (msg.message) {
	case WM_ACTIVATE: return WMActivate(msg);
	case WM_CLOSE: return WMClose();
	case WM_COMMAND: return WMCommand(msg);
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

void CHexDlgCodepage::SetColorTheme(const HEXTHEMECOLORS* pTheme) {
	m_ColorTheme.Apply(m_Wnd, pTheme);

	if (m_ListEx.IsCreated()) {
		m_ListEx.SetColors(GDIUT::CColorTheming::GetListExColors(pTheme));
		::SetWindowTheme(m_ListEx, pTheme != nullptr ? pTheme->pwszThemeExplorer : nullptr, nullptr);
	}
}

void CHexDlgCodepage::SetDlgProperties(std::uint64_t u64Flags) {
	m_u64Flags = u64Flags;
}

void CHexDlgCodepage::ShowWindow(int iCmdShow) {
	if (!m_Wnd.IsWindow()) {
		CreateDlg();
	}

	m_Wnd.ShowWindow(iCmdShow);
}


//Private methods.

void CHexDlgCodepage::EnumCodePages() {
	static thread_local CHexDlgCodepage* pThis { };
	if (pThis != nullptr) {
		return;
	}
	pThis = this;
	::EnumSystemCodePagesW([](LPWSTR pwszCP) -> BOOL {
		if (pThis != nullptr && pwszCP != nullptr) {
			pThis->AddCP(pwszCP);
		}
		return TRUE; }, CP_INSTALLED);
	pThis = nullptr;
}

auto CHexDlgCodepage::GetHexCtrl()const->IHexCtrl* {
	return m_pHexCtrl;
}

bool CHexDlgCodepage::IsNoEsc()const {
	return (m_u64Flags & HEXCTRL_FLAG_DLG_NOESC) != 0;
}

void CHexDlgCodepage::OnCancel() {
	if (IsNoEsc()) //Not closing Dialog on Escape key.
		return;

	WMClose();
}

auto CHexDlgCodepage::OnListExGetColors(HWND hWnd, int iItem, [[maybe_unused]] int iSubItem)->std::optional<LISTEX::LISTEXCOLOR> {
	if (iItem > 1 || hWnd != m_ListEx || static_cast<std::size_t>(iItem) >= m_vecCodePage.size()) {
		return std::nullopt;
	}

	if (const auto pTheme = m_ColorTheme.GetTheme(); pTheme != nullptr) {
		return LISTEX::LISTEXCOLOR { .clrBk { pTheme->clrCPListPinnedBk }, .clrText { pTheme->clrCPListPinnedText } };
	}

	return LISTEX::LISTEXCOLOR { .clrBk { RGB(245, 245, 245) }, .clrText { RGB(0, 0, 0) } };
}

void CHexDlgCodepage::UpdateListSelection(bool fEnsureVisible) {
	m_ListEx.SetItemState(-1, 0, LVIS_SELECTED);
	if (const auto it = std::ranges::find_if(m_vecCodePage, [this](const CODEPAGE& cp) {
		return cp.iCPID == GetHexCtrl()->GetCodepage(); });
		it != m_vecCodePage.end()) {
		const auto iItem = static_cast<int>(std::distance(m_vecCodePage.begin(), it));
		m_ListEx.SetItemState(iItem, LVIS_SELECTED, LVIS_SELECTED);
		if (fEnsureVisible) {
			m_ListEx.EnsureVisible(iItem, FALSE);
		}
	}
}

auto CHexDlgCodepage::WMActivate(const MSG& msg)->INT_PTR {
	if (const auto pHex = GetHexCtrl();
		pHex != nullptr && pHex->IsCreated() && pHex->IsDataSet() && LOWORD(msg.wParam) == WA_ACTIVE) {
		UpdateListSelection();
	}

	return 0;
}

auto CHexDlgCodepage::WMClose()->INT_PTR {
	ShowWindow(SW_HIDE);
	return TRUE;
}

auto CHexDlgCodepage::WMCommand(const MSG& msg)->INT_PTR {
	const auto uCtrlID = LOWORD(msg.wParam);
	switch (uCtrlID) {
	case IDCANCEL: OnCancel(); break;
	default:
		return FALSE;
	}
	return TRUE;
}

auto CHexDlgCodepage::WMDestroy()->INT_PTR {
	m_vecCodePage.clear();
	m_u64Flags = { };
	m_DynLayout.Uninitialize();
	m_ColorTheme.Release();
	m_Wnd.Detach();

	return TRUE;
}

auto CHexDlgCodepage::WMDPIChanged([[maybe_unused]] const MSG& msg)->INT_PTR {
	m_DynLayout.Enable(true);
	return 0;
}

auto CHexDlgCodepage::WMGetDPIScaledSize([[maybe_unused]] const MSG& msg)->INT_PTR {
	//This message is sent to top-level windows with a DPI_AWARENESS_CONTEXT
	//of Per Monitor v2 before a WM_DPICHANGED message is sent.
	//We use it to temporarily disable all dynamic layout resizes,
	//to re-enable it later in the WM_DPICHANGED handler.

	m_DynLayout.Enable(false);
	return 0;
}

auto CHexDlgCodepage::WMInitDialog(const MSG& msg)->INT_PTR {
	m_Wnd.Attach(msg.hwnd);
	m_ListEx.Create({ .hWndParent { m_Wnd }, .pVirtual { this }, .uID { IDC_HEXCTRL_CODEPAGE_LIST }, .flSizeFontList { 10.F },
		.flSizeFontHdr { 9.F }, .fDialogCtrl { true }, .fSortable { true }, .fLinks { true } });
	m_ListEx.SetExtendedStyle(LVS_EX_HEADERDRAGDROP | LVS_EX_FULLROWSELECT);
	const auto flDPIScale = GDIUT::GetDPIScaleForHWND(m_ListEx);
	m_ListEx.InsertColumn(0, L"Code page", LVCFMT_LEFT, std::lround(80 * flDPIScale));
	m_ListEx.InsertColumn(1, L"Name", LVCFMT_LEFT, std::lround(280 * flDPIScale));
	m_ListEx.InsertColumn(2, L"Max chars", LVCFMT_LEFT, std::lround(80 * flDPIScale));

	m_vecCodePage.emplace_back(-1, L"<link=\"https://en.wikipedia.org/wiki/ASCII\">ASCII 7-bit</link> (default)", 1);
	m_vecCodePage.emplace_back(0, L"Windows Internal UTF-16 (wchar_t)", 4);
	EnumCodePages();
	m_ListEx.SetItemCountEx(static_cast<int>(m_vecCodePage.size()), LVSICF_NOSCROLL);

	m_DynLayout.Initialize(m_Wnd);
	m_DynLayout.AddItem(IDC_HEXCTRL_CODEPAGE_LIST, GDIUT::CDynLayout::MoveNone(), GDIUT::CDynLayout::SizeHorzAndVert(100, 100));
	m_DynLayout.Enable(true);

	if (const auto pTheme = m_ColorTheme.GetTheme(); pTheme != nullptr) {
		SetColorTheme(pTheme);
	}

	UpdateListSelection();

	return TRUE;
}

auto CHexDlgCodepage::WMMouseActivate([[maybe_unused]] const MSG& msg)->INT_PTR {
	return MA_ACTIVATE;
}

auto CHexDlgCodepage::WMNotify(const MSG& msg)->INT_PTR {
	const auto pNMHDR = reinterpret_cast<NMHDR*>(msg.lParam);
	if (pNMHDR->idFrom == IDC_HEXCTRL_CODEPAGE_LIST) {
		switch (pNMHDR->code) {
		case LVN_COLUMNCLICK: WMNotifyListColumnClick(); return TRUE;
		case LVN_GETDISPINFOW: WMNotifyListGetDispInfo(pNMHDR); return TRUE;
		case LVN_ITEMCHANGED: WMNotifyListItemChanged(pNMHDR); return TRUE;
		case LISTEX::LISTEX_MSG_LINKCLICK: WMNotifyListLinkClick(pNMHDR); return TRUE;
		default: break;
		}
	}

	return FALSE;
}

void CHexDlgCodepage::WMNotifyListGetDispInfo(NMHDR* pNMHDR) {
	const auto pDispInfo = reinterpret_cast<NMLVDISPINFOW*>(pNMHDR);
	const auto pItem = &pDispInfo->item;
	if ((pItem->mask & LVIF_TEXT) == 0 || pItem->pszText == nullptr || pItem->cchTextMax <= 0)
		return;

	if (pItem->iItem < 0 || static_cast<std::size_t>(pItem->iItem) >= m_vecCodePage.size())
		return;

	const auto& cp = m_vecCodePage[static_cast<std::size_t>(pItem->iItem)];
	const auto cchMax = static_cast<std::size_t>(pItem->cchTextMax - 1);

	switch (pItem->iSubItem) {
	case 0: //Code page ID.
		*std::format_to_n(pItem->pszText, cchMax, L"{}", cp.iCPID).out = L'\0';
		break;
	case 1: //Name.
		pItem->pszText = const_cast<LPWSTR>(cp.wstrName.data());
		break;
	case 2: //Max chars.
		*std::format_to_n(pItem->pszText, cchMax, L"{}", cp.uMaxChars).out = L'\0';
		break;
	default:
		break;
	}
}

void CHexDlgCodepage::WMNotifyListItemChanged(NMHDR* pNMHDR) {
	const auto pLV = reinterpret_cast<LPNMLISTVIEW>(pNMHDR);
	if (pLV->iItem < 0 || static_cast<std::size_t>(pLV->iItem) >= m_vecCodePage.size())
		return;

	if (pLV->iSubItem != -1 && (pLV->uNewState & LVIS_SELECTED) != 0) {
		if (const auto pHex = GetHexCtrl(); pHex != nullptr) {
			pHex->SetCodepage(m_vecCodePage[static_cast<std::size_t>(pLV->iItem)].iCPID);
		}
	}
}

void CHexDlgCodepage::WMNotifyListLinkClick(NMHDR* pNMHDR) {
	const auto pLLI = reinterpret_cast<LISTEX::PLISTEXLINKINFO>(pNMHDR);
	::ShellExecuteW(nullptr, L"open", pLLI->wstrLinkText.data(), nullptr, nullptr, SW_SHOWNORMAL);
}

void CHexDlgCodepage::WMNotifyListColumnClick() {
	if (m_vecCodePage.size() <= 2) {
		return;
	}

	const auto iColumn = m_ListEx.GetSortColumn();
	const auto fAscending = m_ListEx.GetSortAscending();
	std::sort(m_vecCodePage.begin() + 2, m_vecCodePage.end(),
		[iColumn, fAscending](const CODEPAGE& st1, const CODEPAGE& st2) {
			int iCompare { };
			switch (iColumn) {
			case 0: //CP ID.
				iCompare = st1.iCPID != st2.iCPID ? (st1.iCPID < st2.iCPID ? -1 : 1) : 0;
				break;
			case 1: //CP name.
				iCompare = st1.wstrName.compare(st2.wstrName);
				break;
			case 2: //Max chars.
				iCompare = st1.uMaxChars != st2.uMaxChars ? (st1.uMaxChars < st2.uMaxChars ? -1 : 1) : 0;
				break;
			default:
				break;
			}

			return fAscending ? iCompare < 0 : iCompare > 0;
	});

	if (::IsWindow(m_ListEx.GetHWND())) {
		UpdateListSelection(false);
		m_ListEx.RedrawWindow();
	}
}