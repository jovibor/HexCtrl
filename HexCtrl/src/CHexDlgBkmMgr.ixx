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
#include <numeric>
#include <ranges>
#include <string>
#include <vector>
export module HEXCTRL:CHexDlgBkmMgr;

import :HexUtility;

namespace HEXCTRL::INTERNAL {
	class CHexDlgBkmMgr final : public IHexBookmarks, LISTEX::IListExVirtual {
	public:
		auto AddBkm(const HEXBKM& bkm) -> std::uint64_t override;
		void CreateDlg()const;
		void DestroyDlg();
		[[nodiscard]] auto GetAllBkms()const -> SpanCHexBkm override;
		[[nodiscard]] auto GetByID(std::uint64_t u64ID)const -> PCHEXBKM override;
		[[nodiscard]] auto GetByIndex(std::uint64_t u64Index)const -> PCHEXBKM override;
		[[nodiscard]] auto GetCount()const -> std::uint64_t override;
		[[nodiscard]] auto GetCurrent()const -> std::uint64_t;
		[[nodiscard]] auto GetDlgItemHandle(EHexDlgItem eItem)const -> HWND;
		[[nodiscard]] auto GetHWND()const -> HWND;
		void GoBookmark(std::uint64_t u64Index);
		void GoNext();
		void GoPrev();
		[[nodiscard]] bool HasBkmAtOffset(std::uint64_t u64Offset)const;
		[[nodiscard]] bool HasBookmarks()const;
		[[nodiscard]] auto HitTest(std::uint64_t u64Offset)const -> PCHEXBKM override;
		void Initialize(IHexCtrl &HexCtrl, HINSTANCE hInstRes);
		[[nodiscard]] bool IsShowTooltips()const;
		[[nodiscard]] bool IsVirtual()const;
		[[nodiscard]] bool PreTranslateMsg(MSG* pMsg);
		[[nodiscard]] auto ProcessMsg(const MSG& msg) -> INT_PTR;
		void RemoveAll()override;
		void RemoveByID(std::uint64_t u64ID)override;
		void RemoveByOffset(std::uint64_t u64Offset);
		void SetColorTheme(const HEXTHEMECOLORS* pTheme);
		void SetDlgProperties(std::uint64_t u64Flags);
		void SetVirtualBkm(IHexVirtBookmarks* pVirtBkm)override;
		void ShowWindow(int iCmdShow);
		void UpdateBkm(const HEXBKM& bkm)override;
	private:
		enum class EMenuID : std::uint16_t;
		[[nodiscard]] auto GetHexCtrl()const -> IHexCtrl*;
		[[nodiscard]] bool IsNoEsc()const;
		[[nodiscard]] bool IsShowAsHex()const;
		void OnCancel();
		void OnCheckHex();
		auto OnListExGetColors(HWND hWnd, int iItem, int iSubItem) -> std::optional<LISTEX::LISTEXCOLOR> override;
		void RedrawHexCtrl();
		void RemoveBkmByID(std::uint64_t u64ID);
		void UpdateListCount(bool fPreserveSelected = false);
		auto WMClose() -> INT_PTR;
		auto WMCommand(const MSG& msg) -> INT_PTR;
		auto WMDestroy() -> INT_PTR;
		auto WMDPIChanged(const MSG& msg) -> INT_PTR;
		auto WMGetDPIScaledSize(const MSG& msg) -> INT_PTR;
		auto WMInitDialog(const MSG& msg) -> INT_PTR;
		auto WMNotify(const MSG& msg) -> INT_PTR;
		void WMNotifyListColumnClick();
		void WMNotifyListDblClick(NMHDR* pNMHDR);
		void WMNotifyListGetDispInfo(NMHDR* pNMHDR);
		void WMNotifyListItemChanged(NMHDR* pNMHDR);
		void WMNotifyListRClick(NMHDR* pNMHDR);
		void WMNotifyListSetData(NMHDR* pNMHDR);
		[[nodiscard]] static auto GetBkmSize(const HEXBKM& bkm) -> std::uint64_t;
		[[nodiscard]] static bool IsOffsetInBkm(const HEXBKM& bkm, std::uint64_t u64Offset);
	private:
		HINSTANCE m_hInstRes { };
		GDIUT::CWnd m_Wnd;
		GDIUT::CWndBtn m_WndBtnHex; //Check-box "Hex numbers".
		GDIUT::CWndBtn m_WndBtnTT;  //Check-box "Show tooltips".
		GDIUT::CMenu m_menuList;
		GDIUT::CDynLayout m_DynLayout;
		GDIUT::CColorTheming m_ColorTheme;
		std::vector<HEXBKM> m_vecBookmarks; //Bookmarks data.
		LISTEX::CListEx m_ListEx;
		IHexCtrl* m_pHexCtrl { };
		IHexVirtBookmarks* m_pVirtBkm { };
		std::uint64_t m_u64NextBkmID { 1 }; //Internal index of newly added bookmarks.
		std::uint64_t m_u64IndexCurr { };   //Current bookmark's position index, to move next/prev.
		std::uint64_t m_u64Flags { };       //Data from SetDlgProperties.
		bool m_fListProtectFlag { };        //True when a list item is selected by the SetItemState.
	};
}

