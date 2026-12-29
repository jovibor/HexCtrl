/********************************************************************
* Copyright © 2018-present Jovibor https://github.com/jovibor/      *
* Official git repository: https://github.com/jovibor/ListEx/       *
* This code is available under the "MIT License".                   *
********************************************************************/
module;
#include <SDKDDKVer.h>
#include <shlwapi.h>
#include <uxtheme.h>
#include <commctrl.h>
#include <algorithm>
#include <cassert>
#include <cwchar>
#include <chrono>
#include <format>
#include <memory>
#include <optional>
#include <ranges>
#include <ratio>
#include <span>
#include <string>
#include <vector>
export module HexCtrl_ListEx;

#pragma comment(lib, "Comctl32.lib")
#pragma comment(lib, "Shlwapi.lib") //StrToInt64ExW().
#pragma comment(lib, "UxTheme.lib") //SetWindowTheme().
//Setting manifest for the ComCtl32.dll version 6.
#pragma comment(linker,"/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' \
version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

namespace HEXCTRL::LISTEX::GDIUT {
	auto DefSubclassProc(const MSG& msg) -> LRESULT {
		return ::DefSubclassProc(msg.hwnd, msg.message, msg.wParam, msg.lParam);
	}

	//Replicates GET_X_LPARAM macro from the windowsx.h.
	[[nodiscard]] constexpr int GetXLPARAM(LPARAM lParam) {
		return static_cast<int>(static_cast<short>(static_cast<DWORD_PTR>(lParam) & 0xFFFFU));
	}

	[[nodiscard]] constexpr int GetYLPARAM(LPARAM lParam) {
		return GetXLPARAM(static_cast<DWORD_PTR>(lParam) >> 16);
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
}

export namespace HEXCTRL::LISTEX { //Public interface and structs.
	/****************************************************************
	* EListExSortMode - Sorting mode.                               *
	****************************************************************/
	enum class EListExSortMode : std::uint8_t {
		SORT_LEX, SORT_NUMERIC
	};

	/****************************************************************
	* LISTEXCOLOR - colors for the cell.                            *
	****************************************************************/
	struct LISTEXCOLOR {
		COLORREF clrBk { CLR_INVALID };   //Bk color.
		COLORREF clrText { CLR_INVALID }; //Text color.
	};
	using PLISTEXCOLOR = const LISTEXCOLOR*;

	/**************************************************************************
	* LISTEXTOOLTIPS: struct used in the IListExVirtual::OnListExGetTooltips. *
	**************************************************************************/
	struct LISTEXTOOLTIPS {
		std::wstring_view wsvText;
		std::wstring_view wsvCaption;
	};

	/**********************************************************************************
	* IListExVirtual - Virtual interface for dynamic cell colors, icons, tooltips.    *
	**********************************************************************************/
	class IListExVirtual {
	public:
		virtual ~IListExVirtual() = default;
		[[nodiscard]] virtual auto OnListExGetColors([[maybe_unused]] HWND hWnd,
			[[maybe_unused]] int iItem, [[maybe_unused]] int iSubItem) -> std::optional<LISTEXCOLOR> {
			return std::nullopt;
		}
		[[nodiscard]] virtual auto OnListExGetIcon([[maybe_unused]] HWND hWnd,
			[[maybe_unused]] int iItem, [[maybe_unused]] int iSubItem) -> std::optional<int> {
			return std::nullopt;
		}
		[[nodiscard]] virtual auto OnListExGetTooltips([[maybe_unused]] HWND hWnd,
			[[maybe_unused]] int iItem, [[maybe_unused]] int iSubItem) -> std::optional<LISTEXTOOLTIPS> {
			return std::nullopt;
		}
	};

	/****************************************************************
	* LISTEXDATAINFO - struct for the LISTEX_MSG_SETDATA message.   *
	****************************************************************/
	struct LISTEXDATAINFO {
		NMHDR        hdr { };
		std::wstring wstrData;            //Text that is set, or is about to be set in case of LISTEX_MSG_EDITBEFORETEXT.
		HWND         hWndEdit { };        //Handle of the edit box control.
		int          iItem { };
		int          iSubItem { };
		bool         fAllowEdit { true }; //Allow cell editing or not, in case of LISTEX_MSG_EDITBEGIN.
	};
	using PLISTEXDATAINFO = LISTEXDATAINFO*;

	/****************************************************************
	* LISTEXLINKINFO - struct for the LISTEX_MSG_LINKCLICK message. *
	****************************************************************/
	struct LISTEXLINKINFO {
		NMHDR        hdr { };
		std::wstring wstrLinkText; //Link text.
		POINT        ptClick { };  //A point where the link was clicked.
		int          iItem { };
		int          iSubItem { };
	};
	using PLISTEXLINKINFO = LISTEXLINKINFO*;

	/**********************************************************************************
	* LISTEXCOLORS - All CListEx colors.                                              *
	**********************************************************************************/
	struct LISTEXCOLORS {
		COLORREF clrListText { GetSysColor(COLOR_WINDOWTEXT) };       //List text color.
		COLORREF clrListTextLink { RGB(0, 0, 200) };                  //List hyperlink text color.
		COLORREF clrListTextSel { GetSysColor(COLOR_HIGHLIGHTTEXT) }; //Selected item text color.
		COLORREF clrListTextLinkSel { RGB(250, 250, 250) };           //List hyperlink text color in selected cell.
		COLORREF clrListBkOdd { GetSysColor(COLOR_WINDOW) };          //List Bk color of the odd rows.
		COLORREF clrListBkEven { GetSysColor(COLOR_WINDOW) };         //List Bk color of the even rows.
		COLORREF clrListBkSel { GetSysColor(COLOR_HIGHLIGHT) };       //Selected item bk color.
		COLORREF clrListGrid { RGB(220, 220, 220) };                  //List grid color.
		COLORREF clrTooltipText { CLR_INVALID };                      //Tooltip text color, CLR_INVALID for current Theme color.
		COLORREF clrTooltipBk { CLR_INVALID };                        //Tooltip bk color, CLR_INVALID for current Theme color.
		COLORREF clrHdrText { GetSysColor(COLOR_WINDOWTEXT) };        //List header text color.
		COLORREF clrHdrBk { GetSysColor(COLOR_WINDOW) };              //List header bk color.
		COLORREF clrHdrHglInact { GetSysColor(COLOR_GRADIENTINACTIVECAPTION) };//Header highlight inactive.
		COLORREF clrHdrHglAct { GetSysColor(COLOR_GRADIENTACTIVECAPTION) };    //Header highlight active.
		COLORREF clrNWABk { GetSysColor(COLOR_WINDOW) };              //Bk of Non Working Area.
	};
	using PCLISTEXCOLORS = const LISTEXCOLORS*;

	/**********************************************************************************
	* LISTEXCREATE - Main initialization helper struct for CListEx::Create method.    *
	**********************************************************************************/
	struct LISTEXCREATE {
		HWND            hWndParent { };          //Parent window.
		PCLISTEXCOLORS  pColors { };             //CListEx colors.
		IListExVirtual* pVirtual { };            //Virtual interface pointer.
		const LOGFONTW* pLFList { };             //CListEx LOGFONT.
		const LOGFONTW* pLFHdr { };              //Header LOGFONT.
		RECT            rect { };                //Initial rect.
		POINT           ptTTOffset { .x { 3 }, .y { -20 } }; //Tooltip offset from a cursor pos. Doesn't work for TTS_BALLOON.
		UINT            uID { };                 //CListEx Control ID.
		DWORD           dwStyle { };             //Window styles.
		DWORD           dwExStyle { };           //Extended window styles.
		DWORD           dwTTStyleCell { };       //Cell's tooltip Window styles.
		DWORD           dwTTStyleLink { };       //Link's tooltip Window styles.
		DWORD           dwTTDelayTime { };       //Tooltip delay before showing up, in ms.
		DWORD           dwTTShowTime { 5000 };   //Tooltip show up time, in ms.
		DWORD           dwGridWidth { 1 };       //Width of the list grid.
		DWORD           dwHdrHeight { };         //Header height.
		float           flSizeFontList { 9.F };  //List font size in logical points.
		float           flSizeFontHdr { 9.F };   //Header font size in logical points.
		bool            fDialogCtrl { false };   //If it's a list within dialog?
		bool            fSortable { false };     //Is list sortable, by clicking on the header column?
		bool            fLinks { false };        //Enable links support.
		bool            fLinkUnderline { true }; //Links are displayed underlined or not.
		bool            fLinkTooltip { true };   //Show links' toolips or not.
		bool            fLinkCursor { true };    //Show hand cursor when hovering over a link or not.
		bool            fHighLatency { false };  //Do not redraw window until scroll thumb is released.
		bool            fEditSingleClick { false }; //Cells editable with single mouse click or double?
	};

	/********************************************
	* LISTEXHDRICON - Icon for header column.   *
	********************************************/
	struct LISTEXHDRICON {
		POINT pt { };              //Coords of the icon's top-left corner in the header item's rect.
		int   iIndex { -1 };       //Icon index in the header's image list.
		bool  fClickable { true }; //Is icon sending LISTEX_MSG_HDRICONCLICK message when clicked.
	};

	//WM_NOTIFY codes (NMHDR.code values).

	constexpr auto LISTEX_MSG_EDITBEGIN { 0x1000U };    //Edit in-place box is about to display.
	constexpr auto LISTEX_MSG_HDRICONCLICK { 0x1001U }; //Header's icon has been clicked.
	constexpr auto LISTEX_MSG_HDRRBTNDOWN { 0x1002U };  //Header's WM_RBUTTONDOWN message.
	constexpr auto LISTEX_MSG_HDRRBTNUP { 0x1003U };    //Header's WM_RBUTTONUP message.
	constexpr auto LISTEX_MSG_LINKCLICK { 0x1004U };    //Hyperlink has been clicked.
	constexpr auto LISTEX_MSG_SETDATA { 0x1005U };      //Item text has been edited/changed.
}

namespace HEXCTRL::LISTEX {
	class CListExHdr final {
	public:
		CListExHdr() = default;
		CListExHdr(const CListExHdr&) = delete;
		CListExHdr& operator=(const CListExHdr&) = delete;
		CListExHdr(CListExHdr&&) = delete;
		CListExHdr& operator=(CListExHdr&&) = delete;
		~CListExHdr();
		[[nodiscard]] auto GetClientRect()const -> RECT;
		[[nodiscard]] auto GetDataAlign(int iColumn)const -> int;
		[[nodiscard]] auto GetHeight()const -> DWORD;
		[[nodiscard]] auto GetHiddenCount()const -> UINT;
		[[nodiscard]] auto GetImageList(int iList = HDSIL_NORMAL)const -> HIMAGELIST;
		bool GetItem(int iColumn, HDITEMW* pHDI)const;
		[[nodiscard]] int GetItemCount()const;
		[[nodiscard]] auto GetItemRect(int iColumn)const -> RECT;
		[[nodiscard]] auto GetItemWidth(int iColumn)const -> int;
		[[nodiscard]] auto GetLastVisibleColumn()const -> int;
		[[nodiscard]] bool GetSortAscending()const;
		[[nodiscard]] auto GetSortColumn()const -> int;
		[[nodiscard]] auto GetSortMode(int iColumn)const -> std::optional<EListExSortMode>;
		void HideColumn(int iColumn, bool fHide);
		[[nodiscard]] bool IsEditable(int iColumn)const;
		[[nodiscard]] bool IsHidden(int iColumn)const; //Column index.
		[[nodiscard]] bool IsSortable()const;            //Is list sortable or not.
		[[nodiscard]] bool IsSortable(int iColumn)const; //Is column sortable or not.
		void OnEndDrag(int iItem, int iNewOrder);
		void OnInsertColumn(int iNewIndex);
		void RedrawWindow()const;
		void ResetSort();
		void SetColors(const LISTEXCOLORS& lcs);
		void SetColor(int iColumn, LISTEXCOLOR clr);
		void SetDataAlign(int iColumn, int iAlign);
		void SetEditable(int iColumn, bool fEditable);
		void SetFont(const LOGFONTW& lf);
		void SetHeight(DWORD dwHeight);
		void SetIcon(int iColumn, const LISTEXHDRICON& hi);
		void SetImageList(HIMAGELIST pList, int iList = HDSIL_NORMAL);
		void SetItem(int iColumn, const HDITEMW& hdi);
		void SetItemWidth(int iColumn, int iWidth);
		void SetSortable(bool fSortable);
		void SetSortMode(int iColumn, bool fSortable, EListExSortMode eSortMode);
		void SortColumn(int iColumn, bool fAscending);
		void SortColumn(int iColumn);
		void SubclassHeader(HWND hWndHeader);
	private:
		struct COLUMNDATA;
		void AddColumnData(const COLUMNDATA& data);
		[[nodiscard]] auto ColumnIndexToID(int iColumn)const -> std::uint32_t; //Returns unique internal column ID (> 0).
		[[nodiscard]] auto ColumnIDToIndex(std::uint32_t uID)const -> int;
		[[nodiscard]] auto EnsureColumnData(int iColumn) -> COLUMNDATA*;
		[[nodiscard]] auto FontPointsFromScaledPixels(long iSizePixels)const -> float;  //Get font size in points from size in scaled pixels.
		[[nodiscard]] auto FontScaledPixelsFromPoints(float flSizePoints)const -> long; //Get font size in scaled pixels from size in points.
		[[nodiscard]] auto GetColor(std::uint32_t ID)const -> PLISTEXCOLOR;
		[[nodiscard]] auto GetData(std::uint32_t uID) -> COLUMNDATA*;
		[[nodiscard]] auto GetData(std::uint32_t uID)const -> const COLUMNDATA*;
		[[nodiscard]] auto GetDPIScale()const -> float;
		[[nodiscard]] long GetFontSizeInPixels()const;
		[[nodiscard]] auto GetListParent()const -> HWND;
		[[nodiscard]] auto GetParent()const -> HWND;
		[[nodiscard]] auto HitTest(HDHITTESTINFO& hti)const -> int;
		[[nodiscard]] bool IsEditableID(std::uint32_t ID)const;
		[[nodiscard]] bool IsHiddenID(std::uint32_t ID)const; //Internal ColumnID.
		[[nodiscard]] bool IsSortableID(std::uint32_t ID)const;
		[[nodiscard]] bool IsWindow()const;
		void OnDrawItem(HDC hDC, int iItem, RECT rc, bool fPressed, bool fHighl, bool fLastVisible = false);
		auto ProcessMsg(const MSG& msg) -> LRESULT;
		void SetFontSizeInPoints(float flSizePoints);
		void SyncColumnOrder()const;
		void UpdateDPIScale();
		void UpdateLastVisibleColumn();
		auto WMDestroy() -> LRESULT;
		auto WMDPIChangedAfterParent() -> LRESULT;
		auto WMHDMDeleteItem(const MSG& msg) -> LRESULT;
		auto WMHDMInsertItem(const MSG& msg) -> LRESULT;
		auto WMHDMLayout(const MSG& msg) -> LRESULT;
		auto WMLButtonDown(const MSG& msg) -> LRESULT;
		auto WMLButtonUp(const MSG& msg) -> LRESULT;
		auto WMMouseLeave() -> LRESULT;
		auto WMMouseMove(const MSG& msg) -> LRESULT;
		auto WMPaint() -> LRESULT;
		auto WMRButtonUp(const MSG& msg) -> LRESULT;
		auto WMRButtonDown(const MSG& msg) -> LRESULT;
		static auto CALLBACK SubclassProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam,
					UINT_PTR uIDSubclass, DWORD_PTR dwRefData)->LRESULT;
	private:
		struct COLUMNDATA {
			std::uint32_t u32ColumnID { };   //Internal unique ID.
			LISTEXHDRICON hi;                //Column icon data (hi.iIndex == -1 if none).
			LISTEXCOLOR clr;                 //Column colors, text/bk.
			std::optional<EListExSortMode> optSortMode; //Per-column sort mode, if overridden.
			std::optional<int> optHideWidth; //Saved column width when hidden.
			int  iDataAlign { LVCFMT_LEFT };
			bool fIconLMPressed { false };   //Left mouse button pressed on icon atm.
			bool fEditable { false };
			bool fSortable { true };
		};
		std::vector<COLUMNDATA> m_vecColumnData;
		std::vector<UINT> m_vecColOrder; //Canonical visual order of column IDs (visible + hidden).
		GDIUT::CBackBufferDC m_BackBuf;
		HWND m_hWnd { };         //Header window.
		HFONT m_hFntHdr { };
		HPEN m_hPenArrow { };
		HPEN m_hPenGrid { };
		COLORREF m_clrBkNWA { }; //Bk of non working area.
		COLORREF m_clrText { };
		COLORREF m_clrBk { };
		COLORREF m_clrHglInactive { };
		COLORREF m_clrHglActive { };
		DWORD m_dwHdrHeight { 19 }; //Standard (default) height.
		UINT m_uNextColumnID { 1 }; //Monotonic internal ID generator.
		UINT m_uSortColumn { 0 };   //ColumnID to draw sorting triangle at. 0 is to avoid triangle before first clicking.
		int  m_iHoverItem { -1 };
		int m_iLastVisibleCol { -1 };
		float m_flDPIScale { 1.0F };
		bool m_fSortable { false }; //List-is-sortable global flog. Needed to draw sortable triangle.
		bool m_fSortAscending { };  //Sorting type.
		bool m_fLMousePressed { };
		bool m_fMouseTracked { false };
	};
}

using namespace HEXCTRL::LISTEX;


CListExHdr::~CListExHdr() {
	if (IsWindow()) {
		::RemoveWindowSubclass(m_hWnd, SubclassProc, reinterpret_cast<UINT_PTR>(this));
		WMDestroy();
	}
}

auto CListExHdr::GetClientRect()const->RECT {
	assert(IsWindow());
	RECT rc;
	::GetClientRect(m_hWnd, &rc);
	return rc;
}

auto CListExHdr::GetDataAlign(int iColumn)const->int {
	if (const auto pData = GetData(ColumnIndexToID(iColumn)); pData != nullptr) {
		return pData->iDataAlign;
	}

	return -1;
}

auto CListExHdr::GetHeight()const->DWORD {
	return m_dwHdrHeight;
}

UINT CListExHdr::GetHiddenCount()const {
	return static_cast<UINT>(std::ranges::count_if(m_vecColumnData,
		[](const COLUMNDATA& ref) { return ref.optHideWidth.has_value(); }));
}

auto CListExHdr::GetImageList(int iList)const->HIMAGELIST {
	assert(IsWindow());
	return reinterpret_cast<HIMAGELIST>(::SendMessageW(m_hWnd, HDM_GETIMAGELIST, iList, 0L));
}

bool CListExHdr::GetItem(int iColumn, HDITEMW* pHDI)const {
	assert(IsWindow());
	return ::SendMessageW(m_hWnd, HDM_GETITEMW, iColumn, reinterpret_cast<LPARAM>(pHDI)) != FALSE;
}

auto CListExHdr::GetItemCount()const->int {
	assert(IsWindow());
	return static_cast<int>(m_vecColumnData.size());
}

auto CListExHdr::GetItemRect(int iColumn)const->RECT {
	RECT rc;
	::SendMessageW(m_hWnd, HDM_GETITEMRECT, iColumn, reinterpret_cast<LPARAM>(&rc));
	return rc;
}

auto CListExHdr::GetItemWidth(int iColumn)const->int {
	HDITEMW hdi { .mask { HDI_WIDTH } };
	GetItem(iColumn, &hdi);
	return hdi.cxy;
}

