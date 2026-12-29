/****************************************************************************************
* Copyright © 2018-present Jovibor https://github.com/jovibor/                          *
* Hex Control for Windows applications.                                                 *
* Official git repository: https://github.com/jovibor/HexCtrl/                          *
* This software is available under "The HexCtrl License", see the LICENSE file.         *
****************************************************************************************/
module;
#include <SDKDDKVer.h>
#include <Windows.h>
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <limits>
export module HEXCTRL:CHexScroll;

import :HexUtility;

namespace HEXCTRL::INTERNAL {
	class CHexScroll final {
	public:
		CHexScroll() = default;
		CHexScroll(const CHexScroll&) = delete;
		CHexScroll(CHexScroll&&) = delete;
		~CHexScroll();
		CHexScroll& operator=(const CHexScroll&) = delete;
		CHexScroll& operator=(CHexScroll&&) = delete;
		bool Create(HWND hWndParent, HINSTANCE hInstance, bool fVert, COLORREF clrBar, COLORREF clrThumb,
			COLORREF clrArrow, COLORREF clrCorner, CHexScroll* pSibling = nullptr);
		void DestroyWindow();
		[[nodiscard]] auto GetScrollPos()const -> std::uint64_t;
		[[nodiscard]] auto GetScrollLineSize()const -> std::uint64_t;
		[[nodiscard]] auto GetScrollPageSize()const -> std::uint64_t;
		[[nodiscard]] auto IsThumbReleased()const -> bool;
		[[nodiscard]] auto IsVisible()const -> bool;
		[[nodiscard]] auto ProcessMsg(const MSG& msg) -> LRESULT;
		void SetColors(COLORREF clrBar, COLORREF clrThumb, COLORREF clrArrow, COLORREF clrCorner);
		auto SetScrollPos(std::uint64_t u64NewPos) -> std::uint64_t;
		auto SetScrollPos(std::int64_t i64NewPos) -> std::uint64_t;
		auto SetScrollPos(std::int32_t iNewPos) -> std::uint64_t;
		void SetScrollSizes(std::uint64_t u64Line, std::uint64_t u64Page, std::uint64_t u64SizeMax);
		void ScrollEnd();
		void ScrollLineUp();
		void ScrollLineDown();
		void ScrollLineLeft();
		void ScrollLineRight();
		void ScrollPageUp();
		void ScrollPageDown();
		void ScrollPageLeft();
		void ScrollPageRight();
		void ScrollHome();
		void SetScrollPageSize(std::uint64_t u64Size);