using namespace HEXCTRL::INTERNAL;

enum class CHexDlgBkmMgr::EMenuID : std::uint16_t {
	IDM_BKMMGR_REMOVE = 0x8001, IDM_BKMMGR_REMOVEALL
};

auto CHexDlgBkmMgr::AddBkm(const HEXBKM& bkm)->std::uint64_t {
	std::uint64_t u64ID;
	if (IsVirtual()) {
		u64ID = m_pVirtBkm->OnHexBkmAdd(m_pHexCtrl->GetHWND(), bkm);
	}
	else {
		u64ID = m_u64NextBkmID++;
		m_vecBookmarks.emplace_back(bkm.vecSpan, bkm.wstrDesc, u64ID, bkm.ullData, bkm.stClr);
	}

	UpdateListCount(true);

	return u64ID;
}

void CHexDlgBkmMgr::CreateDlg()const {
	//m_Wnd is set in the WMInitDialog().
	if (const auto hWnd = ::CreateDialogParamW(m_hInstRes, MAKEINTRESOURCEW(IDD_HEXCTRL_BKMMGR),
		m_pHexCtrl->GetHWND(), GDIUT::DlgProc<CHexDlgBkmMgr>, reinterpret_cast<LPARAM>(this));
		hWnd == nullptr) {
		ut::DBG_REPORT(L"CreateDialogParamW failed.");
	}
}

void CHexDlgBkmMgr::DestroyDlg() {
	if (m_Wnd.IsWindow()) {
		m_Wnd.DestroyWindow();
	}
}

auto CHexDlgBkmMgr::GetAllBkms()const->SpanCHexBkm {
	if (IsVirtual()) {
		return { };
	}

	return m_vecBookmarks;
}

auto CHexDlgBkmMgr::GetByID(std::uint64_t u64ID)const->PCHEXBKM {
	if (IsVirtual()) {
		return m_pVirtBkm->OnHexBkmGetByID(m_pHexCtrl->GetHWND(), u64ID);
	}

	if (const auto it = std::ranges::find(m_vecBookmarks, u64ID, &HEXBKM::ullID); it != m_vecBookmarks.end()) {
		return  &*it;
	}

	return { };
}

auto CHexDlgBkmMgr::GetByIndex(std::uint64_t u64Index)const->PCHEXBKM {
	if (IsVirtual()) {
		return m_pVirtBkm->OnHexBkmGetByIndex(m_pHexCtrl->GetHWND(), u64Index);
	}

	if (u64Index < m_vecBookmarks.size()) {
		return &m_vecBookmarks[static_cast<std::size_t>(u64Index)];
	}

	return { };
}

auto CHexDlgBkmMgr::GetCount()const->std::uint64_t {
	return IsVirtual() ? m_pVirtBkm->OnHexBkmGetCount(m_pHexCtrl->GetHWND()) : m_vecBookmarks.size();
}

auto CHexDlgBkmMgr::GetCurrent()const->std::uint64_t {
	return m_u64IndexCurr;
}

auto CHexDlgBkmMgr::GetDlgItemHandle(EHexDlgItem eItem)const->HWND {
	if (!m_Wnd.IsWindow()) {
		return { };
	}

	using enum EHexDlgItem;
	switch (eItem) {
	case BKMMGR_CHK_HEX:
		return m_WndBtnHex;
	case BKMMGR_CHK_TT:
		return m_WndBtnTT;
	default:
		return { };
	}
}

auto CHexDlgBkmMgr::GetHWND()const->HWND {
	return m_Wnd;
}