auto CListExHdr::GetLastVisibleColumn()const->int {
	return m_iLastVisibleCol;
}

bool CListExHdr::GetSortAscending()const {
	return m_fSortAscending;
}

auto CListExHdr::GetSortColumn()const->int {
	return ColumnIDToIndex(m_uSortColumn);
}

auto CListExHdr::GetSortMode(int iColumn)const->std::optional<EListExSortMode> {
	if (const auto pData = GetData(ColumnIndexToID(iColumn)); pData != nullptr) {
		return pData->optSortMode;
	}
	return std::nullopt;
}

void CListExHdr::HideColumn(int iColumn, bool fHide) {
	const auto iColumnsCount = GetItemCount();
	if (iColumn < 0 || iColumn >= iColumnsCount) {
		return;
	}

	const auto ID = ColumnIndexToID(iColumn);
	auto pData = GetData(ID);
	if (pData == nullptr) {
		assert(false);
		return;
	}

	HDITEMW hdi { .mask { HDI_WIDTH } };
	GetItem(iColumn, &hdi);

	if (fHide) { //Hide column.
		if (pData->optHideWidth.has_value()) { //Already hidden.
			return;
		}
		//Store width normalized to 96-DPI logical pixels so it stays valid across any DPI changes.
		pData->optHideWidth = std::lround(hdi.cxy / GetDPIScale());
		hdi.cxy = 0;
		SetItem(iColumn, hdi);
	}
	else { //Show column.
		if (!pData->optHideWidth.has_value()) { //Not hidden.
			return;
		}
		hdi.cxy = std::lround(*pData->optHideWidth * GetDPIScale());
		pData->optHideWidth.reset();
		SetItem(iColumn, hdi);
	}

	SyncColumnOrder();
	UpdateLastVisibleColumn();
	RedrawWindow();
}

bool CListExHdr::IsEditable(int iColumn)const {
	return IsEditableID(ColumnIndexToID(iColumn));
}

bool CListExHdr::IsHidden(int iColumn)const {
	return IsHiddenID(ColumnIndexToID(iColumn));
}

bool CListExHdr::IsSortable()const {
	return m_fSortable;
}

bool CListExHdr::IsSortable(int iColumn)const {
	return IsSortableID(ColumnIndexToID(iColumn));
}

void CListExHdr::OnEndDrag(int iColumn, int iNewOrder) {
	const auto uDraggedID = ColumnIndexToID(iColumn);
	if (uDraggedID == 0 || iNewOrder < 0) {
		return;
	}

	//Remove the dragged column ID from its current canonical position.
	std::erase(m_vecColOrder, uDraggedID);

	//Find the iNewOrder-th visible column in m_vecColOrder and insert uDraggedID right before it.
	int iVisibleCount { 0 };
	auto itInsert = m_vecColOrder.end();
	for (auto it = m_vecColOrder.begin(); it != m_vecColOrder.end(); ++it) {
		if (!IsHiddenID(*it)) {
			if (iVisibleCount == iNewOrder) {
				itInsert = it;
				break;
			}
			++iVisibleCount;
		}
	}

	m_vecColOrder.insert(itInsert, uDraggedID);
	UpdateLastVisibleColumn();
}

void CListExHdr::OnInsertColumn(int iNewIndex) {
	if (iNewIndex < 0 || iNewIndex >= GetItemCount() || GetHiddenCount() == 0) {
		return;
	}

	SyncColumnOrder();
}

void CListExHdr::RedrawWindow()const {
	assert(IsWindow());
	::RedrawWindow(m_hWnd, nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW | RDW_ERASE);
}

void CListExHdr::ResetSort() {
	SortColumn(-1, false);
}

void CListExHdr::SetColors(const LISTEXCOLORS& lcs) {
	m_clrText = lcs.clrHdrText;
	m_clrBk = lcs.clrHdrBk;
	m_clrBkNWA = lcs.clrNWABk;
	m_clrHglInactive = lcs.clrHdrHglInact;
	m_clrHglActive = lcs.clrHdrHglAct;

	for (auto& col : m_vecColumnData) {
		col.clr.clrText = m_clrText;
		col.clr.clrBk = m_clrBk;
	}

	::DeleteObject(m_hPenGrid);
	m_hPenGrid = ::CreatePen(PS_SOLID, 2, lcs.clrListGrid);

	RedrawWindow();
}

void CListExHdr::SetColor(int iColumn, LISTEXCOLOR clr) {
	if (const auto pData = EnsureColumnData(iColumn); pData != nullptr) {
		pData->clr = { .clrBk { clr.clrBk }, .clrText { clr.clrText == CLR_INVALID ? m_clrText : clr.clrText } };
		RedrawWindow();
	}
}

void CListExHdr::SetDataAlign(int iColumn, int iAlign) {
	if (const auto pData = EnsureColumnData(iColumn); pData != nullptr) {
		pData->iDataAlign = iAlign;
	}
}

void CListExHdr::SetEditable(int iColumn, bool fEditable) {
	if (const auto pData = EnsureColumnData(iColumn); pData != nullptr) {
		pData->fEditable = fEditable;
	}
}

void CListExHdr::SetIcon(int iColumn, const LISTEXHDRICON& hi) {
	if (const auto pData = EnsureColumnData(iColumn); pData != nullptr) {
		pData->hi = hi;
		RedrawWindow();
	}
}

void CListExHdr::SetSortMode(int iColumn, bool fSortable, EListExSortMode eSortMode) {
	if (const auto pData = EnsureColumnData(iColumn); pData != nullptr) {
		pData->fSortable = fSortable;
		pData->optSortMode = eSortMode;
	}
}

void CListExHdr::SetFont(const LOGFONTW& lf) {
	::DeleteObject(m_hFntHdr);
	m_hFntHdr = ::CreateFontIndirectW(&lf);

	//If new font's height is higher than current height, we adjust current height as well.
	TEXTMETRICW tm;
	const auto hDC = ::GetDC(m_hWnd);
	const auto hOldFont = ::SelectObject(hDC, m_hFntHdr);
	::GetTextMetricsW(hDC, &tm);
	::SelectObject(hDC, hOldFont);
	::ReleaseDC(m_hWnd, hDC);
	const DWORD dwHeightFont = tm.tmHeight + tm.tmExternalLeading + 4;
	if (dwHeightFont > m_dwHdrHeight) {
		SetHeight(dwHeightFont);
	}
	else {
		RedrawWindow();
	}
}

void CListExHdr::SetHeight(DWORD dwHeight) {
	m_dwHdrHeight = dwHeight;
	::SendMessageW(GetParent(), LVM_UPDATE, 0L, 0L); //To update header's layout.
	RedrawWindow();
}

void CListExHdr::SetImageList(HIMAGELIST pList, int iList) {
	::SendMessageW(m_hWnd, HDM_SETIMAGELIST, iList, reinterpret_cast<LPARAM>(pList));
}

void CListExHdr::SetItem(int iColumn, const HDITEMW& hdi) {
	assert(IsWindow());
	::SendMessageW(m_hWnd, HDM_SETITEMW, iColumn, reinterpret_cast<LPARAM>(&hdi));
}

void CListExHdr::SetItemWidth(int iColumn, int iWidth) {
	const HDITEMW hdi { .mask { HDI_WIDTH }, .cxy { iWidth } };
	SetItem(iColumn, hdi);
}

void CListExHdr::SetSortable(bool fSortable) {
	m_fSortable = fSortable;
	RedrawWindow();
}

void CListExHdr::SortColumn(int iColumn, bool fAscending) {
	if (iColumn < 0 || !IsSortable(iColumn)) {
		m_uSortColumn = 0;
		m_fSortAscending = false;
		RedrawWindow();
		return;
	}

	const auto uID = ColumnIndexToID(iColumn);
	assert(uID > 0);
	if (uID == 0) {
		return;
	}

	m_uSortColumn = uID;
	m_fSortAscending = fAscending;
	RedrawWindow();
}

void CListExHdr::SortColumn(int iColumn) {
	const auto fAscending = (iColumn == GetSortColumn()) ? !m_fSortAscending : true;
	SortColumn(iColumn, fAscending);
}

void CListExHdr::SubclassHeader(HWND hWndHeader) {
	assert(hWndHeader != nullptr);
	::SetWindowSubclass(hWndHeader, SubclassProc, reinterpret_cast<UINT_PTR>(this), 0);
	m_hWnd = hWndHeader;
	m_hPenArrow = ::CreatePen(PS_SOLID, 1, RGB(90, 90, 90));
	m_hPenGrid = ::CreatePen(PS_SOLID, 2, ::GetSysColor(COLOR_3DFACE));
	UpdateDPIScale();
}


//CListExHdr private methods.

void CListExHdr::AddColumnData(const COLUMNDATA& data) {
	m_vecColumnData.emplace_back(data);
}

auto CListExHdr::ColumnIndexToID(int iColumn)const->std::uint32_t {
	if (iColumn < 0 || static_cast<std::size_t>(iColumn) >= m_vecColumnData.size()) {
		return 0;
	}
	return m_vecColumnData[iColumn].u32ColumnID;
}

auto CListExHdr::ColumnIDToIndex(std::uint32_t u32ID)const->int {
	if (u32ID == 0) {
		return -1;
	}
	if (const auto it = std::ranges::find(m_vecColumnData, u32ID, &COLUMNDATA::u32ColumnID); it != m_vecColumnData.end()) {
		return static_cast<int>(it - m_vecColumnData.begin());
	}
	return -1;
}

auto CListExHdr::EnsureColumnData(int iColumn)->COLUMNDATA* {
	const auto uID = ColumnIndexToID(iColumn);
	assert(uID > 0);
	if (uID == 0) {
		return nullptr;
	}

	if (const auto pData = GetData(uID); pData != nullptr) {
		return pData;
	}

	AddColumnData({ .u32ColumnID { uID }, .clr { .clrBk { m_clrBk }, .clrText { m_clrText } } });
	return &m_vecColumnData.back();
}

auto CListExHdr::FontPointsFromScaledPixels(long iSizePixels)const->float {
	return GDIUT::FontPointsFromPixels(iSizePixels) / GetDPIScale();
}

auto CListExHdr::FontScaledPixelsFromPoints(float flSizePoints)const->long {
	return std::lround(GDIUT::FontPixelsFromPoints(flSizePoints) * GetDPIScale());
}

auto CListExHdr::GetColor(std::uint32_t u32ColumnID)const->PLISTEXCOLOR {
	const auto pData = GetData(u32ColumnID);
	return pData != nullptr ? &pData->clr : nullptr;
}

auto CListExHdr::GetData(std::uint32_t u32ColumnID)->COLUMNDATA* {
	const auto it = std::ranges::find(m_vecColumnData, u32ColumnID, &COLUMNDATA::u32ColumnID);
	return it == m_vecColumnData.end() ? nullptr : &*it;
}

auto CListExHdr::GetData(std::uint32_t u32ColumnID)const->const COLUMNDATA* {
	const auto it = std::ranges::find(m_vecColumnData, u32ColumnID, &COLUMNDATA::u32ColumnID);
	return it == m_vecColumnData.end() ? nullptr : &*it;
}

auto CListExHdr::GetDPIScale()const->float {
	return m_flDPIScale;
}

long CListExHdr::GetFontSizeInPixels() const {
	LOGFONTW lf { };
	::GetObjectW(m_hFntHdr, sizeof(lf), &lf);
	return lf.lfHeight;
}

auto CListExHdr::GetListParent()const->HWND {
	const auto hWnd = GetParent();
	assert(hWnd != nullptr);
	return ::GetParent(hWnd);
}

auto CListExHdr::GetParent()const->HWND {
	assert(IsWindow());
	return ::GetParent(m_hWnd);
}

auto CListExHdr::HitTest(HDHITTESTINFO& hti)const->int {
	assert(IsWindow());
	return static_cast<int>(::SendMessageW(m_hWnd, HDM_HITTEST, 0, reinterpret_cast<LPARAM>(&hti)));
}

bool CListExHdr::IsEditableID(std::uint32_t u32ColumnID)const {
	const auto pData = GetData(u32ColumnID);
	return pData != nullptr && pData->fEditable; //It's editable only if found explicitly as true.
}

bool CListExHdr::IsHiddenID(std::uint32_t u32ColumnID)const {
	const auto pData = GetData(u32ColumnID);
	return pData != nullptr && pData->optHideWidth.has_value();
}

bool CListExHdr::IsSortableID(std::uint32_t u32ColumnID)const {
	const auto pData = GetData(u32ColumnID);
	return pData == nullptr || pData->fSortable; //It's sortable unless found explicitly as false.
}

bool CListExHdr::IsWindow()const {
	return ::IsWindow(m_hWnd);
}

void CListExHdr::OnDrawItem(HDC hDC, int iItem, RECT rc, bool fPressed, bool fHighl, bool fLastVisible) {
	const GDIUT::CRect rcOrig(rc);
	const GDIUT::CDC dc(hDC);
	//Non working area after last column. Or if column is resized to zero width.
	if (iItem < 0 || rcOrig.IsRectEmpty()) {
		dc.FillSolidRect(rcOrig, m_clrBkNWA);
		return;
	}

	const auto ID = ColumnIndexToID(iItem);
	const auto pClr = GetColor(ID);
	const auto clrText { pClr != nullptr ? pClr->clrText : m_clrText };
	const auto clrBk { fHighl ? (fPressed ? m_clrHglActive : m_clrHglInactive)
		: (pClr != nullptr ? pClr->clrBk : m_clrBk) };

	dc.FillSolidRect(rcOrig, clrBk);
	dc.SetTextColor(clrText);
	dc.SelectObject(m_hFntHdr);

	//Set item's text buffer first char to zero, then getting item's text and Draw it.
	std::wstring wstrText(256, L'\0');
	HDITEMW hdItem { .mask { HDI_FORMAT | HDI_TEXT }, .pszText { wstrText.data() },
		.cchTextMax { static_cast<int>(wstrText.size()) } };
	GetItem(iItem, &hdItem);
	wstrText.resize(std::wcslen(wstrText.data()));

	//Draw icon for column, if any.
	auto iTextIndentLeft { 5 }; //Left text indent.
	if (const auto pData = GetData(ID); pData != nullptr && pData->hi.iIndex != -1 && GetImageList() != nullptr) {
		const auto pImgList = GetImageList(HDSIL_NORMAL);
		int iCX { };
		int iCY { };
		::ImageList_GetIconSize(pImgList, &iCX, &iCY); //Icon dimensions.
		const auto pt = rcOrig.TopLeft() + pData->hi.pt;
		::ImageList_DrawEx(pImgList, pData->hi.iIndex, dc, pt.x, pt.y, 0, 0, CLR_NONE, CLR_NONE, ILD_NORMAL);
		iTextIndentLeft += pData->hi.pt.x + iCX;
	}

	UINT uFormat { DT_LEFT };
	switch (hdItem.fmt & HDF_JUSTIFYMASK) {
	case HDF_CENTER:
		uFormat = DT_CENTER;
		break;
	case HDF_RIGHT:
		uFormat = DT_RIGHT;
		break;
	default:
		break;
	}

	constexpr auto iTextIndentRight { 4 };
	GDIUT::CRect rcText { rcOrig.left + iTextIndentLeft, rcOrig.top, rcOrig.right - iTextIndentRight, rcOrig.bottom };
	if (wstrText.find(L'\n') != std::wstring::npos) {
		//If it's multiline text, first - calculate rect for the text,
		//with DT_CALCRECT flag (not drawing anything),
		//and then calculate rect for final vertical text alignment.
		GDIUT::CRect rcCalcText;
		dc.DrawTextW(wstrText, rcCalcText, uFormat | DT_CALCRECT);
		rcText.top = rcOrig.top + (rcText.Height() - rcCalcText.Height()) / 2;
	}
	else {
		uFormat |= DT_VCENTER | DT_SINGLELINE;
	}

	//Draw Header Text.
	dc.DrawTextW(wstrText, rcText, uFormat);

	//Draw sortable triangle (arrow).
	if (m_fSortable && IsSortableID(ID) && ID == m_uSortColumn) {
		dc.SelectObject(m_hPenArrow);
		dc.SelectObject(::GetSysColorBrush(COLOR_3DFACE));

		if (m_fSortAscending) { //Draw the UP arrow.
			const auto lXTop = static_cast<long>(10 * m_flDPIScale);
			const auto lYTop = static_cast<long>(3 * m_flDPIScale);
			const auto lXLeft = static_cast<long>(15 * m_flDPIScale);
			const auto lXRight = static_cast<long>(5 * m_flDPIScale);
			const auto lYLeftRight = static_cast<long>(8 * m_flDPIScale);
			const POINT arrPt[] { { .x { rcOrig.right - lXTop }, .y { lYTop } },
				{ .x { rcOrig.right - lXLeft }, .y { lYLeftRight } },
				{ .x { rcOrig.right - lXRight }, .y { lYLeftRight } } };
			dc.Polygon(arrPt, 3);
		}
		else { //Draw the DOWN arrow.
			const auto lXLeft = static_cast<long>(15 * m_flDPIScale);
			const auto lXRight = static_cast<long>(5 * m_flDPIScale);
			const auto lYLeftRight = static_cast<long>(3 * m_flDPIScale);
			const auto lXBottom = static_cast<long>(10 * m_flDPIScale);
			const auto lYBottom = static_cast<long>(8 * m_flDPIScale);
			const POINT arrPt[] { { .x { rcOrig.right - lXLeft }, .y { lYLeftRight } },
				{ .x { rcOrig.right - lXRight }, .y { lYLeftRight } },
				{ .x { rcOrig.right - lXBottom }, .y { lYBottom } }, };
			dc.Polygon(arrPt, 3);
		}
	}

	dc.SelectObject(m_hPenGrid);
	dc.MoveTo(rcOrig.TopLeft());
	dc.LineTo(rcOrig.left, rcOrig.bottom);
	if (fLastVisible) { //Last visible item.
		dc.MoveTo(rcOrig.right, rcOrig.top);
		dc.LineTo(rcOrig.BottomRight());
	}
}

auto CListExHdr::ProcessMsg(const MSG& msg)->LRESULT {
	switch (msg.message) {
	case HDM_DELETEITEM: return WMHDMDeleteItem(msg);
	case HDM_INSERTITEMA:
	case HDM_INSERTITEMW: return WMHDMInsertItem(msg);
	case HDM_LAYOUT: return WMHDMLayout(msg);
	case WM_DESTROY: return WMDestroy();
	case WM_DPICHANGED_AFTERPARENT: return WMDPIChangedAfterParent();
	case WM_LBUTTONDOWN: return WMLButtonDown(msg);
	case WM_LBUTTONUP: return WMLButtonUp(msg);
	case WM_MOUSELEAVE: return WMMouseLeave();
	case WM_MOUSEMOVE: return WMMouseMove(msg);
	case WM_PAINT: return WMPaint();
	case WM_RBUTTONDOWN: return WMRButtonDown(msg);
	case WM_RBUTTONUP: return WMRButtonUp(msg);
	default: return GDIUT::DefSubclassProc(msg);
	}
}

void CListExHdr::SetFontSizeInPoints(float flSizePoints) {
	//Prevent font size from being too small or too big.
	if (flSizePoints < 4.F || flSizePoints > 64.F) {
		return;
	}

	LOGFONTW lf { };
	::GetObjectW(m_hFntHdr, sizeof(lf), &lf);
	lf.lfHeight = -FontScaledPixelsFromPoints(flSizePoints);
	SetFont(lf);
}