		/************************************************************************************
		* CALLBACK METHODS:                                                                 *
		* These methods must be called from the corresponding methods of the parent window. *
		************************************************************************************/
		void WMDPIChangedAfterParent(); //Handler of the WM_DPICHANGED_AFTERPARENT message.
		void WMLButtonUp();
		void WMMouseMove(POINT pt);
		void WMNCActivate()const;
		void WMNCCalcSize(NCCALCSIZE_PARAMS* pCSP);
		void WMNCPaint();
		void WMSetCursor(UINT uHitTest, UINT uMsg);
		/************************************************************************************
		* END OF THE CALLBACK METHODS.                                                      *
		************************************************************************************/
	private:
		[[nodiscard]] auto AdjustRCForNC(GDIUT::CRect rc)const -> GDIUT::CRect;
		void CreateArrows();
		void DrawScrollBar(HDC hdcParent = nullptr); //Draw the whole Scrollbar.
		void DrawArrows(GDIUT::CDC dc, const GDIUT::CRect& rcScroll)const;
		void DrawThumb(GDIUT::CDC dc, const GDIUT::CRect& rcScroll)const;
		[[nodiscard]] auto GetFirstArrowRect(bool fClientCoord = false)const -> GDIUT::CRect;
		[[nodiscard]] auto GetLastArrowRect(bool fClientCoord = false)const -> GDIUT::CRect;
		[[nodiscard]] auto GetFirstChannelRect(bool fClientCoord = false)const -> GDIUT::CRect; //Rect between first arrow and thumb.
		[[nodiscard]] auto GetLastChannelRect(bool fClientCoord = false)const -> GDIUT::CRect; //Rect between first thumb and last arrow.
		[[nodiscard]] auto GetNCDelta()const -> SIZE; //Non-client area delta.
		[[nodiscard]] auto GetParent()const -> GDIUT::CWnd;
		[[nodiscard]] auto GetParentRect(bool fClient = true)const -> GDIUT::CRect;
		[[nodiscard]] auto GetScrollRect()const -> GDIUT::CRect; //Scroll's whole rect.
		[[nodiscard]] auto GetScrollWorkAreaRect(const GDIUT::CRect& rcScroll)const -> GDIUT::CRect;
		[[nodiscard]] auto GetScrollWorkAreaRect(bool fClientCoord = false)const -> GDIUT::CRect; //Rect without arrows.
		[[nodiscard]] auto GetScrollSizeWH()const -> UINT;         //Scroll size in pixels, width or height.
		[[nodiscard]] auto GetScrollWorkAreaSizeWH()const -> UINT; //Scroll size (WH) without arrows.
		[[nodiscard]] auto GetThumbPos()const -> std::uint32_t; //Current Thumb pos.
		[[nodiscard]] auto GetThumbRect(const GDIUT::CRect& rcScroll)const -> GDIUT::CRect;
		[[nodiscard]] auto GetThumbRect(bool fClientCoord = false)const -> GDIUT::CRect;
		[[nodiscard]] auto GetThumbSizeWH()const -> UINT;
		[[nodiscard]] bool IsVert()const;           //Is vertical or horizontal scrollbar.
		[[nodiscard]] bool IsThumbDragging()const;  //Is the thumb currently dragged by mouse.
		[[nodiscard]] bool IsSiblingVisible()const; //Is sibling scrollbar currently visible or not.
		void RedrawNC()const;
		void SendParentScrollMsg()const;            //Sends the WM_(V/H)SCROLL to the parent window.
		void SetThumbPos(std::uint32_t u32Pos);
		void UpdateScrollBarSizeForDPI();
		auto WMDestroy(const MSG& msg) -> LRESULT;
		auto WMTimer(const MSG& msg) -> LRESULT;
	private:
		enum class EState : std::uint8_t;
		enum class ETimer : std::uint16_t;
		GDIUT::CWnd m_Wnd;
		GDIUT::CWnd m_WndParent;
		GDIUT::CBackBufferDC m_BackBufferDC;
		CHexScroll* m_pSibling { };   //Sibling scrollbar, added with AddSibling.
		HBITMAP m_hBmpArrowFirst { }; //Up or Left arrow bitmap.
		HBITMAP m_hBmpArrowLast { };  //Down or Right arrow bitmap.
		int m_iThumbGrabOffset { };   //Cursor offset from thumb's top/left edge when dragging.
		std::uint64_t m_u64PosCurr { }; //Current scroll position.
		std::uint64_t m_u64PosPrev { }; //Previous scroll position.
		std::uint64_t m_u64Line { };    //Size of one line scroll, when clicking arrow.
		std::uint64_t m_u64Page { };    //Size of page scroll, when clicking channel.
		std::uint64_t m_u64SizeMax { }; //Maximum scroll size (limit).
		//Cached parent client height (if vert) or width (if horz) after sibling scrollbar subtraction;
		//defines both the scrollbar's pixel length and the visible viewport span for scroll range/thumb math.
		std::uint32_t m_u32ClientSize { };
		DWORD m_dwBarSizeWH { };      //Scrollbar size (width if vertical, height if horz).
		COLORREF m_clrBar { };        //Scroll bar color.
		COLORREF m_clrThumb { };      //Scroll thumb color.
		COLORREF m_clrArrow { };      //Scroll arrow color.
		COLORREF m_clrCorner { };     //Color of the "dead" corner between two scrollbars.
		EState m_eState { };          //Current state.
		bool m_fCreated { false };    //Main creation flag.
		bool m_fVisible { false };    //Is visible at the moment or not.
		bool m_fVert { };             //Is scrollbar vertical or horizontal?
		bool m_fInCalcSize { false }; //Needed in the WMNCCalcSize, when both V/H scroll-bars are active.
	};
}

using namespace HEXCTRL::INTERNAL;

enum class CHexScroll::EState : std::uint8_t {
	STATE_DEFAULT, FIRSTARROW_CLICK, FIRSTCHANNEL_CLICK, THUMB_CLICK, LASTCHANNEL_CLICK, LASTARROW_CLICK
};

enum class CHexScroll::ETimer : std::uint16_t {
	IDT_FIRSTCLICK = 0x7FF0, IDT_CLICKREPEAT = 0x7FF1
};

CHexScroll::~CHexScroll() {
	if (m_fCreated) {
		DestroyWindow();
	}
}

bool CHexScroll::Create(HWND hWndParent, HINSTANCE hInstance, bool fVert,
	COLORREF clrBar, COLORREF clrThumb, COLORREF clrArrow, COLORREF clrCorner, CHexScroll* pSibling) {
	assert(!m_fCreated);
	assert(::IsWindow(hWndParent) != FALSE);
	if (m_fCreated || ::IsWindow(hWndParent) == FALSE) { return false; }

	constexpr auto pwszScrollClassName { L"HexCtrl_ScrollBarWnd" };
	if (WNDCLASSEXW wc { }; ::GetClassInfoExW(hInstance, pwszScrollClassName, &wc) == FALSE) {
		wc.cbSize = sizeof(WNDCLASSEXW);
		wc.hInstance = hInstance;
		wc.lpfnWndProc = GDIUT::WndProc<CHexScroll>;
		wc.lpszClassName = pwszScrollClassName;
		if (::RegisterClassExW(&wc) == 0) {
			ut::DBG_REPORT(L"RegisterClassExW failed.");
			return false;
		}
	}

	if (m_Wnd = ::CreateWindowExW(0, pwszScrollClassName, nullptr, 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, hInstance, this);
		m_Wnd.IsNull()) {
		ut::DBG_REPORT(L"CreateWindowExW failed.");
		return false;
	}

	m_fVert = fVert;
	m_WndParent.Attach(hWndParent);
	m_clrBar = clrBar;
	m_clrThumb = clrThumb;
	m_clrArrow = clrArrow;
	m_clrCorner = clrCorner;

	if (pSibling != nullptr && pSibling != this) {
		m_pSibling = pSibling;
		assert(pSibling->m_pSibling == nullptr);
		pSibling->m_pSibling = this; //Set the sibling's same pointer to 'this'.
	}

	UpdateScrollBarSizeForDPI();
	CreateArrows();

	return m_fCreated = true;
}