void CHexDlgBkmMgr::GoBookmark(std::uint64_t u64Index) {
	if (m_pHexCtrl == nullptr || !m_pHexCtrl->IsDataSet()) {
		return;
	}

	if (const auto pBkm = GetByIndex(u64Index); pBkm != nullptr && !pBkm->vecSpan.empty()) {
		m_u64IndexCurr = u64Index;
		const auto u64Offset = pBkm->vecSpan.front().ullOffset;
		m_pHexCtrl->SetCaretPos(u64Offset);
		if (!m_pHexCtrl->IsOffsetVisible(u64Offset)) {
			m_pHexCtrl->GoToOffset(u64Offset);
		}
	}
}

void CHexDlgBkmMgr::GoNext() {
	const auto u64Count = GetCount();
	if (u64Count == 0) { return; }

	const auto u64Next = (m_u64IndexCurr + 1 >= u64Count) ? 0 : m_u64IndexCurr + 1;
	GoBookmark(u64Next);
}

void CHexDlgBkmMgr::GoPrev() {
	const auto u64Count = GetCount();
	if (u64Count == 0) {
		return;
	}

	const auto u64Prev = (m_u64IndexCurr == 0 || m_u64IndexCurr >= u64Count) ? u64Count - 1 : m_u64IndexCurr - 1;
	GoBookmark(u64Prev);
}

bool CHexDlgBkmMgr::HasBkmAtOffset(std::uint64_t u64Offset)const {
	return HitTest(u64Offset) != nullptr;
}

bool CHexDlgBkmMgr::HasBookmarks()const {
	return GetCount() > 0;
}

auto CHexDlgBkmMgr::HitTest(std::uint64_t u64Offset)const->PCHEXBKM {
	if (IsVirtual()) {
		return m_pVirtBkm->OnHexBkmHitTest(m_pHexCtrl->GetHWND(), u64Offset);
	}

	const auto revView = std::views::reverse(m_vecBookmarks);
	if (const auto it = std::ranges::find_if(revView,
		[u64Offset](const HEXBKM& bkm) { return IsOffsetInBkm(bkm, u64Offset); }); it != revView.end()) {
		return &*it;
	}

	return { };
}

void CHexDlgBkmMgr::Initialize(IHexCtrl &HexCtrl, HINSTANCE hInstRes) {
	m_pHexCtrl = &HexCtrl;
	m_hInstRes = hInstRes;
}

bool CHexDlgBkmMgr::IsShowTooltips()const {
	return m_WndBtnTT.IsWindow() && m_WndBtnTT.IsChecked();
}

bool CHexDlgBkmMgr::IsVirtual()const {
	return m_pVirtBkm != nullptr;
}

bool CHexDlgBkmMgr::PreTranslateMsg(MSG* pMsg) {
	return !m_Wnd.IsNull() && m_Wnd.IsDlgMessage(pMsg);
}

auto CHexDlgBkmMgr::ProcessMsg(const MSG& msg)->INT_PTR {
	if (INT_PTR lRes { }; m_ColorTheme.ProcessMsg(msg, lRes)) {
		return lRes;
	}

	switch (msg.message) {
	case WM_CLOSE: return WMClose();
	case WM_COMMAND: return WMCommand(msg);
	case WM_DESTROY: return WMDestroy();
	case WM_DPICHANGED: return WMDPIChanged(msg);
	case WM_GETDPISCALEDSIZE: return WMGetDPIScaledSize(msg);
	case WM_INITDIALOG: return WMInitDialog(msg);
	case WM_NOTIFY: return WMNotify(msg);
	default:
		return 0;
	}
}

void CHexDlgBkmMgr::RemoveAll() {
	if (IsVirtual()) {
		m_pVirtBkm->OnHexBkmRemoveAll(m_pHexCtrl->GetHWND());
	}
	else {
		m_vecBookmarks.clear();
		m_u64NextBkmID = 1;
		m_u64IndexCurr = 0;
	}

	UpdateListCount();
}

void CHexDlgBkmMgr::RemoveByID(std::uint64_t u64ID) {
	if (IsVirtual()) {
		m_pVirtBkm->OnHexBkmRemoveByID(m_pHexCtrl->GetHWND(), u64ID);
	}
	else {
		RemoveBkmByID(u64ID);
	}

	UpdateListCount();
}