void CListExHdr::SyncColumnOrder()const {
	const auto iCols = GetItemCount();
	if (iCols <= 0) {
		return;
	}

	std::vector<int> vecOrder;
	vecOrder.reserve(iCols);

	//First add all visible columns in their canonical order.
	for (const auto uID : m_vecColOrder) {
		if (!IsHiddenID(uID)) {
			if (const auto iIdx = ColumnIDToIndex(uID); iIdx >= 0) {
				vecOrder.emplace_back(iIdx);
			}
		}
	}

	//Then append all hidden columns at the end.
	for (const auto uID : m_vecColOrder) {
		if (IsHiddenID(uID)) {
			if (const auto iIdx = ColumnIDToIndex(uID); iIdx >= 0) {
				vecOrder.emplace_back(iIdx);
			}
		}
	}

	if (static_cast<int>(vecOrder.size()) == iCols) {
		ListView_SetColumnOrderArray(GetParent(), iCols, vecOrder.data());
	}
}

void CListExHdr::UpdateDPIScale() {
	m_flDPIScale = GDIUT::GetDPIScaleForHWND(m_hWnd);
}

void CListExHdr::UpdateLastVisibleColumn() {
	m_iLastVisibleCol = -1;
	for (const auto uID : m_vecColOrder | std::views::reverse) {
		if (!IsHiddenID(uID)) {
			m_iLastVisibleCol = ColumnIDToIndex(uID);
			break;
		}
	}
}

auto CListExHdr::WMDestroy()->LRESULT {
	m_vecColumnData.clear();
	m_vecColOrder.clear();
	::DeleteObject(m_hFntHdr);
	::DeleteObject(m_hPenArrow);
	::DeleteObject(m_hPenGrid);
	m_BackBuf.Release();
	m_hWnd = nullptr;
	m_hFntHdr = nullptr;
	m_hPenArrow = nullptr;
	m_hPenGrid = nullptr;
	m_uNextColumnID = 1;
	m_uSortColumn = 0;
	m_iHoverItem = -1;
	m_iLastVisibleCol = -1;
	m_fMouseTracked = false;
	m_fSortAscending = false;

	return 0;
}

auto CListExHdr::WMDPIChangedAfterParent()->LRESULT {
	const auto hWndList = GetParent();
	const auto iTop = (std::max)(0, static_cast<int>(::SendMessageW(hWndList, LVM_GETTOPINDEX, 0, 0)));
	const auto flScaleOld = GetDPIScale();
	//Capture the current font size in logical points before updating the DPI scale.
	const auto flFontSizePoints = FontPointsFromScaledPixels(GetFontSizeInPixels());

	UpdateDPIScale(); //Set new DPI scale.
	const auto flRatio = GetDPIScale() / flScaleOld;
	//Scale m_dwHdrHeight before SetFontSizeInPoints so SetFont compares against the target height.
	m_dwHdrHeight = static_cast<DWORD>(std::lround(m_dwHdrHeight * flRatio));

	SetFontSizeInPoints(flFontSizePoints);
	SetHeight(m_dwHdrHeight);

	//Adjust visible columns width.
	for (int iItem = 0; iItem < GetItemCount(); ++iItem) {
		if (!IsHidden(iItem)) {
			SetItemWidth(iItem, std::lround(GetItemWidth(iItem) * flRatio));
		}
	}

	//Force SysListView32 to rebuild its internal CLVReportView layout (m_yTop, m_cyItem, and m_ptOrigin)
	//with both the new font height and the new header height already in place.
	::SendMessageW(hWndList, LVM_SETVIEW, LV_VIEW_ICON, 0);
	::SendMessageW(hWndList, LVM_SETVIEW, LV_VIEW_DETAILS, 0);
	if (iTop > 0) {
		::SendMessageW(hWndList, LVM_ENSUREVISIBLE, static_cast<WPARAM>(iTop), MAKELPARAM(FALSE, 0));
	}

	m_BackBuf.Release();

	return 0;
}

auto CListExHdr::WMHDMDeleteItem(const MSG& msg)->LRESULT {
	const auto iIndex = static_cast<int>(msg.wParam);
	const auto uID = ColumnIndexToID(iIndex);
	const auto lRes = GDIUT::DefSubclassProc(msg);
	if (lRes != FALSE && uID > 0) {
		std::erase_if(m_vecColumnData, [=](const COLUMNDATA& ref) { return ref.u32ColumnID == uID; });
		std::erase(m_vecColOrder, uID);
		UpdateLastVisibleColumn();
	}
	return lRes;
}

auto CListExHdr::WMHDMInsertItem(const MSG& msg)->LRESULT {
	const auto iIndex = static_cast<int>(GDIUT::DefSubclassProc(msg));
	if (iIndex >= 0 && static_cast<std::size_t>(iIndex) <= m_vecColumnData.size()) {
		const auto uID = m_uNextColumnID++;
		m_vecColumnData.insert(m_vecColumnData.begin() + iIndex, COLUMNDATA {
			.u32ColumnID { uID }, .clr { .clrBk { m_clrBk }, .clrText { m_clrText } } });
		m_vecColOrder.insert(m_vecColOrder.begin() + iIndex, uID);
		UpdateLastVisibleColumn();
	}
	return iIndex;
}

auto CListExHdr::WMHDMLayout(const MSG& msg)->LRESULT {
	GDIUT::DefSubclassProc(msg);
	const auto pHDL = reinterpret_cast<LPHDLAYOUT>(msg.lParam);
	pHDL->pwpos->cy = GetHeight(); //New header height.
	pHDL->prc->top = GetHeight();  //Decreasing list's height begining by the new header's height.

	return TRUE;
}

auto CListExHdr::WMLButtonDown(const MSG& msg)->LRESULT {
	const POINT pt { .x { GDIUT::GetXLPARAM(msg.lParam) }, .y { GDIUT::GetYLPARAM(msg.lParam) } };
	HDHITTESTINFO hhti { .pt { pt } };
	const auto iItem = HitTest(hhti);

	//If clicking on a column divider, let the native header handle resizing uninterrupted.
	if (hhti.flags & (HHT_ONDIVIDER | HHT_ONDIVOPEN)) {
		return GDIUT::DefSubclassProc(msg);
	}

	const auto ret = GDIUT::DefSubclassProc(msg);

	if (iItem >= 0) {
		m_fLMousePressed = true;
		::SetCapture(m_hWnd);
		const auto ID = ColumnIndexToID(iItem);
		if (const auto pData = GetData(ID); pData != nullptr && pData->hi.iIndex != -1
			&& pData->hi.fClickable && !pData->optHideWidth.has_value() && GetImageList() != nullptr) {
			int iCX { };
			int iCY { };
			::ImageList_GetIconSize(GetImageList(), &iCX, &iCY);
			const GDIUT::CRect rcColumn = GetItemRect(iItem);

			const auto ptIcon = rcColumn.TopLeft() + pData->hi.pt;
			if (const GDIUT::CRect rcIcon(ptIcon, SIZE { .cx { iCX }, .cy { iCY } }); rcIcon.PtInRect(pt)) {
				pData->fIconLMPressed = true;
				return 0; //Do not invoke default handler.
			}
		}
	}

	return ret;
}

auto CListExHdr::WMLButtonUp(const MSG& msg)->LRESULT {
	GDIUT::DefSubclassProc(msg);

	m_fLMousePressed = false;
	::ReleaseCapture();
	RedrawWindow();

	const POINT point { .x { GDIUT::GetXLPARAM(msg.lParam) }, .y { GDIUT::GetYLPARAM(msg.lParam) } };
	HDHITTESTINFO hhti { .pt { point } };
	const auto iItem = HitTest(hhti);

	for (auto& cd : m_vecColumnData) {
		const bool fWasPressed = cd.fIconLMPressed;
		cd.fIconLMPressed = false;

		if (!fWasPressed || cd.hi.iIndex == -1 || iItem < 0 || ColumnIDToIndex(cd.u32ColumnID) != iItem) {
			continue;
		}

		int iCX { };
		int iCY { };
		::ImageList_GetIconSize(GetImageList(), &iCX, &iCY);
		const GDIUT::CRect rcColumn = GetItemRect(iItem);
		const auto pt = rcColumn.TopLeft() + cd.hi.pt;
		const GDIUT::CRect rcIcon(pt, SIZE { .cx { iCX }, .cy { iCY } });

		if (rcIcon.PtInRect(point)) {
			const auto hWndParent = GetParent();
			const auto uCtrlId = static_cast<UINT>(::GetDlgCtrlID(hWndParent));
			const NMHEADERW hdr { .hdr { .hwndFrom { hWndParent }, .idFrom { uCtrlId }, .code { LISTEX_MSG_HDRICONCLICK } },
				.iItem { iItem } };
			::SendMessageW(GetListParent(), WM_NOTIFY, static_cast<WPARAM>(uCtrlId), reinterpret_cast<LPARAM>(&hdr));
		}
	}

	return 0;
}

auto CListExHdr::WMMouseMove(const MSG& msg)->LRESULT {
	if (!m_fMouseTracked) {
		TRACKMOUSEEVENT tme { .cbSize { sizeof(TRACKMOUSEEVENT) }, .dwFlags { TME_LEAVE }, .hwndTrack { m_hWnd } };
		m_fMouseTracked = ::TrackMouseEvent(&tme) != FALSE;
	}

	const POINT pt { .x { GDIUT::GetXLPARAM(msg.lParam) }, .y { GDIUT::GetYLPARAM(msg.lParam) } };
	HDHITTESTINFO hhti { .pt { pt } };
	if (const auto iHit = HitTest(hhti); iHit != m_iHoverItem) {
		m_iHoverItem = iHit;
		RedrawWindow();
	}

	return GDIUT::DefSubclassProc(msg);
}

auto CListExHdr::WMMouseLeave()->LRESULT {
	m_fMouseTracked = false;
	if (m_iHoverItem != -1) {
		m_iHoverItem = -1;
		RedrawWindow();
	}
	return 0;
}

auto CListExHdr::WMPaint()->LRESULT {
	const GDIUT::CPaintDC dcPaint(m_hWnd);
	GDIUT::CRect rcClient;
	::GetClientRect(m_hWnd, rcClient);
	const GDIUT::CMemDC dcMem(dcPaint, rcClient, m_BackBuf);
	GDIUT::CRect rcItem;
	const auto iItems = GetItemCount();
	LONG lMax = 0;

	for (int iItem = 0; iItem < iItems; ++iItem) {
		const auto fHighl = m_iHoverItem == iItem;
		const auto fPressed = m_fLMousePressed && fHighl;
		rcItem = GetItemRect(iItem);
		OnDrawItem(dcMem, iItem, rcItem, fPressed, fHighl, iItem == m_iLastVisibleCol);
		lMax = (std::max)(lMax, rcItem.right);
	}

	//Draw "tail border":
	if (iItems == 0) {
		rcItem = rcClient;
		++rcItem.right;
	}
	else {
		rcItem.left = lMax;
		rcItem.right = rcClient.right + 1;
	}

	OnDrawItem(dcMem, -1, rcItem, false, false, false);

	return 0;
}

auto CListExHdr::WMRButtonDown(const MSG& msg)->LRESULT {
	const POINT pt { .x { GDIUT::GetXLPARAM(msg.lParam) }, .y { GDIUT::GetYLPARAM(msg.lParam) } };
	const auto hWndParent = GetParent();
	const auto uCtrlId = static_cast<UINT>(::GetDlgCtrlID(hWndParent));
	HDHITTESTINFO hhti { .pt { pt } };
	const auto iItem = HitTest(hhti);
	NMHEADERW hdr { .hdr { .hwndFrom { hWndParent }, .idFrom { uCtrlId }, .code { LISTEX_MSG_HDRRBTNDOWN } }, .iItem { iItem } };
	::SendMessageW(GetListParent(), WM_NOTIFY, static_cast<WPARAM>(uCtrlId), reinterpret_cast<LPARAM>(&hdr));

	return GDIUT::DefSubclassProc(msg);
}

auto CListExHdr::WMRButtonUp(const MSG& msg)->LRESULT {
	const POINT pt { .x { GDIUT::GetXLPARAM(msg.lParam) }, .y { GDIUT::GetYLPARAM(msg.lParam) } };
	const auto hWndParent = GetParent();
	const auto uCtrlId = static_cast<UINT>(::GetDlgCtrlID(hWndParent));
	HDHITTESTINFO hhti { .pt { pt } };
	const auto iItem = HitTest(hhti);
	const NMHEADERW hdr { .hdr { .hwndFrom { hWndParent }, .idFrom { uCtrlId }, .code { LISTEX_MSG_HDRRBTNUP } }, .iItem { iItem } };
	::SendMessageW(GetListParent(), WM_NOTIFY, static_cast<WPARAM>(uCtrlId), reinterpret_cast<LPARAM>(&hdr));

	return GDIUT::DefSubclassProc(msg);
}

auto CListExHdr::SubclassProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam,
	UINT_PTR uIDSubclass, DWORD_PTR /*dwRefData*/) -> LRESULT {
	if (uMsg == WM_NCDESTROY) {
		::RemoveWindowSubclass(hWnd, SubclassProc, uIDSubclass);
	}

	const auto pHdr = reinterpret_cast<CListExHdr*>(uIDSubclass);
	return pHdr->ProcessMsg({ .hwnd { hWnd }, .message { uMsg }, .wParam { wParam }, .lParam { lParam } });
}