void CHexScroll::DestroyWindow() {
	if (!m_fCreated) { return; }
	m_Wnd.DestroyWindow();
}

auto CHexScroll::GetScrollPos()const->std::uint64_t {
	assert(m_fCreated);
	if (!m_fCreated) { return { }; }

	return m_u64PosCurr;
}

auto CHexScroll::GetScrollLineSize()const->std::uint64_t {
	assert(m_fCreated);
	if (!m_fCreated) { return { }; }

	return m_u64Line;
}

auto CHexScroll::GetScrollPageSize()const->std::uint64_t {
	assert(m_fCreated);
	if (!m_fCreated) { return { }; }

	return m_u64Page;
}

auto CHexScroll::IsThumbReleased()const->bool {
	assert(m_fCreated);
	if (!m_fCreated) { return false; }

	return m_eState != EState::THUMB_CLICK;
}

auto CHexScroll::IsVisible()const->bool {
	if (!m_fCreated) { return false; }

	return m_fVisible;
}

auto CHexScroll::ProcessMsg(const MSG& msg)->LRESULT {
	switch (msg.message) {
	case WM_DESTROY: return WMDestroy(msg);
	case WM_TIMER: return WMTimer(msg);
	default: return GDIUT::DefWndProc(msg);
	}
}

void CHexScroll::SetColors(COLORREF clrBar, COLORREF clrThumb, COLORREF clrArrow, COLORREF clrCorner) {
	assert(m_fCreated);
	if (!m_fCreated) { return; }

	m_clrBar = clrBar;
	m_clrThumb = clrThumb;
	m_clrArrow = clrArrow;
	m_clrCorner = clrCorner;
	CreateArrows();
	if (IsVisible()) {
		WMNCPaint();
	}
}

auto CHexScroll::SetScrollPos(std::uint64_t u64NewPos)->std::uint64_t {
	assert(m_fCreated);
	if (!m_fCreated) { return { }; }

	m_u64PosPrev = m_u64PosCurr;
	const auto u64ScreenSize { static_cast<std::uint64_t>(m_u32ClientSize) };
	const auto u64Max { u64ScreenSize > m_u64SizeMax ? 0 : m_u64SizeMax - u64ScreenSize };
	const auto u64Clamped { (std::min)(u64NewPos, u64Max) };

	if (m_u64PosCurr == u64Clamped) {
		return m_u64PosPrev;
	}

	m_u64PosCurr = u64Clamped;
	SendParentScrollMsg();
	DrawScrollBar();

	return m_u64PosPrev;
}

auto CHexScroll::SetScrollPos(std::int64_t i64NewPos)->std::uint64_t {
	return SetScrollPos(i64NewPos < 0 ? 0ULL : i64NewPos);
}

auto CHexScroll::SetScrollPos(std::int32_t iNewPos)->std::uint64_t {
	return SetScrollPos(iNewPos < 0 ? 0ULL : iNewPos);
}

void CHexScroll::SetScrollSizes(std::uint64_t u64Line, std::uint64_t u64Page, std::uint64_t u64SizeMax) {
	assert(m_fCreated);
	if (!m_fCreated) { return; }

	m_u64Line = u64Line;
	m_u64Page = u64Page;
	m_u64SizeMax = u64SizeMax;

	RedrawNC(); //To repaint NC area.
}

void CHexScroll::ScrollEnd() {
	assert(m_fCreated);
	if (!m_fCreated) { return; }

	SetScrollPos(m_u64SizeMax);
}

void CHexScroll::ScrollLineUp() {
	assert(m_fCreated);
	if (!m_fCreated) { return; }

	const auto u64Cur = GetScrollPos();
	SetScrollPos(m_u64Line > u64Cur ? 0 : u64Cur - m_u64Line);
}

void CHexScroll::ScrollLineDown() {
	assert(m_fCreated);
	if (!m_fCreated) { return; }

	constexpr auto u64Max = (std::numeric_limits<std::uint64_t>::max)();
	const auto u64Cur = GetScrollPos();
	const auto u64New { u64Max - u64Cur < m_u64Line ? u64Max : u64Cur + m_u64Line };
	SetScrollPos(u64New);
}

void CHexScroll::ScrollLineLeft() {
	assert(m_fCreated);
	if (!m_fCreated) { return; }

	ScrollLineUp(); //Same logic for vertical and horizontal.
}

void CHexScroll::ScrollLineRight() {
	assert(m_fCreated);
	if (!m_fCreated) { return; }

	ScrollLineDown(); //Same logic for vertical and horizontal.
}

void CHexScroll::ScrollPageUp() {
	assert(m_fCreated);
	if (!m_fCreated) { return; }

	const auto u64Cur = GetScrollPos();
	SetScrollPos(m_u64Page > u64Cur ? 0 : u64Cur - m_u64Page);
}

void CHexScroll::ScrollPageDown() {
	assert(m_fCreated);
	if (!m_fCreated) { return; }

	const auto u64Cur = GetScrollPos();
	const auto u64Max = (std::numeric_limits<std::uint64_t>::max)();
	SetScrollPos(u64Max - u64Cur < m_u64Page ? u64Max : u64Cur + m_u64Page);
}