void CHexDlgBkmMgr::RemoveByOffset(std::uint64_t u64Offset) {
	if (IsVirtual()) {
		if (const auto pBkm = m_pVirtBkm->OnHexBkmHitTest(m_pHexCtrl->GetHWND(), u64Offset); pBkm != nullptr) {
			m_pVirtBkm->OnHexBkmRemoveByID(m_pHexCtrl->GetHWND(), pBkm->ullID);
		}
	}
	else {
		if (m_vecBookmarks.empty())
			return;

		//Searching from the end to remove last added bookmark, if there are more than one at the u64Offset.
		const auto revView = std::views::reverse(m_vecBookmarks);
		if (const auto it = std::ranges::find_if(revView,
			[u64Offset](const HEXBKM& bkm) { return IsOffsetInBkm(bkm, u64Offset); }); it != revView.end()) {
			RemoveBkmByID(it->ullID);
		}
	}

	UpdateListCount();
}

void CHexDlgBkmMgr::SetColorTheme(const HEXTHEMECOLORS* pTheme) {
	m_ColorTheme.Apply(m_Wnd, pTheme);

	if (m_ListEx.IsCreated()) {
		m_ListEx.SetColors(GDIUT::CColorTheming::GetListExColors(pTheme));
		::SetWindowTheme(m_ListEx, pTheme != nullptr ? pTheme->pwszThemeExplorer : nullptr, nullptr);
	}
}

void CHexDlgBkmMgr::SetDlgProperties(std::uint64_t u64Flags) {
	m_u64Flags = u64Flags;
}

void CHexDlgBkmMgr::SetVirtualBkm(IHexVirtBookmarks* pVirtBkm) {
	m_pVirtBkm = pVirtBkm;
	UpdateListCount();
}

void CHexDlgBkmMgr::ShowWindow(int iCmdShow) {
	if (!m_Wnd.IsWindow()) {
		CreateDlg();
	}

	m_Wnd.ShowWindow(iCmdShow);
}

void CHexDlgBkmMgr::UpdateBkm(const HEXBKM& bkm) {
	if (IsVirtual()) {
		m_pVirtBkm->OnHexBkmUpdate(m_pHexCtrl->GetHWND(), bkm);
	}
	else {
		if (const auto it = std::ranges::find(m_vecBookmarks, bkm.ullID, &HEXBKM::ullID); it != m_vecBookmarks.end()) {
			*it = bkm;
		}
		else {
			ut::DBG_REPORT(L"Bookmark ID not found in UpdateBkm().");
			return;
		}
	}

	UpdateListCount(true);
	RedrawHexCtrl();
}


//Private methods.

auto CHexDlgBkmMgr::GetHexCtrl()const->IHexCtrl* {
	return m_pHexCtrl;
}

bool CHexDlgBkmMgr::IsNoEsc()const {
	return (m_u64Flags & HEXCTRL_FLAG_DLG_NOESC) != 0;
}

bool CHexDlgBkmMgr::IsShowAsHex()const {
	return m_WndBtnHex.IsWindow() && m_WndBtnHex.IsChecked();
}

void CHexDlgBkmMgr::OnCancel() {
	if (IsNoEsc()) //Not closing Dialog on Escape key.
		return;

	WMClose();
}

void CHexDlgBkmMgr::OnCheckHex() {
	m_ListEx.RedrawWindow();
}

auto CHexDlgBkmMgr::OnListExGetColors(HWND hWnd, int iItem, int iSubItem)->std::optional<LISTEX::LISTEXCOLOR> {
	if (iItem < 0 || hWnd != m_ListEx) {
		return std::nullopt;
	}

	switch (iSubItem) {
	case 4: //Bk color.
		if (const auto pBkm = GetByIndex(iItem); pBkm != nullptr) {
			return LISTEX::LISTEXCOLOR { .clrBk { pBkm->stClr.clrBk } };
		}
		break;
	case 5: //Text color.
		if (const auto pBkm = GetByIndex(iItem); pBkm != nullptr) {
			return LISTEX::LISTEXCOLOR { .clrBk { pBkm->stClr.clrText } };
		}
		break;
	default:
		break;
	}

	return std::nullopt;
}

void CHexDlgBkmMgr::RedrawHexCtrl() {
	if (m_pHexCtrl != nullptr && m_pHexCtrl->IsDataSet()) {
		m_pHexCtrl->Redraw();
	}
}

void CHexDlgBkmMgr::RemoveBkmByID(std::uint64_t u64ID) {
	if (const auto it = std::ranges::find(m_vecBookmarks, u64ID, &HEXBKM::ullID); it != m_vecBookmarks.end()) {
		m_vecBookmarks.erase(it);
	}
}