//CListEx.
namespace HEXCTRL::LISTEX {
	export class CListEx final {
	public:
		CListEx() = default;
		CListEx(const CListEx&) = delete;
		CListEx& operator=(const CListEx&) = delete;
		CListEx(CListEx&&) = delete;
		CListEx& operator=(CListEx&&) = delete;
		~CListEx();
		operator HWND()const { return GetHWND(); }
		bool Create(const LISTEXCREATE& lc);
		void CreateDialogCtrl(UINT uCtrlID, HWND hWndParent);
		bool DeleteAllItems();
		bool DeleteColumn(int iColumn);
		bool DeleteItem(int iItem);
		bool EnsureVisible(int iItem, bool fPartialOK);
		[[nodiscard]] auto GetColors()const -> const LISTEXCOLORS&;
		bool GetColumn(int iColumn, LVCOLUMNW* pColumn)const;
		[[nodiscard]] auto GetColumnCount()const -> int;
		[[nodiscard]] auto GetColumnDataAlign(int iColumn)const -> int;
		[[nodiscard]] auto GetColumnSortMode(int iColumn)const -> EListExSortMode;
		[[nodiscard]] auto GetColumnWidth(int iColumn)const -> int;
		[[nodiscard]] auto GetCountPerPage()const -> int;
		[[nodiscard]] auto GetDlgCtrlID()const -> std::uint32_t;
		[[nodiscard]] auto GetExtendedStyle()const -> DWORD;
		[[nodiscard]] auto GetFont()const -> LOGFONTW;
		[[nodiscard]] auto GetHeaderHeight()const -> DWORD;
		[[nodiscard]] auto GetHeaderImageList(int iList = HDSIL_NORMAL)const -> HIMAGELIST;
		[[nodiscard]] auto GetHiddenColumnCount()const -> UINT;
		[[nodiscard]] auto GetHWND()const -> HWND;
		[[nodiscard]] auto GetImageList(int iList = LVSIL_SMALL)const -> HIMAGELIST;
		void GetItem(LVITEMW* pItem)const;
		[[nodiscard]] auto GetItemCount()const -> int;
		[[nodiscard]] auto GetItemData(int iItem)const -> DWORD_PTR;
		[[nodiscard]] auto GetItemRect(int iItem, int iArea)const -> RECT;
		[[nodiscard]] auto GetItemText(int iItem, int iSubItem)const -> std::wstring;
		[[nodiscard]] auto GetNextItem(int iItem, int iFlags)const -> int;
		[[nodiscard]] auto GetSelectedCount()const -> UINT;
		[[nodiscard]] auto GetSelectionMark()const -> int;
		[[nodiscard]] auto GetSortColumn()const -> int;
		[[nodiscard]] bool GetSortAscending()const;
		[[nodiscard]] auto GetSubItemRect(int iItem, int iSubItem, int iArea)const -> RECT;
		[[nodiscard]] auto GetTopIndex()const -> int;
		void HideColumn(int iColumn, bool fHide);
		bool HitTest(LVHITTESTINFO* pHTI)const;
		auto InsertColumn(int iColumn, const LVCOLUMNW* pColumn) -> int;
		auto InsertColumn(int iColumn, const LVCOLUMNW* pColumn, int iDataAlign, bool fEditable = false) -> int;
		auto InsertColumn(int iColumn, LPCWSTR pwszName, int iFormat = LVCFMT_LEFT, int iWidth = -1,
			int iSubItem = -1, int iDataAlign = LVCFMT_LEFT, bool fEditable = false) -> int;
		auto InsertItem(const LVITEMW* pItem) -> int;
		auto InsertItem(int iItem, LPCWSTR pwszName) -> int;
		auto InsertItem(int iItem, LPCWSTR pwszName, int iImage) -> int;
		auto InsertItem(UINT uMask, int iItem, LPCWSTR pwszName, UINT uState, UINT uStateMask, int iImage, LPARAM lParam) -> int;
		[[nodiscard]] bool IsCreated()const;
		[[nodiscard]] bool IsColumnEditable(int iColumn)const;
		[[nodiscard]] bool IsColumnHidden(int iColumn)const;
		[[nodiscard]] bool IsColumnSortable(int iColumn)const;
		[[nodiscard]] bool IsSortable()const;
		[[nodiscard]] auto MapIndexToID(UINT uIndex)const -> UINT;
		[[nodiscard]] auto MapIDToIndex(UINT uID)const -> UINT;
		void RedrawWindow()const;
		void ResetSort();
		void Scroll(SIZE size);
		void SetColors(const LISTEXCOLORS& lcs);
		void SetColumn(int iColumn, const LVCOLUMNW* pColumn);
		void SetColumnDataAlign(int iColumn, int iAlign);
		void SetColumnEditable(int iColumn, bool fEditable);
		void SetColumnSortMode(int iColumn, bool fSortable, EListExSortMode eSortMode = EListExSortMode::SORT_LEX);
		bool SetColumnWidth(int iColumn, int iWidth);
		auto SetExtendedStyle(DWORD dwExStyle) -> DWORD;
		void SetFont(const LOGFONTW& lf);
		void SetHeaderColor(int iColumn, LISTEXCOLOR clr);
		void SetHeaderIcon(int iColumn, const LISTEXHDRICON& hi);
		void SetHeaderFont(const LOGFONTW& lf);
		void SetHeaderHeight(DWORD dwHeight);
		void SetHeaderImageList(HIMAGELIST pList, int iList = HDSIL_NORMAL);
		auto SetImageList(HIMAGELIST hList, int iListType = LVSIL_SMALL) -> HIMAGELIST;
		bool SetItem(const LVITEMW* pItem);
		void SetItemCountEx(int iCount, DWORD dwFlags = 0);
		bool SetItemData(int iItem, DWORD_PTR dwData);
		bool SetItemState(int iItem, const LVITEMW* pItem);
		bool SetItemState(int iItem, UINT uState, UINT uStateMask);
		void SetItemText(int iItem, int iSubItem, LPCWSTR pwszText);
		void SetRedraw(bool fRedraw);
		void SetSortable(bool fSortable, PFNLVCOMPARE pfnCompare = nullptr, EListExSortMode eSortMode = EListExSortMode::SORT_LEX);
		void SetVirtual(IListExVirtual* pVirtual);
		void SetWindowPos(HWND hWndAfter, int iX, int iY, int iWidth, int iHeight, UINT uFlags = SWP_NOACTIVATE | SWP_NOZORDER);
		bool ShowWindow(int iCmdShow);
		void SortColumn(int iColumn, bool fAscending);
		void SortItemsEx(PFNLVCOMPARE pfnCompare, DWORD_PTR dwData);
		void Update(int iItem);
		static auto CALLBACK DefCompareFunc(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort)->int;
	private:
		using SpanWchar = std::span<wchar_t>; //Mutable span of wchar_t.
		struct ITEMDATA;
		struct PARSEPARAMS;
		void DrawItem(LPDRAWITEMSTRUCT pDIS);
		bool EditInPlaceShow(bool fShow = true);
		[[nodiscard]] auto GetCellRect(int iItem, int iSubItem)const -> GDIUT::CRect;
		[[nodiscard]] long GetFontSizeInPixels()const;
		[[nodiscard]] auto FontPointsFromScaledPixels(long iSizePixels)const -> float;  //Get font size in points from size in scaled pixels.
		[[nodiscard]] auto FontScaledPixelsFromPoints(float flSizePoints)const -> long; //Get font size in scaled pixels from size in points.
		void FontSizeIncDec(bool fInc);
		[[nodiscard]] auto GetCustomColor(int iItem, int iSubItem)const -> std::optional<LISTEXCOLOR>;
		[[nodiscard]] auto GetDPIScale()const -> float;
		[[nodiscard]] auto GetHeaderCtrl() -> CListExHdr& { return m_Hdr; }
		[[nodiscard]] auto GetHeaderCtrl()const -> const CListExHdr& { return m_Hdr; }
		[[nodiscard]] auto GetIcon(int iItem, int iSubItem)const -> std::optional<int>; //Does cell have an associated icon.
		[[nodiscard]] auto GetItemTextImpl(int iItem, int iSubItem, SpanWchar spn)const -> std::wstring_view;
		[[nodiscard]] auto GetTooltip(int iItem, int iSubItem)const -> std::optional<LISTEXTOOLTIPS>;
		[[nodiscard]] bool IsWindow()const;
		void MeasureItem(LPMEASUREITEMSTRUCT pMIS);
		void OnEditInPlaceEnterPressed();
		void OnEditInPlaceKillFocus();
		void OnNotifyEditInPlace(NMHDR* pNMHDR);
		auto ParseItemData(const PARSEPARAMS& params) -> std::span<const ITEMDATA>;
		auto ProcessMsg(const MSG& msg) -> LRESULT;
		void RecalcMeasure()const;
		void RecreateGridPen();
		void SetFontSizeInPoints(float flSizePoints);
		void TTCellShow(bool fShow, bool fTimer = false);
		void TTLinkShow(bool fShow, bool fTimer = false);
		void TTHLShow(bool fShow, UINT uRow); //Tooltips for high latency mode.
		void UpdateDPIScale(); //Set new DPI scale factor according to current DPI.
		auto WMCommand(const MSG& msg) -> LRESULT;
		auto WMDestroy() -> LRESULT;
		auto WMDPIChangedAfterParent() -> LRESULT;
		auto WMEraseBkgnd() -> LRESULT;
		auto WMHScroll(const MSG& msg) -> LRESULT;
		auto WMLButtonDblClk(const MSG& msg) -> LRESULT;
		auto WMLButtonDown(const MSG& msg) -> LRESULT;
		auto WMLButtonUp(const MSG& msg) -> LRESULT;
		auto WMLVMSetExtendedListViewStyle(const MSG& msg) -> LRESULT;
		auto WMLVMSetImageList(const MSG& msg) -> LRESULT;
		auto WMMouseMove(const MSG& msg) -> LRESULT;
		auto WMMouseWheel(const MSG& msg) -> LRESULT;
		auto WMNotify(const MSG& msg) -> LRESULT;
		auto WMPaint() -> LRESULT;
		auto WMSetCursor(const MSG& msg) -> LRESULT;
		auto WMTimer(const MSG& msg) -> LRESULT;
		auto WMVScroll(const MSG& msg) -> LRESULT;
		static auto CALLBACK SubclassProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam,
			UINT_PTR uIDSubclass, DWORD_PTR dwRefData)->LRESULT;
		static auto CALLBACK EditSubclassProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam,
			UINT_PTR uIDSubclass, DWORD_PTR dwRefData)->LRESULT;
		static auto CALLBACK ParentSubclassProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam,
			UINT_PTR uIDSubclass, DWORD_PTR dwRefData)->LRESULT;
	private:
		static constexpr ULONG_PTR s_uIDTTTCellActivate { 0x01 }; //Cell tool-tip activate-timer ID.
		static constexpr ULONG_PTR s_uIDTTTCellCheck { 0x02 };    //Cell tool-tip check-timer ID.
		static constexpr ULONG_PTR s_uIDTTTLinkActivate { 0x03 }; //Link tool-tip activate-timer ID.
		static constexpr ULONG_PTR s_uIDTTTLinkCheck { 0x04 };    //Link tool-tip check-timer ID.
		static constexpr auto s_uIDEditInPlace { 0x01U };         //In place edit-box ID.
		static constexpr auto s_u32CacheSizeWchars { 1024UL };    //Internal buffer size in wchar_t, for the GetItemText.
		CListExHdr m_Hdr;                  //ListEx header control.
		LISTEXCOLORS m_stColors { };
		std::wstring m_wstrTTText;         //Tool-tip current text.
		std::wstring m_wstrTTCaption;      //Tool-tip current caption.
		std::vector<ITEMDATA> m_vecItemData; //Reusable buffer for ParseItemData.
		GDIUT::CBackBufferDC m_BackBuf;
		HWND m_hWnd { };                   //Main window.
		HWND m_hWndParent { };
		HWND m_hWndTTCell { };             //Tooltip window for cells.
		HWND m_hWndTTLink { };             //Tooltip window for links.
		HWND m_hWndTTRow { };              //Tooltip window for rows, in the m_fHighLatency mode.
		HWND m_hWndEditInPlace { };        //Edit box for in-place cells editing.
		HFONT m_hFntList { };              //Default list font.
		HFONT m_hFntListUnderline { };     //Underlined list font, for links.
		HPEN m_hPenGrid { };               //Pen for list lines between cells.
		HIMAGELIST m_hImgListSmall { };    //Cached internal image list.
		IListExVirtual* m_pVirtual { };
		SIZE m_sizeImgSmall { };           //Cached image list icons size.
		GDIUT::CRect m_rcLinkCurr;         //Current link's rect;
		std::chrono::steady_clock::time_point m_tmTT; //Start time of the tooltip.
		LVHITTESTINFO m_htiCurrCell { };   //Cells hit struct for tool-tip.
		LVHITTESTINFO m_htiCurrLink { };   //Links hit struct for tool-tip.
		LVHITTESTINFO m_htiEdit { };       //Hit struct for in-place editing.
		LVHITTESTINFO m_htiLastTTCheck { .iItem { -1 }, .iSubItem { -1 } }; //Last cell queried for tooltip.
		PFNLVCOMPARE m_pfnCompare { };     //Pointer to a user provided compare func.
		POINT m_ptTTOffset { };            //Tooltip offset from the cursor point.
		DWORD m_dwGridWidth { };           //Grid width.
		DWORD m_dwTTDelayTime { };         //Tooltip delay before showing, in milliseconds.
		DWORD m_dwTTShowTime { };          //Tooltip show up time, in milliseconds.
		UINT m_uHLItem { };                //High latency Vscroll item.
		long m_iTextIndentTop { };         //Cached vertical text offset for DrawItem.
		float m_flDPIScale { 1.F };        //DPI scale factor for window.
		EListExSortMode m_eDefSortMode { EListExSortMode::SORT_LEX }; //Default sorting mode.
		bool m_fCreated { false };         //Is created.
		bool m_fHighLatency { false };     //High latency flag.
		bool m_fLinks { false };           //Enable links support.
		bool m_fLinkUnderline { false };   //Links are displayed underlined or not.
		bool m_fLinkTooltip { false };     //Show links toolips.
		bool m_fLinkCursor { true };       //Show hand cursor when hovering over a link.
		bool m_fEditSingleClick { false }; //Cells editable with single mouse click or double?
		bool m_fOwnerData { false };       //Whether list is virtual (LVS_OWNERDATA) or not.
		bool m_fCellTTActive { false };    //Is cell's tool-tip shown atm.
		bool m_fLinkTTActive { false };    //Is link's tool-tip shown atm.
		bool m_fLDownAtLink { false };     //Left mouse down on link.
		bool m_fHLFlag { false };          //High latency Vscroll flag.
		bool m_fHandCursor { false };      //Is currently a hand cursor.
		bool m_fFullRowSelect { false };   //The LVS_EX_FULLROWSELECT extended style.
	};

	struct CListEx::PARSEPARAMS {
		SpanWchar spnBuff;
		HDC       hDC { nullptr };
		LPCRECT   pRcBounds { nullptr };
		int       iItem { -1 };
		int       iSubItem { -1 };
		bool      fLinksOnly { false };
	};

	//Text and links in the cell.
	struct CListEx::ITEMDATA {
		ITEMDATA(int iIconIndex, GDIUT::CRect rc) : rc(rc), iIconIndex(iIconIndex) { } //Ctor for just image index.
		ITEMDATA(std::wstring_view wsvText, std::wstring_view wsvLink, std::wstring_view wsvTitle,
			GDIUT::CRect rc, bool fLink = false, bool fTitle = false) :
			wsvText(wsvText), wsvLink(wsvLink), wsvTitle(wsvTitle), rc(rc), fLink(fLink), fTitle(fTitle) { }
		std::wstring_view wsvText;  //Visible text.
		std::wstring_view wsvLink;  //Text within the link <link="textFromHere"> tag.
		std::wstring_view wsvTitle; //Text within the title <...title="textFromHere"> tag.
		GDIUT::CRect rc;            //Rect the text belongs to.
		int iIconIndex { -1 };      //Icon index in the image list, if any.
		bool fLink { false };       //Is it just a text (wsvLink is empty) or text with a link?
		bool fTitle { false };      //Is it a link with custom title (wsvTitle is not empty)?
	};
}

CListEx::~CListEx() {
	if (m_hWndParent != nullptr) {
		::RemoveWindowSubclass(m_hWndParent, ParentSubclassProc, reinterpret_cast<UINT_PTR>(this));
		m_hWndParent = nullptr;
	}
	if (IsWindow()) {
		::RemoveWindowSubclass(m_hWnd, SubclassProc, reinterpret_cast<UINT_PTR>(this));
		WMDestroy();
	}
}

bool CListEx::Create(const LISTEXCREATE& lc) {
	assert(!IsCreated());
	if (IsCreated()) { return false; }

	assert(::IsWindow(lc.hWndParent));
	if (::IsWindow(lc.hWndParent) == FALSE) { return false; };

	//Header subclassing is available only in the LVS_REPORT mode.
	auto dwStyle = lc.dwStyle | WS_CHILD | LVS_REPORT | LVS_OWNERDRAWFIXED;
	if (lc.fDialogCtrl) {
		m_hWnd = ::GetDlgItem(lc.hWndParent, lc.uID);
		if (m_hWnd == nullptr) {
			assert(false);
			return false;
		}

		dwStyle |= ::GetWindowLongPtrW(m_hWnd, GWL_STYLE);
		::SetWindowLongPtrW(m_hWnd, GWL_STYLE, dwStyle);
	}
	else {
		const GDIUT::CRect rc = lc.rect;
		if (m_hWnd = ::CreateWindowExW(lc.dwExStyle, WC_LISTVIEWW, nullptr, dwStyle, rc.left, rc.top, rc.Width(),
			rc.Height(), lc.hWndParent, reinterpret_cast<HMENU>(static_cast<UINT_PTR>(lc.uID)), nullptr, this);
			m_hWnd == nullptr) {
			assert(false);
			return false;
		}
	}

	if (::SetWindowSubclass(m_hWnd, SubclassProc, reinterpret_cast<UINT_PTR>(this), 0) == FALSE) {
		assert(false);
		return false;
	}

	//Subclassing the parent window to intercept all WM_DRAWITEM and WM_MEASUREITEM messages for this control.
	//Exempting the parent window from having to manually call handlers for these messages.
	m_hWndParent = lc.hWndParent;
	if (::SetWindowSubclass(m_hWndParent, ParentSubclassProc, reinterpret_cast<UINT_PTR>(this), 0) == FALSE) {
		assert(false);
		return false;
	}

	GetHeaderCtrl().SubclassHeader(::GetDlgItem(m_hWnd, 0));

	m_fOwnerData = (dwStyle & LVS_OWNERDATA) != 0;
	m_fFullRowSelect = (static_cast<DWORD>(::SendMessageW(m_hWnd, LVM_GETEXTENDEDLISTVIEWSTYLE, 0, 0)) & LVS_EX_FULLROWSELECT) != 0;

	if (lc.pColors != nullptr) {
		m_stColors = *lc.pColors;
	}

	m_pVirtual = lc.pVirtual;
	m_fLinks = lc.fLinks;
	m_fLinkUnderline = lc.fLinkUnderline;
	m_fLinkTooltip = lc.fLinkTooltip;
	m_fLinkCursor = lc.fLinkCursor;
	m_fHighLatency = lc.fHighLatency;
	m_fEditSingleClick = lc.fEditSingleClick;
	m_dwGridWidth = lc.dwGridWidth;
	m_dwTTDelayTime = lc.dwTTDelayTime;
	m_dwTTShowTime = lc.dwTTShowTime;
	m_ptTTOffset = lc.ptTTOffset;

	//Cell Tooltip.
	if (m_hWndTTCell = ::CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, nullptr, lc.dwTTStyleCell, CW_USEDEFAULT,
		CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, nullptr, nullptr, nullptr, nullptr); m_hWndTTCell == nullptr) {
		assert(false);
		return false;
	}

	//The TTF_TRACK flag should not be used with the TTS_BALLOON tooltips, because in this case
	//the balloon will always be positioned _below_ provided coordinates.
	TTTOOLINFOW ti { .cbSize { sizeof(TTTOOLINFOW) } };
	ti.uFlags = static_cast<UINT>(lc.dwTTStyleCell & TTS_BALLOON ? 0 : TTF_TRACK);
	::SendMessageW(m_hWndTTCell, TTM_ADDTOOLW, 0, reinterpret_cast<LPARAM>(&ti));
	::SendMessageW(m_hWndTTCell, TTM_SETMAXTIPWIDTH, 0, static_cast<LPARAM>(400)); //to allow use of newline \n.
	if (m_stColors.clrTooltipText != CLR_INVALID || m_stColors.clrTooltipBk != CLR_INVALID) {
		//To prevent Windows from changing theme of cells tooltip window.
		//Without this call Windows draws Tooltips with current Theme colors, and
		//TTM_SETTIPTEXTCOLOR/TTM_SETTIPBKCOLOR have no effect.
		::SetWindowTheme(m_hWndTTCell, nullptr, L"");
		::SendMessageW(m_hWndTTCell, TTM_SETTIPTEXTCOLOR, static_cast<WPARAM>(m_stColors.clrTooltipText), 0);
		::SendMessageW(m_hWndTTCell, TTM_SETTIPBKCOLOR, static_cast<WPARAM>(m_stColors.clrTooltipBk), 0);
	}

	//Link Tooltip.
	if (m_hWndTTLink = ::CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, nullptr, lc.dwTTStyleLink, CW_USEDEFAULT,
		CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, nullptr, nullptr, nullptr, nullptr); m_hWndTTLink == nullptr) {
		assert(false);
		return false;
	}

	ti.uFlags = static_cast<UINT>(lc.dwTTStyleLink & TTS_BALLOON ? 0 : TTF_TRACK);
	::SendMessageW(m_hWndTTLink, TTM_ADDTOOLW, 0, reinterpret_cast<LPARAM>(&ti));
	::SendMessageW(m_hWndTTLink, TTM_SETMAXTIPWIDTH, 0, static_cast<LPARAM>(400)); //to allow use of newline \n.

	if (m_fHighLatency) { //Tooltip for HighLatency mode.
		if (m_hWndTTRow = ::CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, nullptr,
			TTS_NOANIMATE | TTS_NOFADE | TTS_NOPREFIX | TTS_ALWAYSTIP, CW_USEDEFAULT, CW_USEDEFAULT,
			CW_USEDEFAULT, CW_USEDEFAULT, m_hWnd, nullptr, nullptr, nullptr); m_hWndTTRow == nullptr) {
			assert(false);
			return false;
		}

		ti.uFlags = static_cast<UINT>(TTF_TRACK);
		::SendMessageW(m_hWndTTRow, TTM_ADDTOOLW, 0, reinterpret_cast<LPARAM>(&ti));
	}

	UpdateDPIScale();
	RecreateGridPen();

	NONCLIENTMETRICSW ncm { .cbSize { sizeof(NONCLIENTMETRICSW) } };
	::SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, ncm.cbSize, &ncm, 0); //Get System Default UI Font.

	//List font.
	ncm.lfMessageFont.lfHeight = -FontScaledPixelsFromPoints(lc.flSizeFontList);
	LOGFONTW lfList { lc.pLFList != nullptr ? *lc.pLFList : ncm.lfMessageFont };
	m_hFntList = ::CreateFontIndirectW(&lfList);
	//Sync SysListView32's internal font handle so subsequent calls (e.g., LVM_SETIMAGELIST, LVM_SETVIEW)
	//measure against the DPI-scaled font instead of the unscaled default system font.
	::SendMessageW(m_hWnd, WM_SETFONT, reinterpret_cast<WPARAM>(m_hFntList), FALSE);
	lfList.lfUnderline = TRUE;
	m_hFntListUnderline = ::CreateFontIndirectW(&lfList);

	//Header font.
	ncm.lfMessageFont.lfHeight = -FontScaledPixelsFromPoints(lc.flSizeFontHdr);
	const auto lfHdr { lc.pLFHdr != nullptr ? *lc.pLFHdr : ncm.lfMessageFont };

	//Header height.
	const auto dwHdrHeightDef = std::lround(19UL * GetDPIScale());
	const DWORD dwHdrHeight = lc.dwHdrHeight > 0 ? std::lround(lc.dwHdrHeight * GetDPIScale()) :
		dwHdrHeightDef + FontScaledPixelsFromPoints(5.F);

	m_vecItemData.reserve(4);
	m_fCreated = true;

	GetHeaderCtrl().SetColors(m_stColors);
	GetHeaderCtrl().SetSortable(lc.fSortable);
	SetHeaderHeight(dwHdrHeight);
	SetHeaderFont(lfHdr);
	RecalcMeasure();
	Update(0);

	return true;
}

void CListEx::CreateDialogCtrl(UINT uCtrlID, HWND hWndParent) {
	Create({ .hWndParent { hWndParent }, .uID { uCtrlID }, .fDialogCtrl { true } });
}

bool CListEx::DeleteAllItems() {
	assert(IsCreated());
	if (!IsCreated()) { return false; }

	EditInPlaceShow(false);
	return ::SendMessageW(m_hWnd, LVM_DELETEALLITEMS, 0, 0L) != 0;
}

bool CListEx::DeleteColumn(int iColumn) {
	assert(IsCreated());
	if (!IsCreated()) { return false; }

	EditInPlaceShow(false);
	return ::SendMessageW(m_hWnd, LVM_DELETECOLUMN, iColumn, 0) != 0;
}