void CHexScroll::ScrollPageLeft() {
	assert(m_fCreated);
	if (!m_fCreated) { return; }

	ScrollPageUp();
}

void CHexScroll::ScrollPageRight() {
	assert(m_fCreated);
	if (!m_fCreated) { return; }

	ScrollPageDown();
}

void CHexScroll::ScrollHome() {
	assert(m_fCreated);
	if (!m_fCreated) { return; }

	SetScrollPos(0ULL);
}

void CHexScroll::SetScrollPageSize(std::uint64_t u64Size) {
	assert(m_fCreated);
	if (!m_fCreated) { return; }

	m_u64Page = u64Size;
}

void CHexScroll::WMDPIChangedAfterParent() {
	UpdateScrollBarSizeForDPI();
	CreateArrows();
	if (m_pSibling != nullptr) {
		m_pSibling->UpdateScrollBarSizeForDPI();
		m_pSibling->CreateArrows();
	}
	RedrawNC();
}

void CHexScroll::WMLButtonUp() {
	assert(m_fCreated);
	if (!m_fCreated || m_eState == EState::STATE_DEFAULT) { return; }

	m_eState = EState::STATE_DEFAULT;
	SendParentScrollMsg(); //For parent to check IsThumbReleased.
	m_Wnd.KillTimer(static_cast<UINT_PTR>(ETimer::IDT_FIRSTCLICK));
	m_Wnd.KillTimer(static_cast<UINT_PTR>(ETimer::IDT_CLICKREPEAT));

	if (::GetCapture() == m_WndParent) {
		::ReleaseCapture();
	}

	DrawScrollBar();
}

void CHexScroll::WMMouseMove(POINT pt) {
	assert(m_fCreated);
	if (!m_fCreated || !IsThumbDragging()) { return; }

	const auto uiWA = GetScrollWorkAreaSizeWH();
	const auto uiThumb = GetThumbSizeWH();
	const auto llMaxPos = uiWA > uiThumb ? static_cast<long long>(uiWA - uiThumb) : 0LL;
	const auto rc = GetScrollWorkAreaRect(true);
	const auto lPt = IsVert() ? pt.y : pt.x;
	const auto lMin = IsVert() ? rc.top : rc.left;
	const auto llNewPos = std::clamp(
		static_cast<long long>(lPt) - static_cast<long long>(lMin) - static_cast<long long>(m_iThumbGrabOffset),
		0LL, llMaxPos);

	if (const auto u32NewPos = static_cast<std::uint32_t>(llNewPos); u32NewPos != GetThumbPos()) {
		SetThumbPos(u32NewPos);
	}
}

void CHexScroll::WMNCActivate()const {
	if (!m_fCreated) { return; }

	RedrawNC(); //To repaint NC area.
}

void CHexScroll::WMNCCalcSize(NCCALCSIZE_PARAMS* pCSP) {
	if (!m_fCreated || pCSP == nullptr) { return; }

	if (m_fInCalcSize) {
		m_fInCalcSize = false;
	}
	else {
		const auto lFullW = (std::max)(0L, pCSP->rgrc[0].right - pCSP->rgrc[0].left);
		const auto lFullH = (std::max)(0L, pCSP->rgrc[0].bottom - pCSP->rgrc[0].top);
		auto* const pVert = IsVert() ? this : m_pSibling;
		auto* const pHorz = IsVert() ? m_pSibling : this;
		const auto lBarW = (pVert != nullptr && pVert->m_fCreated) ? static_cast<LONG>(pVert->m_dwBarSizeWH) : 0L;
		const auto lBarH = (pHorz != nullptr && pHorz->m_fCreated) ? static_cast<LONG>(pHorz->m_dwBarSizeWH) : 0L;
		const auto u64MaxV = (pVert != nullptr && pVert->m_fCreated) ? pVert->m_u64SizeMax : 0ULL;
		const auto u64MaxH = (pHorz != nullptr && pHorz->m_fCreated) ? pHorz->m_u64SizeMax : 0ULL;
		bool fShowV = (pVert != nullptr && pVert->m_fCreated) && (static_cast<std::uint64_t>(lFullH) < u64MaxV);
		bool fShowH = (pHorz != nullptr && pHorz->m_fCreated)
			&& (static_cast<std::uint64_t>((std::max)(0L, lFullW - (fShowV ? lBarW : 0L))) < u64MaxH);

		if (fShowH && !fShowV && pVert != nullptr && pVert->m_fCreated) {
			fShowV = static_cast<std::uint64_t>((std::max)(0L, lFullH - lBarH)) < u64MaxV;
		}

		if (pVert != nullptr && pVert->m_fCreated) {
			pVert->m_fVisible = fShowV;
			pVert->m_u32ClientSize = static_cast<std::uint32_t>((std::max)(0L, lFullH - (fShowH ? lBarH : 0L)));
			if (fShowV) { pCSP->rgrc[0].right = (std::max)(pCSP->rgrc[0].left, pCSP->rgrc[0].right - lBarW); }
		}
		if (pHorz != nullptr && pHorz->m_fCreated) {
			pHorz->m_fVisible = fShowH;
			pHorz->m_u32ClientSize = static_cast<std::uint32_t>((std::max)(0L, lFullW - (fShowV ? lBarW : 0L)));
			if (fShowH) { pCSP->rgrc[0].bottom = (std::max)(pCSP->rgrc[0].top, pCSP->rgrc[0].bottom - lBarH); }
		}
		if (m_pSibling != nullptr && m_pSibling->m_fCreated) {
			m_pSibling->m_fInCalcSize = true;
		}
	}

	if (m_fVisible) {
		const auto u64Max = m_u64SizeMax > m_u32ClientSize ? m_u64SizeMax - m_u32ClientSize : 0ULL;
		if (GetScrollPos() > u64Max) {
			SetScrollPos(u64Max);
		}
	}
	else {
		SetScrollPos(0ULL);
	}
}