void CHexDlgBkmMgr::UpdateListCount(bool fPreserveSelected) {
	if (!m_Wnd.IsWindow()) {
		return;
	}

	const auto u64Count = GetCount();
	m_ListEx.SetItemCountEx(static_cast<int>(u64Count), LVSICF_NOSCROLL);

	if (fPreserveSelected) {
		if (u64Count > 0) {
			const auto iCurrent = static_cast<int>((std::min)(GetCurrent(), u64Count - 1));
			m_fListProtectFlag = true;
			m_ListEx.SetItemState(iCurrent, LVIS_SELECTED, LVIS_SELECTED);
			m_ListEx.EnsureVisible(iCurrent, FALSE);
			m_fListProtectFlag = false;
		}
	}
	else {
		m_ListEx.SetItemState(-1, 0, LVIS_SELECTED);
	}
}

auto CHexDlgBkmMgr::WMClose()->INT_PTR {
	ShowWindow(SW_HIDE);
	return TRUE;
}

auto CHexDlgBkmMgr::WMCommand(const MSG& msg) -> INT_PTR {
	const auto uCtrlID = LOWORD(msg.wParam); //Control ID or menu ID.
	const auto uCode = HIWORD(msg.wParam);   //Control code, zero for menu.
	const auto hWndCtrl = reinterpret_cast<HWND>(msg.lParam); //Control HWND, zero for menu.

	//IDOK and IDCANCEL don't have HWND in lParam, if send as result of
	//IsDialogMessage and no button with such ID presents in the dialog.
	if (hWndCtrl != nullptr || uCtrlID == IDOK || uCtrlID == IDCANCEL) { //Notifications from controls.
		if (uCode != BN_CLICKED) { return FALSE; }
		switch (uCtrlID) {
		case IDCANCEL: OnCancel(); break;
		case IDC_HEXCTRL_BKMMGR_CHK_HEX: OnCheckHex(); break;
		default: return FALSE;
		}
	}
	else {
		switch (static_cast<EMenuID>(uCtrlID)) {
		case EMenuID::IDM_BKMMGR_REMOVE: {
			const auto uSelCount = m_ListEx.GetSelectedCount();
			std::vector<int> vecIndex;
			vecIndex.reserve(uSelCount);
			int iItem { -1 };
			for (auto i = 0UL; i < uSelCount; ++i) {
				iItem = m_ListEx.GetNextItem(iItem, LVNI_SELECTED);
				vecIndex.emplace_back(iItem);
			}

			for (const auto iIndexBkm : std::views::reverse(vecIndex)) { //Last indexes go first.
				if (const auto pBkm = GetByIndex(iIndexBkm); pBkm != nullptr) {
					RemoveByID(pBkm->ullID);
				}
			}

			RedrawHexCtrl();
			break;
		}
		case EMenuID::IDM_BKMMGR_REMOVEALL:
			RemoveAll();
			RedrawHexCtrl();
			break;
		default:
			return FALSE;
		}
	}

	return TRUE;
}

auto CHexDlgBkmMgr::WMDestroy()->INT_PTR {
	m_vecBookmarks.clear();
	m_menuList.DestroyMenu();
	m_DynLayout.Uninitialize();
	m_ColorTheme.Release();
	m_Wnd.Detach();
	m_u64NextBkmID = 1;
	m_u64IndexCurr = 0;
	m_u64Flags = { };

	return TRUE;
}

auto CHexDlgBkmMgr::WMDPIChanged([[maybe_unused]] const MSG& msg)->INT_PTR {
	m_DynLayout.Enable(true);
	return 0;
}

auto CHexDlgBkmMgr::WMGetDPIScaledSize([[maybe_unused]] const MSG& msg)->INT_PTR {
	//This message is sent to top-level windows with a DPI_AWARENESS_CONTEXT
	//of Per Monitor v2 before a WM_DPICHANGED message is sent.
	//We use it to temporarily disable all dynamic layout resizes,
	//to re-enable it later in the WM_DPICHANGED handler.

	m_DynLayout.Enable(false);
	return 0;
}