bool CListEx::DeleteItem(int iItem) {
	assert(IsCreated());
	if (!IsCreated()) { return false; }

	return ::SendMessageW(m_hWnd, LVM_DELETEITEM, iItem, 0L) != 0;
}

bool CListEx::EnsureVisible(int iItem, bool fPartialOK) {
	assert(IsCreated());
	if (!IsCreated()) { return { }; }

	return ::SendMessageW(m_hWnd, LVM_ENSUREVISIBLE, iItem, MAKELPARAM(fPartialOK, 0)) != FALSE;
}

auto CListEx::GetColors()const->const LISTEXCOLORS& {
	return m_stColors;
}

bool CListEx::GetColumn(int iColumn, LVCOLUMNW* pColumn)const {
	assert(IsCreated());
	if (!IsCreated()) { return false; }

	return ::SendMessageW(m_hWnd, LVM_GETCOLUMNW, iColumn, reinterpret_cast<LPARAM>(pColumn)) != FALSE;
}

auto CListEx::GetColumnCount()const->int {
	assert(IsCreated());
	if (!IsCreated()) { return 0; }

	return GetHeaderCtrl().GetItemCount();
}

auto CListEx::GetColumnDataAlign(int iColumn)const->int {
	assert(IsCreated());
	if (!IsCreated()) { return -1; }

	return GetHeaderCtrl().GetDataAlign(iColumn);
}

auto CListEx::GetColumnSortMode(int iColumn)const->EListExSortMode {
	assert(IsCreated());
	if (!IsCreated()) { return { }; }

	return GetHeaderCtrl().GetSortMode(iColumn).value_or(m_eDefSortMode);
}

auto CListEx::GetColumnWidth(int iColumn)const->int {
	assert(IsCreated());
	if (!IsCreated()) { return -1; }

	return static_cast<int>(::SendMessageW(m_hWnd, LVM_GETCOLUMNWIDTH, iColumn, 0));
}

auto CListEx::GetCountPerPage()const->int {
	assert(IsCreated());
	if (!IsCreated()) { return -1; }

	return static_cast<int>(::SendMessageW(m_hWnd, LVM_GETCOUNTPERPAGE, 0, 0));
}

auto CListEx::GetDlgCtrlID()const->std::uint32_t {
	assert(IsWindow()); //IsWindow instead of IsCreated is deliberate.
	if (!IsWindow()) { return 0; }

	//This not worth caching, a call is vary tiny and fast.
	return static_cast<std::uint32_t>(::GetDlgCtrlID(m_hWnd));
}

auto CListEx::GetExtendedStyle()const->DWORD {
	assert(IsCreated());
	if (!IsCreated()) { return { }; }

	return static_cast<DWORD>(::SendMessageW(m_hWnd, LVM_GETEXTENDEDLISTVIEWSTYLE, 0, 0));
}

auto CListEx::GetFont()const->LOGFONTW {
	assert(IsCreated());
	if (!IsCreated()) { return { }; }

	LOGFONTW lf { };
	::GetObjectW(m_hFntList, sizeof(lf), &lf);

	return lf;
}

long CListEx::GetFontSizeInPixels()const {
	assert(IsCreated());
	if (!IsCreated()) { return { }; }

	LOGFONTW lf { };
	::GetObjectW(m_hFntList, sizeof(lf), &lf);

	return lf.lfHeight;
}

auto CListEx::GetHeaderHeight()const->DWORD {
	assert(IsCreated());
	if (!IsCreated()) { return 0; }

	return GetHeaderCtrl().GetHeight();
}

auto CListEx::GetHeaderImageList(int iList)const->HIMAGELIST {
	assert(IsCreated());
	if (!IsCreated()) { return nullptr; }

	return GetHeaderCtrl().GetImageList(iList);
}

auto CListEx::GetHiddenColumnCount()const->UINT {
	assert(IsCreated());
	if (!IsCreated()) { return 0; }

	return GetHeaderCtrl().GetHiddenCount();
}

auto CListEx::GetHWND()const->HWND {
	if (!IsWindow()) { return nullptr; }

	return m_hWnd;
}

auto CListEx::GetImageList(int iList)const->HIMAGELIST {
	assert(IsCreated());
	if (!IsCreated()) { return { }; }

	return reinterpret_cast<HIMAGELIST>(::SendMessageW(m_hWnd, LVM_GETIMAGELIST, iList, 0L));
}

void CListEx::GetItem(LVITEMW* pItem)const {
	assert(IsCreated());
	if (!IsCreated()) { return; }

	::SendMessageW(m_hWnd, LVM_GETITEMW, 0, reinterpret_cast<LPARAM>(pItem));
}

auto CListEx::GetItemCount()const->int {
	assert(IsCreated());
	if (!IsCreated()) { return 0; }

	return static_cast<int>(::SendMessageW(m_hWnd, LVM_GETITEMCOUNT, 0, 0L));
}

auto CListEx::GetItemData(int iItem)const->DWORD_PTR {
	assert(IsCreated());
	if (!IsCreated()) { return { }; }

	LVITEMW lvi { .mask { LVIF_PARAM }, .iItem { iItem } };
	GetItem(&lvi);

	return lvi.lParam;
}

auto CListEx::GetItemRect(int iItem, int iArea)const->RECT {
	assert(IsCreated());
	if (!IsCreated()) { return { }; }

	assert(iArea == LVIR_BOUNDS || iArea == LVIR_ICON || iArea == LVIR_LABEL || iArea == LVIR_SELECTBOUNDS);

	RECT rc { .left { iArea } };
	const bool ret = ::SendMessageW(m_hWnd, LVM_GETITEMRECT, iItem, reinterpret_cast<LPARAM>(&rc)) != FALSE;

	return ret ? rc : RECT { };
}

auto CListEx::GetItemText(int iItem, int iSubItem)const->std::wstring {
	assert(IsCreated());
	if (!IsCreated()) { return { }; }
	wchar_t buff[s_u32CacheSizeWchars];
	return std::wstring { GetItemTextImpl(iItem, iSubItem, buff) };
}

auto CListEx::GetNextItem(int iItem, int iFlags)const->int {
	assert(IsCreated());
	if (!IsCreated()) { return { }; }

	return static_cast<int>(::SendMessageW(m_hWnd, LVM_GETNEXTITEM, iItem, MAKELPARAM(iFlags, 0)));
}

auto CListEx::GetSelectedCount()const->UINT {
	assert(IsCreated());
	if (!IsCreated()) { return { }; }

	return static_cast<UINT>(::SendMessageW(m_hWnd, LVM_GETSELECTEDCOUNT, 0, 0L));
}

auto CListEx::GetSelectionMark()const->int {
	assert(IsCreated());
	if (!IsCreated()) { return { }; }

	return static_cast<int>(::SendMessageW(m_hWnd, LVM_GETSELECTIONMARK, 0, 0));
}

auto CListEx::GetSortColumn()const->int {
	assert(IsCreated());
	if (!IsCreated()) { return -1; }

	return GetHeaderCtrl().GetSortColumn();
}

bool CListEx::GetSortAscending()const {
	assert(IsCreated());
	if (!IsCreated()) { return false; }

	return GetHeaderCtrl().GetSortAscending();
}

auto CListEx::GetSubItemRect(int iItem, int iSubItem, int iArea)const->RECT {
	assert(IsCreated());
	if (!IsCreated()) { return { }; }

	assert(iArea == LVIR_BOUNDS || iArea == LVIR_ICON || iArea == LVIR_LABEL || iArea == LVIR_SELECTBOUNDS);

	RECT rc { .left { iArea }, .top { iSubItem } };
	const bool ret = ::SendMessageW(m_hWnd, LVM_GETSUBITEMRECT, iItem, reinterpret_cast<LPARAM>(&rc)) != FALSE;

	return ret ? rc : RECT { };
}

auto CListEx::GetTopIndex()const->int {
	assert(IsCreated());
	if (!IsCreated()) { return { }; }

	return static_cast<int>(::SendMessageW(m_hWnd, LVM_GETTOPINDEX, 0, 0));
}

void CListEx::HideColumn(int iColumn, bool fHide) {
	assert(IsCreated());
	if (!IsCreated()) { return; }

	EditInPlaceShow(false);
	GetHeaderCtrl().HideColumn(iColumn, fHide);
	RedrawWindow();
}

bool CListEx::HitTest(LVHITTESTINFO* pHTI)const {
	assert(IsCreated());
	if (!IsCreated()) { return false; }

	return ::SendMessageW(m_hWnd, LVM_SUBITEMHITTEST, 0, reinterpret_cast<LPARAM>(pHTI)) != -1;
}

auto CListEx::InsertColumn(int iColumn, const LVCOLUMNW* pColumn)->int {
	assert(IsCreated());
	if (!IsCreated() || pColumn == nullptr) { return -1; }

	const auto iNewIndex = static_cast<int>(::SendMessageW(m_hWnd, LVM_INSERTCOLUMNW, iColumn,
		reinterpret_cast<LPARAM>(pColumn)));
	if (iNewIndex < 0) {
		return -1;
	}

	GetHeaderCtrl().OnInsertColumn(iNewIndex);

	//The first (zero index) column is always left-aligned by default, no matter what the pColumn->fmt is set to.
	//To change the alignment user must explicitly call the SetColumn after the InsertColumn.
	//This call here is just to remove that absurd limitation.
	const LVCOLUMNW stCol { .mask { LVCF_FMT }, .fmt { pColumn->fmt } };
	SetColumn(iNewIndex, &stCol);

	return iNewIndex;
}

auto CListEx::InsertColumn(int iColumn, const LVCOLUMNW* pColumn, int iDataAlign, bool fEditable)->int {
	assert(IsCreated());
	if (!IsCreated()) { return -1; }

	const auto iNewIndex = InsertColumn(iColumn, pColumn);
	GetHeaderCtrl().SetDataAlign(iNewIndex, iDataAlign);
	SetColumnEditable(iNewIndex, fEditable); //All new columns are not editable by default.

	return iNewIndex;
}

auto CListEx::InsertColumn(int iColumn, LPCWSTR pwszName, int iFormat, int iWidth, int iSubItem, int iDataAlign, bool fEditable)->int {
	assert(IsCreated());
	if (!IsCreated()) { return -1; }

	const LVCOLUMNW lvcol { .mask { LVCF_FMT | LVCF_WIDTH | LVCF_SUBITEM | LVCF_TEXT }, .fmt { iFormat },
		.cx { iWidth }, .pszText { const_cast<LPWSTR>(pwszName) }, .iSubItem { iSubItem } };
	return InsertColumn(iColumn, &lvcol, iDataAlign, fEditable);
}

auto CListEx::InsertItem(const LVITEMW* pItem)->int {
	assert(IsCreated());
	if (!IsCreated()) { return -1; }

	return static_cast<int>(::SendMessageW(m_hWnd, LVM_INSERTITEMW, 0, reinterpret_cast<LPARAM>(pItem)));
}

auto CListEx::InsertItem(int iItem, LPCWSTR pwszName)->int {
	return InsertItem(LVIF_TEXT, iItem, pwszName, 0, 0, 0, 0);
}

auto CListEx::InsertItem(int iItem, LPCWSTR pwszName, int iImage)->int {
	return InsertItem(LVIF_TEXT | LVIF_IMAGE, iItem, pwszName, 0, 0, iImage, 0);
}

auto CListEx::InsertItem(UINT uMask, int iItem, LPCWSTR pwszName, UINT uState, UINT uStateMask, int iImage, LPARAM lParam)->int {
	const LVITEMW item { .mask { uMask }, .iItem { iItem }, .state { uState }, .stateMask { uStateMask },
		.pszText { const_cast<LPWSTR>(pwszName) }, .iImage { iImage }, .lParam { lParam } };
	return InsertItem(&item);
}

bool CListEx::IsColumnEditable(int iColumn)const {
	assert(IsCreated());
	if (!IsCreated()) { return false; }

	return GetHeaderCtrl().IsEditable(iColumn);
}

bool CListEx::IsColumnHidden(int iColumn)const {
	assert(IsCreated());
	if (!IsCreated()) { return false; }

	return GetHeaderCtrl().IsHidden(iColumn);
}

bool CListEx::IsColumnSortable(int iColumn)const {
	assert(IsCreated());
	if (!IsCreated()) { return { }; }

	return GetHeaderCtrl().IsSortable(iColumn);
}

bool CListEx::IsSortable()const {
	assert(IsCreated());
	if (!IsCreated()) { return false; }

	return GetHeaderCtrl().IsSortable();
}

bool CListEx::IsCreated()const {
	return m_fCreated;
}

auto CListEx::MapIndexToID(UINT uIndex)const->UINT {
	assert(IsCreated());
	if (!IsCreated()) { return { }; }

	return static_cast<UINT>(::SendMessageW(m_hWnd, LVM_MAPINDEXTOID, static_cast<WPARAM>(uIndex), 0));
}

auto CListEx::MapIDToIndex(UINT uID)const->UINT {
	assert(IsCreated());
	if (!IsCreated()) { return { }; }

	return static_cast<UINT>(::SendMessageW(m_hWnd, LVM_MAPIDTOINDEX, static_cast<WPARAM>(uID), 0));
}

auto CListEx::ProcessMsg(const MSG& msg)->LRESULT {
	switch (msg.message) {
	case LVM_SETEXTENDEDLISTVIEWSTYLE: return WMLVMSetExtendedListViewStyle(msg);
	case LVM_SETIMAGELIST: return WMLVMSetImageList(msg);
	case WM_COMMAND: return WMCommand(msg);
	case WM_DESTROY: return WMDestroy();
	case WM_DPICHANGED_AFTERPARENT: return WMDPIChangedAfterParent();
	case WM_ERASEBKGND: return WMEraseBkgnd();
	case WM_HSCROLL: return WMHScroll(msg);
	case WM_LBUTTONDBLCLK: return WMLButtonDblClk(msg);
	case WM_LBUTTONDOWN: return WMLButtonDown(msg);
	case WM_LBUTTONUP: return WMLButtonUp(msg);
	case WM_MOUSEMOVE: return WMMouseMove(msg);
	case WM_MOUSEWHEEL: return WMMouseWheel(msg);
	case WM_NOTIFY: return WMNotify(msg);
	case WM_PAINT: return WMPaint();
	case WM_SETCURSOR: return WMSetCursor(msg);
	case WM_TIMER: return WMTimer(msg);
	case WM_VSCROLL: return WMVScroll(msg);
	default: return GDIUT::DefSubclassProc(msg);
	}
}

void CListEx::ResetSort() {
	assert(IsCreated());
	if (!IsCreated()) { return; }

	GetHeaderCtrl().ResetSort();
}

void CListEx::Scroll(SIZE size) {
	assert(IsCreated());
	if (!IsCreated()) { return; }

	::SendMessageW(m_hWnd, LVM_SCROLL, size.cx, size.cy);
}

void CListEx::SetColors(const LISTEXCOLORS& lcs) {
	assert(IsCreated());
	if (!IsCreated()) { return; }

	m_stColors = lcs;
	RecreateGridPen();

	//Update cell tooltip colors if custom colors are specified.
	if (m_stColors.clrTooltipText != CLR_INVALID || m_stColors.clrTooltipBk != CLR_INVALID) {
		::SetWindowTheme(m_hWndTTCell, nullptr, L"");
		::SendMessageW(m_hWndTTCell, TTM_SETTIPTEXTCOLOR, static_cast<WPARAM>(m_stColors.clrTooltipText), 0);
		::SendMessageW(m_hWndTTCell, TTM_SETTIPBKCOLOR, static_cast<WPARAM>(m_stColors.clrTooltipBk), 0);
	}

	GetHeaderCtrl().SetColors(lcs);
	RedrawWindow();
}

void CListEx::SetColumn(int iColumn, const LVCOLUMNW* pColumn) {
	assert(IsCreated());
	if (!IsCreated()) { return; }

	::SendMessageW(m_hWnd, LVM_SETCOLUMNW, iColumn, reinterpret_cast<LPARAM>(pColumn));
}

void CListEx::SetColumnDataAlign(int iColumn, int iAlign) {
	assert(IsCreated());
	if (!IsCreated()) { return; }

	GetHeaderCtrl().SetDataAlign(iColumn, iAlign);
}

void CListEx::SetColumnEditable(int iColumn, bool fEditable) {
	assert(IsCreated());
	if (!IsCreated()) { return; }

	GetHeaderCtrl().SetEditable(iColumn, fEditable);
}

void CListEx::SetColumnSortMode(int iColumn, bool fSortable, EListExSortMode eSortMode) {
	assert(IsCreated());
	if (!IsCreated()) { return; }

	GetHeaderCtrl().SetSortMode(iColumn, fSortable, eSortMode);
}

bool CListEx::SetColumnWidth(int iColumn, int iWidth) {
	assert(IsCreated());
	if (!IsCreated()) { return false; }

	return ::SendMessageW(m_hWnd, LVM_SETCOLUMNWIDTH, iColumn, MAKELPARAM(iWidth, 0)) != FALSE;
}

auto CListEx::SetExtendedStyle(DWORD dwExStyle)->DWORD {
	assert(IsCreated());
	if (!IsCreated()) { return { }; }

	return static_cast<DWORD>(::SendMessageW(m_hWnd, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, dwExStyle));
}

void CListEx::SetFont(const LOGFONTW& lf) {
	assert(IsCreated());
	if (!IsCreated()) { return; }

	::DeleteObject(m_hFntList);
	m_hFntList = ::CreateFontIndirectW(&lf);
	//Keep SysListView32's internal font handle synchronized with m_hFntList for row/image-list metrics.
	::SendMessageW(m_hWnd, WM_SETFONT, reinterpret_cast<WPARAM>(m_hFntList), FALSE);

	LOGFONTW lfu { lf };
	lfu.lfUnderline = TRUE;
	::DeleteObject(m_hFntListUnderline);
	m_hFntListUnderline = ::CreateFontIndirectW(&lfu);

	RecalcMeasure();
	RedrawWindow();

	if (::IsWindow(m_hWndEditInPlace)) { //If m_hWndEditInPlace is active, ammend its rect.
		GDIUT::CRect rcCell = GetCellRect(m_htiEdit.iItem, m_htiEdit.iSubItem);
		::SetWindowPos(m_hWndEditInPlace, nullptr, rcCell.left, rcCell.top, rcCell.Width(), rcCell.Height(), SWP_NOZORDER);
		::SendMessageW(m_hWndEditInPlace, WM_SETFONT, reinterpret_cast<WPARAM>(m_hFntList), FALSE);
	}
}

void CListEx::SetHeaderFont(const LOGFONTW& lf) {
	assert(IsCreated());
	if (!IsCreated()) { return; }

	GetHeaderCtrl().SetFont(lf);
}

void CListEx::SetHeaderColor(int iColumn, LISTEXCOLOR clr) {
	assert(IsCreated());
	if (!IsCreated()) { return; }

	GetHeaderCtrl().SetColor(iColumn, clr);
}

void CListEx::SetHeaderIcon(int iColumn, const LISTEXHDRICON& hi) {
	assert(IsCreated());
	if (!IsCreated()) { return; }

	GetHeaderCtrl().SetIcon(iColumn, hi);
}

void CListEx::SetHeaderHeight(DWORD dwHeight) {
	assert(IsCreated());
	if (!IsCreated()) { return; }

	GetHeaderCtrl().SetHeight(dwHeight);
}

void CListEx::SetHeaderImageList(HIMAGELIST pList, int iList) {
	assert(IsCreated());
	if (!IsCreated()) { return; }

	GetHeaderCtrl().SetImageList(pList, iList);
}