void CHexScroll::WMNCPaint() {
	if (!m_fCreated || !IsVisible()) { return; }

	const auto wndParent = GetParent();
	const GDIUT::CDC dcParent = wndParent.GetWindowDC();
	DrawScrollBar(dcParent);

	if (IsVert() && IsSiblingVisible()) {
		const auto rcVert = GetScrollRect();
		const GDIUT::CRect rcCorner(rcVert.left, rcVert.bottom, rcVert.right,
			rcVert.bottom + static_cast<LONG>(m_pSibling->m_dwBarSizeWH));
		dcParent.FillSolidRect(rcCorner, m_clrCorner);
	}

	wndParent.ReleaseDC(dcParent);
}

void CHexScroll::WMSetCursor(UINT uHitTest, UINT uMsg) {
	assert(m_fCreated);
	if (!m_fCreated) { return; }

	if (uHitTest == HTTOPLEFT || uHitTest == HTLEFT || uHitTest == HTBOTTOMLEFT
		|| uHitTest == HTTOPRIGHT || uHitTest == HTRIGHT || uHitTest == HTBOTTOMRIGHT
		|| uHitTest == HTBOTTOM || uHitTest == HTSIZE || !IsVisible()) {
		return;
	}

	switch (uMsg) {
	case WM_LBUTTONDOWN:
	{
		constexpr auto uTimerFirstClick { 200U }; //Milliseconds for WM_TIMER for first channel click.
		using enum EState; using enum ETimer;
		POINT pt;
		::GetCursorPos(&pt);
		const auto wndParent = GetParent();
		wndParent.ScreenToClient(pt);
		wndParent.SetFocus();

		const auto lmbStartScroll = [&](EState eState, auto fnScroll) {
			(this->*fnScroll)();
			m_eState = eState;
			wndParent.SetCapture();
			m_Wnd.SetTimer(static_cast<UINT_PTR>(IDT_FIRSTCLICK), uTimerFirstClick, nullptr);
			};

		if (const auto rcThumb = GetThumbRect(true); rcThumb.PtInRect(pt)) {
			m_iThumbGrabOffset = IsVert() ? (pt.y - rcThumb.top) : (pt.x - rcThumb.left);
			m_eState = THUMB_CLICK;
			wndParent.SetCapture();
		}
		else if (GetFirstArrowRect(true).PtInRect(pt)) {
			lmbStartScroll(FIRSTARROW_CLICK, &CHexScroll::ScrollLineUp);
		}
		else if (GetLastArrowRect(true).PtInRect(pt)) {
			lmbStartScroll(LASTARROW_CLICK, &CHexScroll::ScrollLineDown);
		}
		else if (GetFirstChannelRect(true).PtInRect(pt)) {
			lmbStartScroll(FIRSTCHANNEL_CLICK, &CHexScroll::ScrollPageUp);
		}
		else if (GetLastChannelRect(true).PtInRect(pt)) {
			lmbStartScroll(LASTCHANNEL_CLICK, &CHexScroll::ScrollPageDown);
		}
	}
	break;
	default:
		break;
	}
}


//Private methods.

auto CHexScroll::AdjustRCForNC(GDIUT::CRect rc)const->GDIUT::CRect {
	//Adjust rect for parent's client/non-client area delta.
	const auto [cxDelta, cyDelta] = GetNCDelta();
	rc.OffsetRect(-cxDelta, -cyDelta);
	return rc;
}

void CHexScroll::CreateArrows() {
	::DeleteObject(m_hBmpArrowFirst);
	::DeleteObject(m_hBmpArrowLast);
	const auto wndParent = GetParent();
	const auto hDC = wndParent.GetWindowDC();
	m_hBmpArrowFirst = GDIUT::CreateArrowBitmap(hDC, m_dwBarSizeWH, m_dwBarSizeWH, m_fVert ? 1 : -2, m_clrBar, m_clrArrow);
	m_hBmpArrowLast = GDIUT::CreateArrowBitmap(hDC, m_dwBarSizeWH, m_dwBarSizeWH, m_fVert ? -1 : 2, m_clrBar, m_clrArrow);
	wndParent.ReleaseDC(hDC);
}