auto CHexDlgBkmMgr::WMInitDialog(const MSG& msg)->INT_PTR {
	m_Wnd.Attach(msg.hwnd);
	m_WndBtnHex.Attach(m_Wnd.GetDlgItem(IDC_HEXCTRL_BKMMGR_CHK_HEX));
	m_WndBtnTT.Attach(m_Wnd.GetDlgItem(IDC_HEXCTRL_BKMMGR_CHK_TT));

	m_ListEx.Create({ .hWndParent { m_Wnd }, .pVirtual { this }, .uID { IDC_HEXCTRL_BKMMGR_LIST }, .flSizeFontList { 10.F },
		.flSizeFontHdr { 10.F }, .fDialogCtrl { true }, .fSortable { true } });
	m_ListEx.SetExtendedStyle(LVS_EX_HEADERDRAGDROP | LVS_EX_FULLROWSELECT);
	const auto flDPIScale = GDIUT::GetDPIScaleForHWND(m_ListEx);
	m_ListEx.InsertColumn(0, L"№", LVCFMT_LEFT, std::lround(40 * flDPIScale));
	m_ListEx.InsertColumn(1, L"Offset", LVCFMT_LEFT, std::lround(80 * flDPIScale), -1, 0, true);
	m_ListEx.InsertColumn(2, L"Size", LVCFMT_LEFT, std::lround(50 * flDPIScale), -1, 0, true);
	m_ListEx.InsertColumn(3, L"Description", LVCFMT_LEFT, std::lround(250 * flDPIScale), -1, 0, true);
	m_ListEx.InsertColumn(4, L"Bk", LVCFMT_LEFT, std::lround(40 * flDPIScale));
	m_ListEx.InsertColumn(5, L"Text", LVCFMT_LEFT, std::lround(40 * flDPIScale));
	m_ListEx.SetColumnSortMode(0, false);

	m_menuList.CreatePopupMenu();
	m_menuList.AppendString(static_cast<UINT_PTR>(EMenuID::IDM_BKMMGR_REMOVE), L"Remove");
	m_menuList.AppendSepar();
	m_menuList.AppendString(static_cast<UINT_PTR>(EMenuID::IDM_BKMMGR_REMOVEALL), L"Remove All");

	m_WndBtnHex.SetCheck(true);
	m_WndBtnTT.SetCheck(true);

	m_DynLayout.Initialize(m_Wnd);
	m_DynLayout.AddItem(IDC_HEXCTRL_BKMMGR_LIST, GDIUT::CDynLayout::MoveNone(), GDIUT::CDynLayout::SizeHorzAndVert(100, 100));
	m_DynLayout.AddItem(IDC_HEXCTRL_BKMMGR_CHK_HEX, GDIUT::CDynLayout::MoveVert(100), GDIUT::CDynLayout::SizeNone());
	m_DynLayout.AddItem(IDC_HEXCTRL_BKMMGR_CHK_TT, GDIUT::CDynLayout::MoveVert(100), GDIUT::CDynLayout::SizeNone());
	m_DynLayout.Enable(true);

	if (const auto pTheme = m_ColorTheme.GetTheme(); pTheme != nullptr) {
		SetColorTheme(pTheme);
	}

	UpdateListCount();

	return TRUE;
}

auto CHexDlgBkmMgr::WMNotify(const MSG& msg)->INT_PTR {
	const auto pNMHDR = reinterpret_cast<NMHDR*>(msg.lParam);
	switch (pNMHDR->idFrom) {
	case IDC_HEXCTRL_BKMMGR_LIST:
		switch (pNMHDR->code) {
		case LVN_COLUMNCLICK: WMNotifyListColumnClick(); return TRUE;
		case LVN_GETDISPINFOW: WMNotifyListGetDispInfo(pNMHDR); return TRUE;
		case LVN_ITEMCHANGED: WMNotifyListItemChanged(pNMHDR); return TRUE;
		case NM_DBLCLK: WMNotifyListDblClick(pNMHDR); return TRUE;
		case NM_RCLICK: WMNotifyListRClick(pNMHDR); return TRUE;
		case LISTEX::LISTEX_MSG_SETDATA: WMNotifyListSetData(pNMHDR); return TRUE;
		default:
			break;
		}
		break;
	default:
		break;
	}

	return FALSE;
}

void CHexDlgBkmMgr::WMNotifyListColumnClick() {
	if (IsVirtual())
		return;

	//Sort bookmarks according to a clicked column.
	const auto iColumn = m_ListEx.GetSortColumn();
	const auto fAscending = m_ListEx.GetSortAscending();
	std::ranges::sort(m_vecBookmarks, [iColumn, fAscending](const HEXBKM& st1, const HEXBKM& st2) {
		int iCompare { };
		switch (iColumn) {
		case 0: { //Index / ID.
			iCompare = 0;
			break;
		}
		case 1: { //Offset.
			if (!st1.vecSpan.empty() && !st2.vecSpan.empty()) {
				const auto u64Offset1 = st1.vecSpan.front().ullOffset;
				const auto u64Offset2 = st2.vecSpan.front().ullOffset;
				iCompare = u64Offset1 != u64Offset2 ? (u64Offset1 < u64Offset2 ? -1 : 1) : 0;
			}
			break;
		}
		case 2: { //Size.
			if (!st1.vecSpan.empty() && !st2.vecSpan.empty()) {
				const auto u64Size1 = GetBkmSize(st1);
				const auto u64Size2 = GetBkmSize(st2);
				iCompare = u64Size1 != u64Size2 ? (u64Size1 < u64Size2 ? -1 : 1) : 0;
			}
			break;
		}
		case 3: //Description.
		{
			iCompare = st1.wstrDesc.compare(st2.wstrDesc);
			break;
		}
		default:
			break;
		}

		return fAscending ? iCompare < 0 : iCompare > 0;
	});

	if (::IsWindow(m_ListEx.GetHWND())) {
		m_ListEx.RedrawWindow();
	}
}