auto CListEx::SetImageList(HIMAGELIST hList, int iListType)->HIMAGELIST {
	assert(IsCreated());
	if (!IsCreated()) { return { }; }

	//All work is done in the WMLVMSetImageList.
	return reinterpret_cast<HIMAGELIST>(::SendMessageW(m_hWnd, LVM_SETIMAGELIST, iListType, reinterpret_cast<LPARAM>(hList)));
}

bool CListEx::SetItem(const LVITEMW* pItem) {
	assert(IsCreated());
	if (!IsCreated()) { return { }; }

	return ::SendMessageW(m_hWnd, LVM_SETITEMW, 0, reinterpret_cast<LPARAM>(pItem)) != 0;
}

void CListEx::SetItemCountEx(int iCount, DWORD dwFlags) {
	assert(IsCreated());
	if (!IsCreated()) { return; }

	assert(dwFlags == 0 || m_fOwnerData);
	if (::IsWindow(m_hWndEditInPlace) && iCount <= m_htiEdit.iItem) {
		::DestroyWindow(m_hWndEditInPlace);
	}
	::SendMessageW(m_hWnd, LVM_SETITEMCOUNT, iCount, dwFlags);
}

bool CListEx::SetItemData(int iItem, DWORD_PTR dwData) {
	assert(IsCreated());
	if (!IsCreated()) { return { }; }

	const LVITEMW lvi { .mask { LVIF_PARAM }, .iItem { iItem }, .lParam { static_cast<LPARAM>(dwData) } };
	return SetItem(&lvi);
}

bool CListEx::SetItemState(int iItem, const LVITEMW* pItem) {
	assert(IsCreated());
	if (!IsCreated()) { return false; }

	return ::SendMessageW(m_hWnd, LVM_SETITEMSTATE, iItem, reinterpret_cast<LPARAM>(pItem)) != FALSE;
}

bool CListEx::SetItemState(int iItem, UINT uState, UINT uStateMask) {
	assert(IsCreated());
	if (!IsCreated()) { return false; }

	const LVITEMW lvi { .state { uState }, .stateMask { uStateMask } };
	return SetItemState(iItem, &lvi);
}

void CListEx::SetItemText(int iItem, int iSubItem, LPCWSTR pwszText) {
	assert(IsCreated());
	if (!IsCreated()) { return; }

	const LVITEMW lvi { .iSubItem { iSubItem }, .pszText { const_cast<LPWSTR>(pwszText) } };
	::SendMessageW(m_hWnd, LVM_SETITEMTEXTW, iItem, reinterpret_cast<LPARAM>(&lvi));
}

void CListEx::SetRedraw(bool fRedraw) {
	assert(IsCreated());
	if (!IsCreated()) { return; }

	::SendMessageW(m_hWnd, WM_SETREDRAW, fRedraw, 0);
}

void CListEx::SetSortable(bool fSortable, PFNLVCOMPARE pfnCompare, EListExSortMode eSortMode) {
	assert(IsCreated());
	if (!IsCreated()) { return; }

	m_pfnCompare = pfnCompare;
	m_eDefSortMode = eSortMode;

	GetHeaderCtrl().SetSortable(fSortable);
}

void CListEx::SetVirtual(IListExVirtual* pVirtual) {
	assert(IsCreated());
	if (!IsCreated()) { return; }

	m_pVirtual = pVirtual;
	RedrawWindow();
}

void CListEx::SetWindowPos(HWND hWndAfter, int iX, int iY, int iWidth, int iHeight, UINT uFlags) {
	assert(IsCreated());
	if (!IsCreated()) { return; }

	::SetWindowPos(m_hWnd, hWndAfter, iX, iY, iWidth, iHeight, uFlags);
}

bool CListEx::ShowWindow(int iCmdShow) {
	assert(IsCreated());
	if (!IsCreated()) { return false; }

	return ::ShowWindow(m_hWnd, iCmdShow) != FALSE;
}

void CListEx::SortColumn(int iColumn, bool fAscending) {
	assert(IsCreated());
	if (!IsCreated() || !IsSortable()) {
		return;
	}

	GetHeaderCtrl().SortColumn(iColumn, fAscending);

	if (!m_fOwnerData && GetSortColumn() >= 0) {
		SortItemsEx(m_pfnCompare ? m_pfnCompare : DefCompareFunc, reinterpret_cast<DWORD_PTR>(this));
	}
}

void CListEx::SortItemsEx(PFNLVCOMPARE pfnCompare, DWORD_PTR dwData) {
	assert(IsCreated());
	if (!IsCreated()) { return; }

	assert(!m_fOwnerData);
	::SendMessageW(m_hWnd, LVM_SORTITEMSEX, dwData, reinterpret_cast<LPARAM>(pfnCompare));
}

void CListEx::Update(int iItem) {
	assert(IsCreated());
	if (!IsCreated()) { return; }

	::SendMessageW(m_hWnd, LVM_UPDATE, iItem, 0L);
}

auto CALLBACK CListEx::DefCompareFunc(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort)->int {
	const auto pListCtrl = reinterpret_cast<CListEx*>(lParamSort);
	const auto iSortColumn = pListCtrl->GetSortColumn();
	const auto eSortMode = pListCtrl->GetColumnSortMode(iSortColumn);

	wchar_t buff1[s_u32CacheSizeWchars];
	wchar_t buff2[s_u32CacheSizeWchars];
	const auto wsvItem1 = pListCtrl->GetItemTextImpl(static_cast<int>(lParam1), iSortColumn, buff1);
	const auto wsvItem2 = pListCtrl->GetItemTextImpl(static_cast<int>(lParam2), iSortColumn, buff2);

	int iCompare { };
	switch (eSortMode) {
	case EListExSortMode::SORT_LEX:
		iCompare = wsvItem1.compare(wsvItem2);
		break;
	case EListExSortMode::SORT_NUMERIC: {
		std::int64_t i64Data1 { };
		std::int64_t i64Data2 { };
		::StrToInt64ExW(buff1, STIF_SUPPORT_HEX, &i64Data1);
		::StrToInt64ExW(buff2, STIF_SUPPORT_HEX, &i64Data2);
		iCompare = (i64Data1 > i64Data2) - (i64Data1 < i64Data2);
		break;
	}
	}

	if (iCompare == 0) {
		return 0;
	}

	const int iSign = iCompare < 0 ? -1 : 1;
	return pListCtrl->GetSortAscending() ? iSign : -iSign;
}


//CListEx private methods:

void CListEx::DrawItem(LPDRAWITEMSTRUCT pDIS) {
	if (!IsCreated() || pDIS->hwndItem != m_hWnd)
		return;

	const auto iItem = static_cast<int>(pDIS->itemID);

	switch (pDIS->itemAction) {
	case ODA_SELECT:
	case ODA_DRAWENTIRE: {
		const GDIUT::CDC cdc(pDIS->hDC);
		const auto clrBkCurrRow = (iItem % 2) ? m_stColors.clrListBkEven : m_stColors.clrListBkOdd;
		const auto& hdr = GetHeaderCtrl();
		const auto iColumns = hdr.GetItemCount();
		auto hFntCurr = m_hFntList;
		cdc.SelectObject(hFntCurr);
		const auto iLastVisibleCol = hdr.GetLastVisibleColumn();
		const auto rcClip = cdc.GetClipBox();

		if (m_dwGridWidth > 0) {
			cdc.SelectObject(m_hPenGrid);
		}

		//When m_pVirtual is null, every cell in the row shares a single uniform background color.
		const bool fRowSelected = m_fFullRowSelect && (pDIS->itemState & ODS_SELECTED);
		const bool fUniformRowBk = (m_pVirtual == nullptr);
		if (fUniformRowBk && iLastVisibleCol >= 0) {
			const auto rcLastCol = GetCellRect(iItem, iLastVisibleCol);
			const GDIUT::CRect rcRowFill { (std::max)(pDIS->rcItem.left, rcClip.left), pDIS->rcItem.top,
				(std::min)(rcLastCol.right, rcClip.right), pDIS->rcItem.bottom };
			if (!rcRowFill.IsRectEmpty()) {
				cdc.FillSolidRect(rcRowFill, fRowSelected ? m_stColors.clrListBkSel : clrBkCurrRow);
			}
		}

		wchar_t buff[s_u32CacheSizeWchars];
		COLORREF clrTextCurr { CLR_INVALID };
		for (auto iSubItem = 0; iSubItem < iColumns; ++iSubItem) {
			if (hdr.IsHidden(iSubItem)) {
				continue;
			}

			GDIUT::CRect rcSubItemBounds = GetCellRect(iItem, iSubItem);
			//Skip columns scrolled completely outside the horizontal clip box.
			if (rcSubItemBounds.right <= rcClip.left || rcSubItemBounds.left >= rcClip.right) {
				continue;
			}

			COLORREF clrText;
			COLORREF clrBk;
			COLORREF clrTextLink;

			//Colors depending on if subitem is selected or not.
			if (fRowSelected) {
				clrText = m_stColors.clrListTextSel;
				clrBk = m_stColors.clrListBkSel;
				clrTextLink = m_stColors.clrListTextLinkSel;
			}
			else {
				if (const auto optClr = GetCustomColor(iItem, iSubItem); optClr) {
					//Check for default colors (CLR_INVALID).
					clrText = optClr->clrText == CLR_INVALID ? m_stColors.clrListText : optClr->clrText;
					clrBk = optClr->clrBk == CLR_INVALID ? clrBkCurrRow : optClr->clrBk;
				}
				else {
					clrText = m_stColors.clrListText;
					clrBk = clrBkCurrRow;
				}
				clrTextLink = m_stColors.clrListTextLink;
			}

			if (!fUniformRowBk) {
				cdc.FillSolidRect(rcSubItemBounds, clrBk);
			}

			for (const auto& id : ParseItemData({ .spnBuff { buff }, .hDC { pDIS->hDC },
				.pRcBounds { &rcSubItemBounds }, .iItem { iItem }, .iSubItem { iSubItem } })) {
				if (id.iIconIndex > -1) {
					::ImageList_DrawEx(m_hImgListSmall, id.iIconIndex, cdc, id.rc.left, id.rc.top, 0, 0,
						CLR_NONE, CLR_NONE, ILD_NORMAL);
					continue;
				}

				const auto clrDesired = id.fLink ? clrTextLink : clrText;
				if (clrDesired != clrTextCurr) {
					clrTextCurr = clrDesired;
					cdc.SetTextColor(clrTextCurr);
				}

				const auto hFntDesired = (id.fLink && m_fLinkUnderline) ? m_hFntListUnderline : m_hFntList;
				if (hFntDesired != hFntCurr) {
					hFntCurr = hFntDesired;
					cdc.SelectObject(hFntCurr);
				}

				::ExtTextOutW(cdc, id.rc.left, id.rc.top + m_iTextIndentTop, ETO_CLIPPED,
					rcSubItemBounds, id.wsvText.data(), static_cast<UINT>(id.wsvText.size()), nullptr);
			}

			//Drawing subitem's grid lines.
			//If the LVS_EX_GRIDLINES style is set lines are drawn automatically, but through the whole client rect.
			if (m_dwGridWidth > 0) {
				cdc.MoveTo(rcSubItemBounds.TopLeft());
				cdc.LineTo(rcSubItemBounds.right, rcSubItemBounds.top);   //Top line.
				cdc.MoveTo(rcSubItemBounds.TopLeft());
				cdc.LineTo(rcSubItemBounds.left, rcSubItemBounds.bottom); //Left line.
				cdc.MoveTo(rcSubItemBounds.left, rcSubItemBounds.bottom);
				cdc.LineTo(rcSubItemBounds.BottomRight());     //Bottom line.
				if (iSubItem == iLastVisibleCol) { //Drawing the right line only for the last visible column.
					rcSubItemBounds.right -= 1; //To overcome a glitch with the last line disappearing if resizing a header.
					cdc.MoveTo(rcSubItemBounds.right, rcSubItemBounds.top);
					cdc.LineTo(rcSubItemBounds.BottomRight()); //Right line.
				}
			}
		}

		//Draw the focus rect (marquee), for the whole item.
		//It's not drawn if the LVS_EX_FULLROWSELECT style is set and the item is selected.
		if ((pDIS->itemState & ODS_FOCUS) && (!m_fFullRowSelect || !(pDIS->itemState & ODS_SELECTED))) {
			//This is a Boolean XOR (^) function, calling this function a second time 
			//with the same rectangle removes the rectangle from the display.
			//Foreground and background colors must be set to the black and white respectively.
			//When the LVS_EX_GRIDLINES style is set, the bottom focus line becomes hidden for some reason.
			cdc.SetTextColor(RGB(0, 0, 0));
			cdc.SetBkColor(RGB(250, 250, 250));
			const auto rcItem = GetItemRect(iItem, LVIR_BOUNDS);
			cdc.DrawFocusRect(&rcItem);
		}
		break;
	}
	default:
		break;
	}
}

bool CListEx::EditInPlaceShow(bool fShow) {
	if (!fShow) {
		::DestroyWindow(m_hWndEditInPlace);
		return false;
	}

	//Get Column data alignment.
	const auto iAlignment = GetHeaderCtrl().GetDataAlign(m_htiEdit.iSubItem);
	const DWORD dwStyle = iAlignment == LVCFMT_LEFT ? ES_LEFT : (iAlignment == LVCFMT_RIGHT ? ES_RIGHT : ES_CENTER);
	auto rcCell = GetCellRect(m_htiEdit.iItem, m_htiEdit.iSubItem);
	::DestroyWindow(m_hWndEditInPlace);
	const auto iWidth = rcCell.right - rcCell.left;
	const auto iHeight = rcCell.bottom - rcCell.top;
	m_hWndEditInPlace = ::CreateWindowExW(0, WC_EDITW, nullptr, dwStyle | WS_BORDER | WS_CHILD | ES_AUTOHSCROLL,
		rcCell.left, rcCell.top, iWidth, iHeight, m_hWnd, reinterpret_cast<HMENU>(static_cast<UINT_PTR>(s_uIDEditInPlace)),
		nullptr, nullptr);
	::SetWindowSubclass(m_hWndEditInPlace, EditSubclassProc, reinterpret_cast<UINT_PTR>(this), 0);

	const auto u32CtrlID = GetDlgCtrlID();
	LISTEXDATAINFO ldi { .hdr { .hwndFrom { m_hWnd }, .idFrom { u32CtrlID }, .code { LISTEX_MSG_EDITBEGIN } },
		.wstrData { GetItemText(m_htiEdit.iItem, m_htiEdit.iSubItem) }, .hWndEdit { m_hWndEditInPlace },
		.iItem { m_htiEdit.iItem }, .iSubItem { m_htiEdit.iSubItem } };
	::SendMessageW(::GetParent(m_hWnd), WM_NOTIFY, static_cast<WPARAM>(u32CtrlID), reinterpret_cast<LPARAM>(&ldi));
	if (!ldi.fAllowEdit) { //User explicitly declined displaying of the edit-box.
		::DestroyWindow(m_hWndEditInPlace);
		return false;
	}

	::SendMessageW(m_hWndEditInPlace, WM_SETFONT, reinterpret_cast<WPARAM>(m_hFntList), FALSE);
	::SetWindowTextW(m_hWndEditInPlace, ldi.wstrData.data());
	::ShowWindow(m_hWndEditInPlace, SW_SHOW);
	::SetFocus(m_hWndEditInPlace);

	return true;
}

auto CListEx::GetCellRect(int iItem, int iSubItem)const->GDIUT::CRect {
	GDIUT::CRect rc = GetSubItemRect(iItem, iSubItem, LVIR_BOUNDS);
	if (iSubItem == 0) {
		rc.right = GetSubItemRect(iItem, 0, LVIR_LABEL).right;
	}
	return rc;
}

auto CListEx::FontPointsFromScaledPixels(long iSizePixels)const->float {
	return GDIUT::FontPointsFromPixels(iSizePixels) / GetDPIScale();
}

auto CListEx::FontScaledPixelsFromPoints(float flSizePoints)const->long {
	return std::lround(GDIUT::FontPixelsFromPoints(flSizePoints) * GetDPIScale());
}

void CListEx::FontSizeIncDec(bool fInc) {
	const auto flFontSizePoints = FontPointsFromScaledPixels(GetFontSizeInPixels()) + (fInc ? 1 : -1);
	SetFontSizeInPoints(flFontSizePoints);
}

auto CListEx::GetCustomColor(int iItem, int iSubItem)const->std::optional<LISTEXCOLOR> {
	if (m_pVirtual == nullptr) {
		return std::nullopt;
	}

	return m_pVirtual->OnListExGetColors(m_hWnd, iItem, iSubItem);
}

auto CListEx::GetDPIScale()const->float {
	return m_flDPIScale;
}

auto CListEx::GetIcon(int iItem, int iSubItem)const->std::optional<int> {
	if (m_pVirtual == nullptr || m_hImgListSmall == nullptr) {
		return std::nullopt;
	}

	return m_pVirtual->OnListExGetIcon(m_hWnd, iItem, iSubItem);
}

auto CListEx::GetItemTextImpl(int iItem, int iSubItem, SpanWchar spnBuff)const->std::wstring_view {
	//In the Virtual mode, when responding to the LVN_GETDISPINFO notification message, client code can copy
	//data to the .pszText pointed buffer, or can set the .pszText pointer to client's own data.
	//But the list control will copy that data to the provided original buffer anyway.
	const LVITEMW lvi { .iSubItem { iSubItem }, .pszText { spnBuff.data() }, .cchTextMax { static_cast<int>(spnBuff.size()) } };
	const auto iLen = static_cast<int>(::SendMessageW(m_hWnd, LVM_GETITEMTEXTW,
		static_cast<WPARAM>(iItem), reinterpret_cast<LPARAM>(&lvi)));

	return 	{ spnBuff.data(), static_cast<std::size_t>((std::max)(0, iLen)) };
}

auto CListEx::GetTooltip(int iItem, int iSubItem)const->std::optional<LISTEXTOOLTIPS> {
	if (m_pVirtual == nullptr) {
		return std::nullopt;
	}

	return m_pVirtual->OnListExGetTooltips(m_hWnd, iItem, iSubItem);
}

bool CListEx::IsWindow()const {
	return ::IsWindow(m_hWnd);
}

void CListEx::MeasureItem(LPMEASUREITEMSTRUCT pMIS) {
	if (!IsCreated() || pMIS->CtlID != GetDlgCtrlID())
		return;

	//Set row height according to the current font's height.
	const auto hDC = ::GetDC(m_hWnd);
	const auto hOldFont = ::SelectObject(hDC, m_hFntList);
	TEXTMETRICW tm;
	::GetTextMetricsW(hDC, &tm);
	::SelectObject(hDC, hOldFont);
	::ReleaseDC(m_hWnd, hDC);
	const auto lFontHeight = tm.tmHeight + tm.tmExternalLeading + std::lround(2 * GetDPIScale());
	pMIS->itemHeight = static_cast<UINT>((std::max)(lFontHeight, m_sizeImgSmall.cy + std::lround(2 * GetDPIScale())));
	m_iTextIndentTop = (std::max)(0L, (static_cast<long>(pMIS->itemHeight) - tm.tmHeight) / 2);
}