void CHexScroll::DrawScrollBar(HDC hdcParent) {
	if (!IsVisible()) {
		return;
	}

	const auto rcScroll = GetScrollRect(); //Scroll bar rect.
	if (rcScroll.IsRectEmpty()) {
		return;
	}

	const bool fOwnDC = (hdcParent == nullptr);
	const auto wndParent = GetParent();
	if (fOwnDC) {
		hdcParent = wndParent.GetWindowDC();
	}

	{ //This scope is needed for CMemDC destructor to run earlier than wndParent.ReleaseDC.
		GDIUT::CMemDC dcMem(hdcParent, rcScroll, m_BackBufferDC);
		dcMem.FillSolidRect(rcScroll, m_clrBar);
		DrawArrows(dcMem, rcScroll);
		DrawThumb(dcMem, rcScroll);
	}

	if (fOwnDC) {
		wndParent.ReleaseDC(hdcParent);
	}
}

void CHexScroll::DrawArrows(GDIUT::CDC dc, const GDIUT::CRect& rcScroll)const {
	const auto iFirstBtnOffsetDrawX = rcScroll.left;
	const auto iFirstBtnOffsetDrawY = rcScroll.top;
	const auto iLastBtnOffsetDrawX = IsVert() ? rcScroll.left
		: (std::max)(rcScroll.left + static_cast<LONG>(m_dwBarSizeWH), rcScroll.right - static_cast<LONG>(m_dwBarSizeWH));
	const auto iLastBtnOffsetDrawY = IsVert()
		? (std::max)(rcScroll.top + static_cast<LONG>(m_dwBarSizeWH), rcScroll.bottom - static_cast<LONG>(m_dwBarSizeWH))
		: rcScroll.top;
	const GDIUT::CDC dcMem = dc.CreateCompatibleDC();
	const auto hOldBmp = dcMem.SelectObject(m_hBmpArrowFirst);
	dc.BitBlt(iFirstBtnOffsetDrawX, iFirstBtnOffsetDrawY, m_dwBarSizeWH, m_dwBarSizeWH, dcMem, 0, 0, SRCCOPY);
	dcMem.SelectObject(m_hBmpArrowLast);
	dc.BitBlt(iLastBtnOffsetDrawX, iLastBtnOffsetDrawY, m_dwBarSizeWH, m_dwBarSizeWH, dcMem, 0, 0, SRCCOPY);
	dcMem.SelectObject(hOldBmp); //To avoid leaking of the original stock 1x1 bitmap.
	dcMem.DeleteDC();
}

void CHexScroll::DrawThumb(GDIUT::CDC dc, const GDIUT::CRect& rcScroll)const {
	if (const auto rcThumb = GetThumbRect(rcScroll); !rcThumb.IsRectNull()) {
		dc.FillSolidRect(rcThumb, m_clrThumb);
	}
}

auto CHexScroll::GetFirstArrowRect(bool fClientCoord)const->GDIUT::CRect {
	auto rc = GetScrollRect();
	if (IsVert()) {
		rc.bottom = rc.top + m_dwBarSizeWH;
	}
	else {
		rc.right = rc.left + m_dwBarSizeWH;
	}

	return fClientCoord ? AdjustRCForNC(rc) : rc;
}

auto CHexScroll::GetFirstChannelRect(bool fClientCoord)const->GDIUT::CRect {
	const auto rcThumb = GetThumbRect();
	if (rcThumb.IsRectEmpty()) {
		return { };
	}

	const auto rcArrow = GetFirstArrowRect();
	GDIUT::CRect rc;
	if (IsVert()) {
		if (rcThumb.top <= rcArrow.bottom) {
			return { };
		}
		rc.SetRect(rcArrow.left, rcArrow.bottom, rcArrow.right, rcThumb.top);
	}
	else {
		if (rcThumb.left <= rcArrow.right) {
			return { };
		}
		rc.SetRect(rcArrow.right, rcArrow.top, rcThumb.left, rcArrow.bottom);
	}

	return fClientCoord ? AdjustRCForNC(rc) : rc;
}

auto CHexScroll::GetLastArrowRect(bool fClientCoord)const->GDIUT::CRect {
	auto rc = GetScrollRect();
	if (IsVert()) {
		rc.top = rc.bottom - m_dwBarSizeWH;
	}
	else {
		rc.left = rc.right - m_dwBarSizeWH;
	}

	return fClientCoord ? AdjustRCForNC(rc) : rc;
}

auto CHexScroll::GetLastChannelRect(bool fClientCoord)const->GDIUT::CRect {
	const auto rcThumb = GetThumbRect();
	if (rcThumb.IsRectEmpty()) {
		return { };
	}

	const auto rcArrow = GetLastArrowRect();
	GDIUT::CRect rc;
	if (IsVert()) {
		if (rcArrow.top <= rcThumb.bottom) {
			return { };
		}
		rc.SetRect(rcArrow.left, rcThumb.bottom, rcArrow.right, rcArrow.top);
	}
	else {
		if (rcArrow.left <= rcThumb.right) {
			return { };
		}
		rc.SetRect(rcThumb.right, rcArrow.top, rcArrow.left, rcArrow.bottom);
	}

	return fClientCoord ? AdjustRCForNC(rc) : rc;
}

auto CHexScroll::GetNCDelta()const->SIZE {
	//Difference between parent window's Window and Client area. Very important in hit testing.
	auto rcClient = GetParentRect();
	GetParent().MapWindowPoints(nullptr, rcClient);
	const auto rcWnd = GetParentRect(false);

	return { .cx { rcClient.left - rcWnd.left }, .cy { rcClient.top - rcWnd.top } };
}

auto CHexScroll::GetParent()const->GDIUT::CWnd {
	return m_WndParent;
}