void CHexDlgBkmMgr::WMNotifyListDblClick(NMHDR* pNMHDR) {
	const auto pNMI = reinterpret_cast<LPNMITEMACTIVATE>(pNMHDR);
	if (pNMI->iItem < 0 || (pNMI->iSubItem != 4 && pNMI->iSubItem != 5)) {
		return;
	}

	const auto pBkm = GetByIndex(static_cast<std::uint64_t>(pNMI->iItem));
	if (pBkm == nullptr) {
		return;
	}

	auto bkmUpdated = *pBkm;
	COLORREF* pClr { };
	switch (pNMI->iSubItem) {
	case 4: { //Bk color.
		pClr = &bkmUpdated.stClr.clrBk;
		break;
	}
	case 5: { //Text color.
		pClr = &bkmUpdated.stClr.clrText;
		break;
	}
	default:
		return;
	}

	COLORREF arrClr[16] { };
	CHOOSECOLORW stChclr { .lStructSize { sizeof(CHOOSECOLORW) }, .hwndOwner { m_Wnd }, .rgbResult { *pClr },
		.lpCustColors { arrClr }, .Flags { CC_ANYCOLOR | CC_FULLOPEN | CC_RGBINIT } };
	if (::ChooseColorW(&stChclr) == FALSE) {
		return;
	}

	*pClr = stChclr.rgbResult;
	UpdateBkm(bkmUpdated);
}

void CHexDlgBkmMgr::WMNotifyListGetDispInfo(NMHDR* pNMHDR) {
	const auto pNMDI = reinterpret_cast<NMLVDISPINFOW*>(pNMHDR);
	const auto pItem = &pNMDI->item;
	if ((pItem->iItem < 0) || (pItem->mask & LVIF_TEXT) == 0 || pItem->pszText == nullptr || pItem->cchTextMax <= 0)
		return;

	const auto iItem = pItem->iItem;
	const auto pBkm = GetByIndex(static_cast<std::uint64_t>(iItem));
	if (pBkm == nullptr)
		return;

	const auto cchMax = static_cast<std::size_t>(pItem->cchTextMax - 1);

	switch (pItem->iSubItem) {
	case 0: { //Index number.
		*std::format_to_n(pItem->pszText, cchMax, L"{}", iItem + 1).out = L'\0';
		break;
	}
	case 1: { //Offset.
		std::uint64_t u64Offset { 0 };
		if (!pBkm->vecSpan.empty()) {
			const auto u64Flat = pBkm->vecSpan.front().ullOffset;
			u64Offset = GetHexCtrl()->MapFlatToVirtual(u64Flat).value_or(u64Flat);
		}
		const auto res = IsShowAsHex() ? std::format_to_n(pItem->pszText, cchMax, L"0x{:X}", u64Offset)
			: std::format_to_n(pItem->pszText, cchMax, L"{}", u64Offset);
		*res.out = L'\0';
		break;
	}
	case 2: { //Size.
		const auto u64Size = GetBkmSize(*pBkm);
		const auto res = IsShowAsHex() ? std::format_to_n(pItem->pszText, cchMax, L"0x{:X}", u64Size)
			: std::format_to_n(pItem->pszText, cchMax, L"{}", u64Size);
		*res.out = L'\0';
		break;
	}
	case 3: { //Description.
		*std::format_to_n(pItem->pszText, cchMax, L"{}", pBkm->wstrDesc).out = L'\0';
		break;
	}
	default:
		break;
	}
}