void CListEx::OnEditInPlaceEnterPressed() {
	const auto iLen = ::GetWindowTextLengthW(m_hWndEditInPlace);
	std::wstring wstrData(iLen, L'\0');
	::GetWindowTextW(m_hWndEditInPlace, wstrData.data(), iLen + 1);
	const auto u32CtrlID = GetDlgCtrlID();
	const LISTEXDATAINFO ldi { .hdr { .hwndFrom { m_hWnd }, .idFrom { u32CtrlID }, .code { LISTEX_MSG_SETDATA } },
		.wstrData { std::move(wstrData) }, .hWndEdit { m_hWndEditInPlace }, .iItem { m_htiEdit.iItem },
		.iSubItem { m_htiEdit.iSubItem } };
	//Notifying parent window about cell's text changing.
	::SendMessageW(::GetParent(m_hWnd), WM_NOTIFY, static_cast<WPARAM>(u32CtrlID), reinterpret_cast<LPARAM>(&ldi));

	if (!m_fOwnerData) { //If it's not Virtual mode we set new text to a cell. 
		SetItemText(m_htiEdit.iItem, m_htiEdit.iSubItem, ldi.wstrData.data());
	}

	OnEditInPlaceKillFocus();
}

void CListEx::OnEditInPlaceKillFocus() {
	if (m_hWndEditInPlace != nullptr) {
		const auto hWndEdit = m_hWndEditInPlace;
		m_hWndEditInPlace = nullptr;
		::DestroyWindow(hWndEdit);
		RedrawWindow();
	}
}

void CListEx::OnNotifyEditInPlace(NMHDR* pNMHDR) {
	switch (pNMHDR->code) {
	case VK_RETURN:
		OnEditInPlaceEnterPressed();
		break;
	case VK_ESCAPE:
		OnEditInPlaceKillFocus();
		break;
	default:
		break;
	}
}

auto CListEx::ParseItemData(const PARSEPARAMS& params)->std::span<const ITEMDATA> {
	assert(!params.spnBuff.empty());
	m_vecItemData.clear();
	constexpr auto iIndentRc { 4 };
	const auto wsvText = GetItemTextImpl(params.iItem, params.iSubItem, params.spnBuff);
	const bool fHasLink = m_fLinks && (wsvText.find(L"<link=") != std::wstring_view::npos);

	//Fast-exit for mouse hit-testing: skip icons, rects, and GDI text measurement if no links exist.
	if (params.fLinksOnly && !fHasLink) {
		return m_vecItemData;
	}

	const auto optIcon = GetIcon(params.iItem, params.iSubItem);
	if (wsvText.empty() && !optIcon) {
		return m_vecItemData;
	}

	GDIUT::CRect rcTextOrig;
	if (params.pRcBounds != nullptr) {
		rcTextOrig = *params.pRcBounds;
	}
	else {
		rcTextOrig = GetCellRect(params.iItem, params.iSubItem);
	}

	const auto iTextIndentLeft = static_cast<int>(std::lround(2 * GetDPIScale()));
	rcTextOrig.left += iIndentRc + iTextIndentLeft;
	int iWidthTotal { 0 };

	if (optIcon) { //If cell has icon.
		const auto iImageWidth = m_sizeImgSmall.cx;
		const auto iImgHeight = m_sizeImgSmall.cy;
		const auto iImgTop = iImgHeight < rcTextOrig.Height() ?
			rcTextOrig.top + ((rcTextOrig.Height() / 2) - (iImgHeight / 2)) : rcTextOrig.top;
		const RECT rcImage(rcTextOrig.left, iImgTop, rcTextOrig.left + iImageWidth, iImgTop + iImgHeight);
		m_vecItemData.emplace_back(*optIcon, rcImage);
		rcTextOrig.left += iImageWidth + iIndentRc; //Offset rect for image width.
		iWidthTotal += iImageWidth;
	}

	if (!wsvText.empty()) {
		const auto iAlign = GetHeaderCtrl().GetDataAlign(params.iSubItem);
		const bool fNeedMeasure = fHasLink || iAlign == LVCFMT_CENTER || iAlign == LVCFMT_RIGHT;

		if (!fNeedMeasure) {
			//Fast path for plain left-aligned text: no GetDC or GetTextExtentPoint32W needed.
			m_vecItemData.emplace_back(wsvText, std::wstring_view { }, std::wstring_view { }, rcTextOrig, false, false);
			return m_vecItemData;
		}

		auto hDC = params.hDC;
		const bool fOwnDC = (hDC == nullptr);
		if (fOwnDC) {
			hDC = ::GetDC(m_hWnd);
		}
		const auto hOldFont = ::SelectObject(hDC, m_hFntList);
		GDIUT::CRect rcTextCurr;

		const auto lmbAppendSegment = [&](std::wstring_view wsvSegment, std::wstring_view wsvLink = { },
			std::wstring_view wsvTitle = { }, bool fLink = false, bool fTitle = false) {
				SIZE size { };
				::GetTextExtentPoint32W(hDC, wsvSegment.data(), static_cast<int>(wsvSegment.size()), &size);
				if (rcTextCurr.IsRectNull()) {
					rcTextCurr.SetRect(rcTextOrig.left, rcTextOrig.top, rcTextOrig.left + size.cx, rcTextOrig.bottom);
				}
				else {
					rcTextCurr.left = rcTextCurr.right;
					rcTextCurr.right += size.cx;
				}
				iWidthTotal += size.cx;
				m_vecItemData.emplace_back(wsvSegment, wsvLink, wsvTitle, rcTextCurr, fLink, fTitle);
			};

		if (!fHasLink) {
			lmbAppendSegment(wsvText);
		}
		else {
			static constexpr std::wstring_view wsvTagLink { L"<link=" };
			static constexpr std::wstring_view wsvTagFirstClose { L">" };
			static constexpr std::wstring_view wsvTagLast { L"</link>" };
			static constexpr std::wstring_view wsvTagTitle { L"title=" };
			static constexpr std::wstring_view wsvQuote { L"\"" };

			std::size_t uzPosCurr { 0 };
			while (uzPosCurr < wsvText.size()) {
				const auto uzPosTagLink = wsvText.find(wsvTagLink, uzPosCurr);
				const auto uzPosLinkOpenQuote = uzPosTagLink != std::wstring_view::npos ?
					wsvText.find(wsvQuote, uzPosTagLink + wsvTagLink.size()) : std::wstring_view::npos;
				const auto uzPosLinkCloseQuote = uzPosLinkOpenQuote != std::wstring_view::npos ?
					wsvText.find(wsvQuote, uzPosLinkOpenQuote + wsvQuote.size()) : std::wstring_view::npos;
				const auto uzPosTagFirstClose = uzPosLinkCloseQuote != std::wstring_view::npos ?
					wsvText.find(wsvTagFirstClose, uzPosLinkCloseQuote + wsvQuote.size()) : std::wstring_view::npos;
				const auto uzPosTagLast = uzPosTagFirstClose != std::wstring_view::npos ?
					wsvText.find(wsvTagLast, uzPosTagFirstClose + wsvTagFirstClose.size()) : std::wstring_view::npos;

				if (uzPosTagLast == std::wstring_view::npos) {
					lmbAppendSegment(wsvText.substr(uzPosCurr));
					break;
				}

				if (uzPosTagLink > uzPosCurr) {
					lmbAppendSegment(wsvText.substr(uzPosCurr, uzPosTagLink - uzPosCurr));
				}

				const auto wsvTextBetweenTags = wsvText.substr(uzPosTagFirstClose + wsvTagFirstClose.size(),
					uzPosTagLast - (uzPosTagFirstClose + wsvTagFirstClose.size()));
				const auto wsvTextLink = wsvText.substr(uzPosLinkOpenQuote + wsvQuote.size(),
					uzPosLinkCloseQuote - uzPosLinkOpenQuote - wsvQuote.size());
				const auto wsvOpenTagAttrs = wsvText.substr(uzPosLinkCloseQuote + wsvQuote.size(),
					uzPosTagFirstClose - (uzPosLinkCloseQuote + wsvQuote.size()));

				bool fTitle { false };
				std::wstring_view wsvTextTitle;
				if (const auto uzPosTagTitle = wsvOpenTagAttrs.find(wsvTagTitle); uzPosTagTitle != std::wstring_view::npos) {
					if (const auto uzPosTitleOpenQuote = wsvOpenTagAttrs.find(wsvQuote, uzPosTagTitle + wsvTagTitle.size());
						uzPosTitleOpenQuote != std::wstring_view::npos) {
						if (const auto uzPosTitleCloseQuote = wsvOpenTagAttrs.find(wsvQuote, uzPosTitleOpenQuote + wsvQuote.size());
							uzPosTitleCloseQuote != std::wstring_view::npos) {
							wsvTextTitle = wsvOpenTagAttrs.substr(uzPosTitleOpenQuote + wsvQuote.size(),
								uzPosTitleCloseQuote - uzPosTitleOpenQuote - wsvQuote.size());
							fTitle = true;
						}
					}
				}

				lmbAppendSegment(wsvTextBetweenTags, wsvTextLink, wsvTextTitle, true, fTitle);
				uzPosCurr = uzPosTagLast + wsvTagLast.size();
			}
		}

		::SelectObject(hDC, hOldFont);
		if (fOwnDC) {
			::ReleaseDC(m_hWnd, hDC);
		}

		//Depending on column's data alignment we adjust rects coords to render properly.
		switch (iAlign) {
		case LVCFMT_CENTER:
			if (iWidthTotal < rcTextOrig.Width()) {
				const auto iRcOffset = (rcTextOrig.Width() - iWidthTotal) / 2;
				for (auto& iter : m_vecItemData) {
					if (iter.iIconIndex == -1) { //Offset only rects with text, not icons rects.
						iter.rc.OffsetRect(iRcOffset, 0);
					}
				}
			}
			break;
		case LVCFMT_RIGHT: {
			const auto iWidthRect = rcTextOrig.Width() - iIndentRc;
			if (iWidthTotal < iWidthRect) {
				const auto iRcOffset = iWidthRect - iWidthTotal;
				for (auto& iter : m_vecItemData) {
					if (iter.iIconIndex == -1) { //Offset only rects with text, not icons rects.
						iter.rc.OffsetRect(iRcOffset, 0);
					}
				}
			}
			break;
		}
		default:
			break;
		}
	}

	return m_vecItemData;
}

void CListEx::RedrawWindow()const {
	assert(IsWindow());
	::RedrawWindow(m_hWnd, nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW);
}

void CListEx::RecalcMeasure()const {
	//To get WM_MEASUREITEM after changing the font, SysListView32 requires an actual SetWindowPos height delta.
	GDIUT::CRect rc;
	::GetWindowRect(m_hWnd, rc);
	const auto iWidth = rc.Width();
	const auto iHeight = rc.Height();
	constexpr auto uFlags = SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOREDRAW;
	::SetWindowPos(m_hWnd, nullptr, 0, 0, iWidth, iHeight > 1 ? iHeight - 1 : 1, uFlags);
	::SetWindowPos(m_hWnd, nullptr, 0, 0, iWidth, iHeight, uFlags);
}

void CListEx::RecreateGridPen() {
	::DeleteObject(m_hPenGrid);
	const auto iGridWidth = m_dwGridWidth > 0 ? static_cast<int>((std::max)(1L, std::lround(m_dwGridWidth * GetDPIScale()))) : 0;
	m_hPenGrid = ::CreatePen(PS_SOLID, iGridWidth, m_stColors.clrListGrid);
}

void CListEx::SetFontSizeInPoints(float flSizePoints) {
	assert(IsCreated());
	if (!IsCreated()) {
		return;
	}

	//Prevent font size from being too small or too big.
	if (flSizePoints < 4.F || flSizePoints > 64.F) {
		return;
	}

	LOGFONTW lf { };
	::GetObjectW(m_hFntList, sizeof(lf), &lf);
	lf.lfHeight = -FontScaledPixelsFromPoints(flSizePoints);
	SetFont(lf);
}

void CListEx::TTCellShow(bool fShow, bool fTimer) {
	const TTTOOLINFOW ti { .cbSize { sizeof(TTTOOLINFOW) }, .lpszText { m_wstrTTText.data() } };
	if (fShow) {
		GDIUT::CPoint ptCur;
		::GetCursorPos(&ptCur);
		ptCur.Offset(std::lround(m_ptTTOffset.x * GetDPIScale()), std::lround(m_ptTTOffset.y * GetDPIScale()));
		::SendMessageW(m_hWndTTCell, TTM_TRACKPOSITION, 0, static_cast<LPARAM>(MAKELONG(ptCur.x, ptCur.y)));
		::SendMessageW(m_hWndTTCell, TTM_SETTITLEW, TTI_NONE, reinterpret_cast<LPARAM>(m_wstrTTCaption.data()));
		::SendMessageW(m_hWndTTCell, TTM_UPDATETIPTEXTW, 0, reinterpret_cast<LPARAM>(&ti));
		m_tmTT = std::chrono::steady_clock::now();
		::SetTimer(m_hWnd, s_uIDTTTCellCheck, 300, nullptr); //Timer to check whether mouse has left subitem's rect.
	}
	else {
		::KillTimer(m_hWnd, s_uIDTTTCellCheck);

		//When hiding tooltip by timer we not nullify the m_htiCurrCell.
		//Otherwise tooltip will be shown again after mouse movement,
		//even if cursor didn't leave current cell area.
		if (!fTimer) {
			m_htiCurrCell.iItem = -1;
			m_htiCurrCell.iSubItem = -1;
		}

		m_fCellTTActive = false;
	}
	::SendMessageW(m_hWndTTCell, TTM_TRACKACTIVATE, fShow, reinterpret_cast<LPARAM>(&ti));
}

void CListEx::TTLinkShow(bool fShow, bool fTimer) {
	const TTTOOLINFOW ti { .cbSize { sizeof(TTTOOLINFOW) }, .lpszText { m_wstrTTText.data() } };
	if (fShow) {
		GDIUT::CPoint ptCur;
		::GetCursorPos(&ptCur);
		ptCur.Offset(std::lround(m_ptTTOffset.x * GetDPIScale()), std::lround(m_ptTTOffset.y * GetDPIScale()));
		::SendMessageW(m_hWndTTLink, TTM_TRACKPOSITION, 0, static_cast<LPARAM>(MAKELONG(ptCur.x, ptCur.y)));
		::SendMessageW(m_hWndTTLink, TTM_UPDATETIPTEXTW, 0, reinterpret_cast<LPARAM>(&ti));
		m_tmTT = std::chrono::steady_clock::now();
		::SetTimer(m_hWnd, s_uIDTTTLinkCheck, 300, nullptr); //Timer to check whether mouse has left link's rect.
	}
	else {
		::KillTimer(m_hWnd, s_uIDTTTLinkCheck);
		if (!fTimer) {
			m_htiCurrLink.iItem = -1;
			m_htiCurrLink.iSubItem = -1;
			m_rcLinkCurr.SetRectEmpty();
		}

		m_fLinkTTActive = false;
	}
	::SendMessageW(m_hWndTTLink, TTM_TRACKACTIVATE, fShow, reinterpret_cast<LPARAM>(&ti));
}

void CListEx::TTHLShow(bool fShow, UINT uRow) {
	TTTOOLINFOW ti { .cbSize { sizeof(TTTOOLINFOW) } };
	if (fShow) {
		POINT ptCur;
		::GetCursorPos(&ptCur);
		wchar_t warrOffset[32];
		*std::format_to(warrOffset, L"Row: {}", uRow) = L'\0';
		ti.lpszText = warrOffset;
		::SendMessageW(m_hWndTTRow, TTM_TRACKPOSITION, 0, static_cast<LPARAM>(MAKELONG(
			ptCur.x - std::lround(5 * GetDPIScale()), ptCur.y - std::lround(20 * GetDPIScale()))));
		::SendMessageW(m_hWndTTRow, TTM_UPDATETIPTEXTW, 0, reinterpret_cast<LPARAM>(&ti));
		ti.lpszText = nullptr;
	}

	::SendMessageW(m_hWndTTRow, TTM_TRACKACTIVATE, fShow, reinterpret_cast<LPARAM>(&ti));
}

void CListEx::UpdateDPIScale() {
	m_flDPIScale = GDIUT::GetDPIScaleForHWND(m_hWnd);
}

auto CListEx::WMCommand(const MSG& msg)->LRESULT {
	const auto uCtrlID = LOWORD(msg.wParam); //Control ID.
	const auto uCode = HIWORD(msg.wParam);
	if (uCtrlID == s_uIDEditInPlace && uCode == EN_KILLFOCUS) {
		OnEditInPlaceKillFocus();
		return 0;
	}

	return GDIUT::DefSubclassProc(msg);
}

auto CListEx::WMDestroy()->LRESULT {
	if (m_hWndParent != nullptr) {
		::RemoveWindowSubclass(m_hWndParent, ParentSubclassProc, reinterpret_cast<UINT_PTR>(this));
		m_hWndParent = nullptr;
	}

	::DestroyWindow(m_hWndTTCell);
	::DestroyWindow(m_hWndTTLink);
	::DestroyWindow(m_hWndTTRow);
	::DestroyWindow(m_hWndEditInPlace);
	::DeleteObject(m_hFntList);
	::DeleteObject(m_hFntListUnderline);
	::DeleteObject(m_hPenGrid);
	m_BackBuf.Release();
	m_hWnd = nullptr;
	m_hWndTTCell = nullptr;
	m_hWndTTLink = nullptr;
	m_hWndTTRow = nullptr;
	m_hWndEditInPlace = nullptr;
	m_hFntList = nullptr;
	m_hFntListUnderline = nullptr;
	m_hPenGrid = nullptr;
	m_hImgListSmall = nullptr;
	m_pVirtual = nullptr;
	m_fOwnerData = false;
	m_fCreated = false;
	m_fFullRowSelect = false;
	m_htiLastTTCheck = { .iItem { -1 }, .iSubItem { -1 } };
	m_sizeImgSmall = { };

	return 0;
}

auto CListEx::WMDPIChangedAfterParent()->LRESULT {
	//Take the current font size, in points, with the old DPI.
	const auto flFontSizePoints = FontPointsFromScaledPixels(GetFontSizeInPixels());
	UpdateDPIScale(); //Set new DPI scale.
	RecreateGridPen();
	SetFontSizeInPoints(flFontSizePoints);
	m_BackBuf.Release();

	return 0;
}

auto CListEx::WMEraseBkgnd()->LRESULT {
	return TRUE;
}

auto CListEx::WMHScroll(const MSG& msg)->LRESULT {
	m_htiLastTTCheck = { .iItem { -1 }, .iSubItem { -1 } };
	EditInPlaceShow(false);
	GetHeaderCtrl().RedrawWindow();
	GDIUT::DefSubclassProc(msg);

	return 0;
}

auto CListEx::WMLButtonDblClk(const MSG& msg)->LRESULT {
	const POINT pt { .x { GDIUT::GetXLPARAM(msg.lParam) }, .y { GDIUT::GetYLPARAM(msg.lParam) } };
	LVHITTESTINFO hti { .pt { pt } };
	HitTest(&hti);
	if (hti.iItem < 0 || hti.iSubItem < 0)
		return GDIUT::DefSubclassProc(msg);

	if (!m_fEditSingleClick && GetHeaderCtrl().IsEditable(hti.iSubItem)) {
		m_htiEdit = hti;
		return EditInPlaceShow() ? 0 : GDIUT::DefSubclassProc(msg);
	}

	return GDIUT::DefSubclassProc(msg);
}