auto CHexScroll::GetParentRect(bool fClient)const->GDIUT::CRect {
	const auto wndParent = GetParent();
	return fClient ? wndParent.GetClientRect() : wndParent.GetWindowRect();
}

auto CHexScroll::GetScrollRect()const->GDIUT::CRect {
	const auto rcClient = GetParentRect();
	const auto [cxDelta, cyDelta] = GetNCDelta();

	GDIUT::CRect rcScroll;
	if (IsVert()) {
		rcScroll.left = cxDelta + rcClient.Width();
		rcScroll.top = cyDelta;
		rcScroll.right = rcScroll.left + static_cast<LONG>(m_dwBarSizeWH);
		rcScroll.bottom = rcScroll.top + static_cast<LONG>(m_u32ClientSize);
	}
	else {
		rcScroll.left = cxDelta;
		rcScroll.top = cyDelta + rcClient.Height();
		rcScroll.right = rcScroll.left + static_cast<LONG>(m_u32ClientSize);
		rcScroll.bottom = rcScroll.top + static_cast<LONG>(m_dwBarSizeWH);
	}

	return rcScroll;
}

auto CHexScroll::GetScrollWorkAreaRect(const GDIUT::CRect& rcScroll)const->GDIUT::CRect {
	auto rc = rcScroll;
	if (IsVert()) {
		rc.DeflateRect(0, m_dwBarSizeWH, 0, m_dwBarSizeWH);
	}
	else {
		rc.DeflateRect(m_dwBarSizeWH, 0, m_dwBarSizeWH, 0);
	}

	return rc;
}

auto CHexScroll::GetScrollWorkAreaRect(bool fClientCoord)const->GDIUT::CRect {
	const auto rc = GetScrollWorkAreaRect(GetScrollRect());
	return fClientCoord ? AdjustRCForNC(rc) : rc;
}

auto CHexScroll::GetScrollSizeWH()const->UINT {
	return m_u32ClientSize;
}

auto CHexScroll::GetScrollWorkAreaSizeWH()const->UINT {
	const auto uiScrollSize = GetScrollSizeWH();
	return uiScrollSize <= m_dwBarSizeWH * 2 ? 0 : uiScrollSize - (m_dwBarSizeWH * 2); //Minus two arrow's size.
}

auto CHexScroll::GetThumbPos()const->std::uint32_t {
	const auto u64ScrollPos = GetScrollPos();
	if (u64ScrollPos == 0) {
		return 0U;
	}

	const auto uiWA = GetScrollWorkAreaSizeWH();
	const auto uiThumb = GetThumbSizeWH();
	if (uiWA <= uiThumb || m_u32ClientSize == 0 || m_u64SizeMax <= static_cast<std::uint64_t>(m_u32ClientSize)) {
		return 0U;
	}

	const auto u64MaxScroll = m_u64SizeMax - static_cast<std::uint64_t>(m_u32ClientSize);
	const auto uiMaxThumbPos = uiWA - uiThumb;
	if (u64ScrollPos >= u64MaxScroll) {
		return uiMaxThumbPos;
	}

	const auto uiPos = static_cast<UINT>(ut::MulDivu64(
		u64ScrollPos, static_cast<std::uint64_t>(uiMaxThumbPos), u64MaxScroll));
	return uiMaxThumbPos > 1U ? (std::min)(uiPos, uiMaxThumbPos - 1U) : 0U;
}

auto CHexScroll::GetThumbRect(const GDIUT::CRect& rcScroll)const->GDIUT::CRect {
	const auto uiThumbSize = GetThumbSizeWH();
	if (uiThumbSize == 0) {
		return { };
	}

	const auto rcScrollWA = GetScrollWorkAreaRect(rcScroll);
	const auto lThumbSize = static_cast<LONG>(uiThumbSize);
	const auto lThumbPos = static_cast<LONG>((std::min)(GetThumbPos(),
		static_cast<UINT>((std::numeric_limits<LONG>::max)())));
	const auto lBarSize = static_cast<LONG>(m_dwBarSizeWH);

	GDIUT::CRect rc;
	if (IsVert()) {
		rc.left = rcScrollWA.left;
		rc.top = (std::min)(rcScrollWA.top + lThumbPos, rcScrollWA.bottom);
		rc.right = rc.left + lBarSize;
		rc.bottom = (std::min)(rc.top + lThumbSize, rcScrollWA.bottom);
	}
	else {
		rc.left = (std::min)(rcScrollWA.left + lThumbPos, rcScrollWA.right);
		rc.top = rcScrollWA.top;
		rc.right = (std::min)(rc.left + lThumbSize, rcScrollWA.right);
		rc.bottom = rc.top + lBarSize;
	}

	return rc;
}

auto CHexScroll::GetThumbRect(bool fClientCoord)const->GDIUT::CRect {
	const auto rc = GetThumbRect(GetScrollRect());
	return fClientCoord ? AdjustRCForNC(rc) : rc;
}