void CHexDlgBkmMgr::WMNotifyListItemChanged(NMHDR* pNMHDR) {
	//Go selected bookmark only with keyboard or mouse clicks.
	//Do nothing, if list item is changed by the SetItemState method (m_fListProtectFlag==true).
	if (const auto pLV = reinterpret_cast<LPNMLISTVIEW>(pNMHDR);
		pLV->iItem >= 0 && pLV->iSubItem >= 0 && (pLV->uNewState & LVIS_SELECTED) && !m_fListProtectFlag) {
		GoBookmark(static_cast<std::uint64_t>(pLV->iItem));
	}
}

void CHexDlgBkmMgr::WMNotifyListRClick([[maybe_unused]] NMHDR* pNMHDR) {
	m_menuList.EnableItem(static_cast<UINT>(EMenuID::IDM_BKMMGR_REMOVE), m_ListEx.GetSelectedCount() > 0);
	m_menuList.EnableItem(static_cast<UINT>(EMenuID::IDM_BKMMGR_REMOVEALL), m_ListEx.GetItemCount() > 0);

	POINT pt;
	::GetCursorPos(&pt);
	m_menuList.TrackPopupMenu(pt.x, pt.y, m_Wnd);
}

void CHexDlgBkmMgr::WMNotifyListSetData(NMHDR* pNMHDR) {
	const auto pLDI = reinterpret_cast<LISTEX::PLISTEXDATAINFO>(pNMHDR);
	if (pLDI->iItem < 0) {
		return;
	}
	const auto pBkm = GetByIndex(static_cast<std::uint64_t>(pLDI->iItem));
	if (pBkm == nullptr) {
		return;
	}

	auto bkmUpdated = *pBkm;
	switch (pLDI->iSubItem) {
	case 1: { //Offset.
		if (GetHexCtrl() == nullptr || bkmUpdated.vecSpan.empty()) {
			return;
		}

		const auto optOffset = stn::StrToUInt64(pLDI->wstrData);
		if (!optOffset) {
			::MessageBoxW(m_Wnd, L"Invalid offset format.", L"Format error", MB_ICONERROR);
			return;
		}

		const auto optFlat = GetHexCtrl()->MapVirtualToFlat(*optOffset);
		if (!optFlat) {
			::MessageBoxW(m_Wnd, L"Offset is out of mapped data range.", L"Offset error", MB_ICONERROR);
			return;
		}

		const auto u64Offset = *optFlat;
		const auto u64OffsetCurr = bkmUpdated.vecSpan.front().ullOffset;
		if (u64OffsetCurr == u64Offset) {
			return;
		}

		const auto u64SizeCurr = GetBkmSize(bkmUpdated);
		bkmUpdated.vecSpan.clear();
		bkmUpdated.vecSpan.emplace_back(u64Offset, u64SizeCurr);
		break;
	}
	case 2: { //Size.
		if (bkmUpdated.vecSpan.empty()) {
			return;
		}

		const auto optSize = stn::StrToUInt64(pLDI->wstrData);
		if (!optSize) {
			::MessageBoxW(m_Wnd, L"Invalid size format.", L"Format error", MB_ICONERROR);
			return;
		}

		if (*optSize == 0) {
			::MessageBoxW(m_Wnd, L"Size can't be zero.", L"Size error", MB_ICONERROR);
			return;
		}

		const auto u64SizeCurr = GetBkmSize(bkmUpdated);
		if (u64SizeCurr == *optSize) {
			return;
		}

		const auto u64OffsetCurr = bkmUpdated.vecSpan.front().ullOffset;
		bkmUpdated.vecSpan.clear();
		bkmUpdated.vecSpan.emplace_back(u64OffsetCurr, *optSize);
		break;
	}
	case 3: { //Description.
		if (bkmUpdated.wstrDesc == pLDI->wstrData) {
			return;
		}

		bkmUpdated.wstrDesc = pLDI->wstrData;
		break;
	}
	default:
		return;
	}

	UpdateBkm(bkmUpdated);
}

auto CHexDlgBkmMgr::GetBkmSize(const HEXBKM& bkm)->std::uint64_t {
	return std::accumulate(bkm.vecSpan.begin(), bkm.vecSpan.end(), std::uint64_t { 0 },
		[](std::uint64_t u64Summ, const HEXSPAN& hs) { return u64Summ + hs.ullSize; });
}

bool CHexDlgBkmMgr::IsOffsetInBkm(const HEXBKM& bkm, std::uint64_t u64Offset) {
	return std::ranges::any_of(bkm.vecSpan, [u64Offset](const HEXSPAN& hs) {
		return u64Offset >= hs.ullOffset && (u64Offset - hs.ullOffset) < hs.ullSize; });
}