auto CListEx::WMLButtonDown(const MSG& msg)->LRESULT {
	const POINT pt { .x { GDIUT::GetXLPARAM(msg.lParam) }, .y { GDIUT::GetYLPARAM(msg.lParam) } };
	LVHITTESTINFO hti { .pt { pt } };
	HitTest(&hti);

	//Destroy edit-box if clicked in any place other than current edit-box cell.
	if (hti.iItem != m_htiEdit.iItem || hti.iSubItem != m_htiEdit.iSubItem) {
		EditInPlaceShow(false);
	}

	if (hti.iItem < 0 || hti.iSubItem < 0) {
		return GDIUT::DefSubclassProc(msg);
	}

	wchar_t buff[s_u32CacheSizeWchars];
	const auto spnItemData = ParseItemData({ .spnBuff { buff }, .iItem { hti.iItem }, .iSubItem { hti.iSubItem },
		.fLinksOnly { true } });
	if (const auto itFind = std::ranges::find_if(spnItemData, [&](const ITEMDATA& itemData) {
		return itemData.fLink && itemData.rc.PtInRect(pt); }); itFind != spnItemData.end()) {
		m_fLDownAtLink = true;
		m_rcLinkCurr = itFind->rc;
		return 0; //Do not call default handler.
	}

	if (m_fEditSingleClick && GetHeaderCtrl().IsEditable(hti.iSubItem)) {
		m_htiEdit = hti;
		return EditInPlaceShow() ? 0 : GDIUT::DefSubclassProc(msg);
	}

	return GDIUT::DefSubclassProc(msg);
}

auto CListEx::WMLButtonUp(const MSG& msg)->LRESULT {
	const POINT pt { .x { GDIUT::GetXLPARAM(msg.lParam) }, .y { GDIUT::GetYLPARAM(msg.lParam) } };
	LVHITTESTINFO hti { .pt { pt } };
	HitTest(&hti);
	if (hti.iItem < 0 || hti.iSubItem < 0) {
		m_fLDownAtLink = false;
		return GDIUT::DefSubclassProc(msg);
	}

	if (m_fLDownAtLink) {
		wchar_t buff[s_u32CacheSizeWchars];
		const auto spnItemData = ParseItemData({ .spnBuff { buff }, .iItem { hti.iItem }, .iSubItem { hti.iSubItem },
			.fLinksOnly { true } });
		if (const auto itFind = std::ranges::find_if(spnItemData, [&](const ITEMDATA& itemData) {
			return itemData.fLink && itemData.rc == m_rcLinkCurr && itemData.rc.PtInRect(pt); }); itFind != spnItemData.end()) {
			m_rcLinkCurr.SetRectEmpty();
			m_fLDownAtLink = false;
			const auto u32CtrlID = GetDlgCtrlID();
			const LISTEXLINKINFO lli { .hdr { .hwndFrom { m_hWnd }, .idFrom { u32CtrlID }, .code { LISTEX_MSG_LINKCLICK } },
				.wstrLinkText { itFind->wsvLink }, .ptClick { pt }, .iItem { hti.iItem }, .iSubItem { hti.iSubItem } };
			::SendMessageW(::GetParent(m_hWnd), WM_NOTIFY, static_cast<WPARAM>(u32CtrlID), reinterpret_cast<LPARAM>(&lli));
			return 0;
		}
	}

	m_rcLinkCurr.SetRectEmpty();
	m_fLDownAtLink = false;

	return GDIUT::DefSubclassProc(msg);
}

auto CListEx::WMLVMSetExtendedListViewStyle(const MSG& msg)->LRESULT {
	const auto lRes = GDIUT::DefSubclassProc(msg);
	m_fFullRowSelect = (GetExtendedStyle() & LVS_EX_FULLROWSELECT) != 0;
	return lRes;
}

auto CListEx::WMLVMSetImageList(const MSG& msg)->LRESULT {
	const auto lRes = GDIUT::DefSubclassProc(msg);
	if (msg.wParam == LVSIL_SMALL) {
		m_hImgListSmall = reinterpret_cast<HIMAGELIST>(msg.lParam);
		if (m_hImgListSmall != nullptr) {
			::ImageList_GetIconSize(m_hImgListSmall, reinterpret_cast<int*>(&m_sizeImgSmall.cx),
				reinterpret_cast<int*>(&m_sizeImgSmall.cy));
		}
		else {
			m_sizeImgSmall = { };
		}
		RecalcMeasure();
	}
	return lRes;
}

auto CListEx::WMMouseWheel(const MSG& msg)->LRESULT {
	const auto wDelta = GET_WHEEL_DELTA_WPARAM(msg.wParam);
	const auto wFlags = GET_KEYSTATE_WPARAM(msg.wParam);
	if (wFlags == MK_CONTROL) {
		FontSizeIncDec(wDelta > 0);
		return 0;
	}

	m_htiLastTTCheck = { .iItem { -1 }, .iSubItem { -1 } };
	EditInPlaceShow(false);
	GetHeaderCtrl().RedrawWindow();

	return GDIUT::DefSubclassProc(msg);
}

auto CListEx::WMMouseMove(const MSG& msg)->LRESULT {
	const POINT pt { .x { GDIUT::GetXLPARAM(msg.lParam) }, .y { GDIUT::GetYLPARAM(msg.lParam) } };
	LVHITTESTINFO hti { .pt { pt } };
	HitTest(&hti);

	bool fCurLinkRc { false }; //Cursor at a link's rect area?
	if (m_fLinks && hti.iItem >= 0 && hti.iSubItem >= 0) {
		//Fast path: if cursor is still inside the active link rect, no need to re-parse the cell.
		if (!m_rcLinkCurr.IsRectEmpty() && m_htiCurrLink.iItem == hti.iItem
			&& m_htiCurrLink.iSubItem == hti.iSubItem && m_rcLinkCurr.PtInRect(pt)) {
			fCurLinkRc = true;
		}
		else {
			wchar_t buff[s_u32CacheSizeWchars];
			const auto spnItemData = ParseItemData({ .spnBuff { buff }, .iItem { hti.iItem }, .iSubItem { hti.iSubItem },
				.fLinksOnly { true } });
			const auto itLink = std::ranges::find_if(spnItemData, [&](const ITEMDATA& itemData) {
				return itemData.fLink && itemData.rc.PtInRect(pt); });
			if (itLink != spnItemData.end()) {
				fCurLinkRc = true;
				if (m_fLinkTooltip && !m_fLDownAtLink && m_rcLinkCurr != itLink->rc) {
					TTLinkShow(false);
					m_fLinkTTActive = true;
					m_rcLinkCurr = itLink->rc;
					m_htiCurrLink.iItem = hti.iItem;
					m_htiCurrLink.iSubItem = hti.iSubItem;
					m_wstrTTText = itLink->fTitle ? itLink->wsvTitle : itLink->wsvLink;
					if (m_dwTTDelayTime > 0) {
						::SetTimer(m_hWnd, s_uIDTTTLinkActivate, m_dwTTDelayTime, nullptr); //Activate link's tooltip after delay.
					}
					else {
						TTLinkShow(true); //Activate immediately.
					}
				}
			}
		}
	}

	m_fHandCursor = fCurLinkRc && m_fLinkCursor;

	if (fCurLinkRc) { //Link's rect is under the cursor.
		if (m_fCellTTActive) { //If there is a cell's tooltip atm, hide it.
			TTCellShow(false);
		}
		m_htiLastTTCheck = { .iItem { -1 }, .iSubItem { -1 } };
		return 0; //Do not process further, cursor is on the link's rect.
	}

	m_rcLinkCurr.SetRectEmpty(); //If cursor is not over any link.
	m_fLDownAtLink = false;

	if (m_fLinkTTActive) { //If there was a link's tool-tip shown, hide it.
		TTLinkShow(false);
	}

	//Only query parent via GetTooltip() when entering a different cell.
	if (hti.iItem != m_htiLastTTCheck.iItem || hti.iSubItem != m_htiLastTTCheck.iSubItem) {
		m_htiLastTTCheck.iItem = hti.iItem;
		m_htiLastTTCheck.iSubItem = hti.iSubItem;

		if (const auto optTT = GetTooltip(hti.iItem, hti.iSubItem); optTT) {
			if (m_htiCurrCell.iItem != hti.iItem || m_htiCurrCell.iSubItem != hti.iSubItem) {
				m_fCellTTActive = true;
				m_htiCurrCell.iItem = hti.iItem;
				m_htiCurrCell.iSubItem = hti.iSubItem;
				m_wstrTTText = optTT->wsvText;       //Tooltip text.
				m_wstrTTCaption = optTT->wsvCaption; //Tooltip caption.
				if (m_dwTTDelayTime > 0) {
					::SetTimer(m_hWnd, s_uIDTTTCellActivate, m_dwTTDelayTime, nullptr); //Activate cell's tooltip after delay.
				}
				else {
					TTCellShow(true); //Activate immediately.
				}
			}
		}
		else {
			if (m_fCellTTActive) {
				TTCellShow(false);
			}
			else {
				m_htiCurrCell.iItem = -1;
				m_htiCurrCell.iSubItem = -1;
			}
		}
	}

	return 0;
}

auto CListEx::WMNotify(const MSG& msg)->LRESULT {
	if (!m_fCreated) {
		return GDIUT::DefSubclassProc(msg);
	}

	//HDN_ITEMCLICK messages should be handled here first, to set m_fSortAscending 
	//and m_iSortColumn. And only then this message goes to parent window in form
	//of HDN_ITEMCLICK and LVN_COLUMNCLICK.
	//If we execute this code in LVN_COLUMNCLICK handler, it will be handled only
	//AFTER the parent window handles LVN_COLUMNCLICK.
	//Briefly: CListEx::OnLvnColumnClick fires up only AFTER LVN_COLUMNCLICK sent to the parent.

	const auto pNMHDR = reinterpret_cast<NMHDR*>(msg.lParam);
	const auto pNMLV = reinterpret_cast<LPNMHEADERW>(msg.lParam);
	switch (pNMHDR->idFrom) {
	case 0: //Header control.
		switch (pNMHDR->code) {
		case HDN_BEGINDRAG:
		case HDN_BEGINTRACKA:
		case HDN_BEGINTRACKW:
			if (GetHeaderCtrl().IsHidden(pNMLV->iItem)) {
				return TRUE; //Return TRUE to disable further drag/track processing by the Header control.
			}
			break;
		case HDN_ENDDRAG: {
			auto& hdr = GetHeaderCtrl();
			if (pNMLV->pitem != nullptr && (pNMLV->pitem->mask & HDI_ORDER) && pNMLV->pitem->iOrder >= 0) {
				if (const auto uHidden = hdr.GetHiddenCount(); uHidden > 0) {
					const auto iMaxVisibleOrder = hdr.GetItemCount() - static_cast<int>(uHidden) - 1;
					if (pNMLV->pitem->iOrder > iMaxVisibleOrder) {
						pNMLV->pitem->iOrder = iMaxVisibleOrder;
					}
				}
				hdr.OnEndDrag(pNMLV->iItem, pNMLV->pitem->iOrder);
			}
			break;
		}
		case HDN_ITEMCLICKA:
		case HDN_ITEMCLICKW:
			if (IsSortable()) {
				GetHeaderCtrl().SortColumn(pNMLV->iItem);

				if (!m_fOwnerData) {
					SortItemsEx(m_pfnCompare ? m_pfnCompare : DefCompareFunc, reinterpret_cast<DWORD_PTR>(this));
				}
			}
			break;
		default: break;
		}
		break;
	case s_uIDEditInPlace: //Edit in-place control.
		switch (pNMHDR->code) {
		case VK_RETURN:
		case VK_ESCAPE:
			OnNotifyEditInPlace(pNMHDR);
			break;
		default: break;
		}
		break;
	default: break;
	}

	return GDIUT::DefSubclassProc(msg);
}

auto CListEx::WMPaint() -> LRESULT {
	const GDIUT::CPaintDC dcPaint(m_hWnd);
	GDIUT::CRect rcClient;
	::GetClientRect(m_hWnd, rcClient);
	const GDIUT::CRect rcHdr = GetHeaderCtrl().GetClientRect();

	//Prevent BitBlt in ~CMemDC() from overwriting the child header control.
	::ExcludeClipRect(dcPaint.GetHDC(), rcHdr.left, rcHdr.top, rcHdr.right, rcHdr.bottom);

	//Size the memory bitmap to the list body only (do NOT shift rcClient.bottom).
	rcClient.top += rcHdr.Height();
	if (rcClient.IsRectEmpty()) {
		return 0;
	}

	const GDIUT::CMemDC dcMem(dcPaint, rcClient, m_BackBuf);
	dcMem.FillSolidRect(rcClient, m_stColors.clrNWABk);

	return ::DefSubclassProc(m_hWnd, WM_PAINT, reinterpret_cast<WPARAM>(dcMem.GetHDC()), 0);
}

auto CListEx::WMSetCursor(const MSG& msg)->LRESULT {
	if (m_fHandCursor) {
		static const auto hCurHand = static_cast<HCURSOR>(::LoadImageW(nullptr, IDC_HAND, IMAGE_CURSOR, 0, 0,
			LR_DEFAULTSIZE | LR_SHARED));
		::SetCursor(hCurHand);
		return TRUE;
	}

	return GDIUT::DefSubclassProc(msg); //To set appropriate cursor.
}

auto CListEx::WMTimer(const MSG& msg)->LRESULT {
	const auto uzIDEvent = static_cast<UINT_PTR>(msg.wParam);
	if (uzIDEvent != s_uIDTTTCellActivate && uzIDEvent != s_uIDTTTLinkActivate
		&& uzIDEvent != s_uIDTTTCellCheck && uzIDEvent != s_uIDTTTLinkCheck) {
		return GDIUT::DefSubclassProc(msg);
	}

	POINT ptCur;
	::GetCursorPos(&ptCur);
	POINT ptCurClient { ptCur };
	::ScreenToClient(m_hWnd, &ptCurClient);
	LVHITTESTINFO hitInfo { .pt { ptCurClient } };
	HitTest(&hitInfo);

	switch (uzIDEvent) {
	case s_uIDTTTCellActivate:
		::KillTimer(m_hWnd, s_uIDTTTCellActivate);
		if (m_htiCurrCell.iItem == hitInfo.iItem && m_htiCurrCell.iSubItem == hitInfo.iSubItem) {
			TTCellShow(true);
		}
		else {
			m_fCellTTActive = false;
			m_htiCurrCell = { .iItem { -1 }, .iSubItem { -1 } };
		}
		break;
	case s_uIDTTTLinkActivate:
		::KillTimer(m_hWnd, s_uIDTTTLinkActivate);
		if (m_rcLinkCurr.PtInRect(ptCurClient)) {
			TTLinkShow(true);
		}
		else {
			m_fLinkTTActive = false;
			m_htiCurrLink = { .iItem { -1 }, .iSubItem { -1 } };
			m_rcLinkCurr.SetRectEmpty();
		}
		break;
	case s_uIDTTTCellCheck:
	{
		//If cursor has left cell's rect, or time run out.
		const auto msElapsed = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - m_tmTT).count();
		if (m_htiCurrCell.iItem != hitInfo.iItem || m_htiCurrCell.iSubItem != hitInfo.iSubItem) {
			TTCellShow(false);
		}
		else if (msElapsed >= m_dwTTShowTime) {
			TTCellShow(false, true);
		}
	}
	break;
	case s_uIDTTTLinkCheck:
	{
		//If cursor has left link subitem's rect, or time run out.
		const auto msElapsed = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - m_tmTT).count();
		if (m_htiCurrLink.iItem != hitInfo.iItem || m_htiCurrLink.iSubItem != hitInfo.iSubItem) {
			TTLinkShow(false);
		}
		else if (msElapsed >= m_dwTTShowTime) {
			TTLinkShow(false, true);
		}
	}
	break;
	default:
		GDIUT::DefSubclassProc(msg);
		break;
	}

	return 0;
}

auto CListEx::WMVScroll(const MSG& msg)->LRESULT {
	m_htiLastTTCheck = { .iItem { -1 }, .iSubItem { -1 } };
	EditInPlaceShow(false);

	if (m_fOwnerData && m_fHighLatency) {
		if (const auto wSBCode = LOWORD(msg.wParam); wSBCode != SB_THUMBTRACK) {
			if (m_fHLFlag) {
				m_fHLFlag = false;
				TTHLShow(false, 0);
				EnsureVisible(static_cast<int>(m_uHLItem), false);
				return 0;
			}
			TTHLShow(false, 0);
			return GDIUT::DefSubclassProc(msg);
		}
		else {
			m_fHLFlag = true;
			SCROLLINFO si { .cbSize { sizeof(SCROLLINFO) }, .fMask { SIF_TRACKPOS } };
			::GetScrollInfo(m_hWnd, SB_VERT, &si);
			m_uHLItem = static_cast<UINT>((std::max)(0, si.nTrackPos));
			TTHLShow(true, m_uHLItem + 1); //1-based row number for display.
			return 0;
		}
	}

	return GDIUT::DefSubclassProc(msg);
}

auto CListEx::SubclassProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam,
	UINT_PTR uIDSubclass, [[maybe_unused]] DWORD_PTR dwRefData) -> LRESULT {
	if (uMsg == WM_NCDESTROY) {
		::RemoveWindowSubclass(hWnd, SubclassProc, uIDSubclass);
	}

	const auto pListEx = reinterpret_cast<CListEx*>(uIDSubclass);
	return pListEx->ProcessMsg({ .hwnd { hWnd }, .message { uMsg }, .wParam { wParam }, .lParam { lParam } });
}

auto CListEx::EditSubclassProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam,
	UINT_PTR uIdSubclass, [[maybe_unused]] DWORD_PTR dwRefData)->LRESULT {
	switch (uMsg) {
	case WM_GETDLGCODE:
		return DLGC_WANTALLKEYS;
	case WM_KEYDOWN:
		if (wParam == VK_ESCAPE || wParam == VK_RETURN) {
			const NMHDR hdr { .hwndFrom { hWnd }, .idFrom { s_uIDEditInPlace }, .code { static_cast<UINT>(wParam) } };
			::SendMessageW(::GetParent(hWnd), WM_NOTIFY, 0, reinterpret_cast<LPARAM>(&hdr));
		}
		break;
	case WM_NCDESTROY:
		::RemoveWindowSubclass(hWnd, EditSubclassProc, uIdSubclass);
		break;
	default:
		break;
	}

	return ::DefSubclassProc(hWnd, uMsg, wParam, lParam);
}

auto CListEx::ParentSubclassProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam,
	UINT_PTR uIDSubclass, [[maybe_unused]] DWORD_PTR dwRefData)->LRESULT {
	const auto pListEx = reinterpret_cast<CListEx*>(uIDSubclass);

	switch (uMsg) {
	case WM_DRAWITEM: {
		if (const auto pDIS = reinterpret_cast<LPDRAWITEMSTRUCT>(lParam);
			pDIS != nullptr && pDIS->hwndItem == pListEx->m_hWnd) {
			pListEx->DrawItem(pDIS);
			return TRUE;
		}
		break;
	}
	case WM_MEASUREITEM: {
		if (const auto pMIS = reinterpret_cast<LPMEASUREITEMSTRUCT>(lParam);
			pMIS != nullptr && pMIS->CtlType == ODT_LISTVIEW
			&& pMIS->CtlID == pListEx->GetDlgCtrlID()) {
			pListEx->MeasureItem(pMIS);
			return TRUE;
		}
		break;
	}
	case WM_NCDESTROY:
		::RemoveWindowSubclass(hWnd, ParentSubclassProc, uIDSubclass);
		pListEx->m_hWndParent = nullptr;
		break;
	default:
		break;
	}

	return ::DefSubclassProc(hWnd, uMsg, wParam, lParam);
}