auto CHexScroll::GetThumbSizeWH()const->UINT {
	constexpr auto uThumbSizeMin = 15U; //Minimum allowed thumb size.
	const auto uiScrollWorkAreaSizeWH = GetScrollWorkAreaSizeWH();
	if (m_u64SizeMax == 0 || uiScrollWorkAreaSizeWH == 0) {
		return 0;
	}

	if (m_u32ClientSize == 0) {
		return 0;
	}

	const auto u64Page = static_cast<std::uint64_t>(m_u32ClientSize);
	if (u64Page >= m_u64SizeMax) {
		return uiScrollWorkAreaSizeWH;
	}

	const auto uiThumbSize = static_cast<UINT>(ut::MulDivu64(
		static_cast<std::uint64_t>(uiScrollWorkAreaSizeWH), u64Page, m_u64SizeMax));

	return std::clamp(uiThumbSize, (std::min)(uThumbSizeMin, uiScrollWorkAreaSizeWH), uiScrollWorkAreaSizeWH);
}

bool CHexScroll::IsVert()const {
	return m_fVert;
}

bool CHexScroll::IsThumbDragging()const {
	return m_eState == EState::THUMB_CLICK;
}

bool CHexScroll::IsSiblingVisible()const {
	return m_pSibling != nullptr ? m_pSibling->IsVisible() : false;
}

void CHexScroll::RedrawNC()const {
	//To repaint NC area.
	if (const auto wndParent = GetParent(); !wndParent.IsNull()) {
		wndParent.SetWindowPos(nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
	}
}

void CHexScroll::SendParentScrollMsg()const {
	GetParent().SendMsg(IsVert() ? WM_VSCROLL : WM_HSCROLL);
}

void CHexScroll::SetThumbPos(std::uint32_t u32Pos) {
	const auto uiWA = GetScrollWorkAreaSizeWH();
	const auto uiThumb = GetThumbSizeWH();
	if (u32Pos == 0 || uiWA <= uiThumb) {
		SetScrollPos(0ULL);
		return;
	}

	const auto uiMaxPos = uiWA - uiThumb;
	if (u32Pos >= uiMaxPos) {
		SetScrollPos(m_u64SizeMax);
		return;
	}

	if (m_u32ClientSize == 0 || m_u64SizeMax <= static_cast<std::uint64_t>(m_u32ClientSize)) {
		SetScrollPos(0ULL);
		return;
	}

	const auto u64MaxScroll = m_u64SizeMax - static_cast<std::uint64_t>(m_u32ClientSize);
	SetScrollPos(ut::MulDivu64(static_cast<std::uint64_t>(u32Pos), u64MaxScroll, static_cast<std::uint64_t>(uiMaxPos)));
}

void CHexScroll::UpdateScrollBarSizeForDPI() {
	m_dwBarSizeWH = ::GetSystemMetricsForDpi(IsVert() ? SM_CXVSCROLL : SM_CYHSCROLL, ::GetDpiForWindow(m_WndParent));
}

auto CHexScroll::WMDestroy(const MSG& msg)->LRESULT {
	::DeleteObject(m_hBmpArrowFirst);
	::DeleteObject(m_hBmpArrowLast);
	m_hBmpArrowFirst = nullptr;
	m_hBmpArrowLast = nullptr;
	m_WndParent.Detach();
	m_fVisible = false;
	m_u64PosCurr = 0;
	m_u64PosPrev = 0;
	m_u64Line = 0;
	m_u64Page = 0;
	m_u64SizeMax = 0;
	m_u32ClientSize = 0;
	m_iThumbGrabOffset = 0;
	m_eState = EState::STATE_DEFAULT;
	if (m_pSibling != nullptr) {
		m_pSibling->m_pSibling = nullptr; //Nullify the sibling's same pointer to 'this'.
		m_pSibling = nullptr;
	}
	m_fInCalcSize = false;
	m_fCreated = false;

	return GDIUT::DefWndProc(msg);
}

auto CHexScroll::WMTimer(const MSG& msg)->LRESULT {
	constexpr auto uTimerRepeat { 50U }; //Milliseconds for repeat when click and hold on channel.
	using enum EState; using enum ETimer;

	switch (msg.wParam) {
	case (static_cast<UINT_PTR>(IDT_FIRSTCLICK)):
		m_Wnd.KillTimer(static_cast<UINT_PTR>(IDT_FIRSTCLICK));
		m_Wnd.SetTimer(static_cast<UINT_PTR>(IDT_CLICKREPEAT), uTimerRepeat, nullptr);
		break;
	case (static_cast<UINT_PTR>(IDT_CLICKREPEAT)):
		switch (m_eState) {
		case FIRSTARROW_CLICK:
			ScrollLineUp();
			break;
		case LASTARROW_CLICK:
			ScrollLineDown();
			break;
		case FIRSTCHANNEL_CLICK:
		case LASTCHANNEL_CLICK: {
			POINT pt;
			::GetCursorPos(&pt);
			auto rcThumb = GetThumbRect(true);
			GetParent().ClientToScreen(rcThumb);

			const auto lCursor = IsVert() ? pt.y : pt.x;
			if (m_eState == FIRSTCHANNEL_CLICK && lCursor < (IsVert() ? rcThumb.top : rcThumb.left)) {
				ScrollPageUp();
			}
			else if (m_eState == LASTCHANNEL_CLICK && lCursor > (IsVert() ? rcThumb.bottom : rcThumb.right)) {
				ScrollPageDown();
			}
			break;
		}
		default:
			break;
		}
		break;
	default:
		break;
	}

	return 0;
}