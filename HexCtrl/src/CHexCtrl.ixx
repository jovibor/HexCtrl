/****************************************************************************************
* Copyright © 2018-present Jovibor https://github.com/jovibor/                          *
* Hex Control for Windows applications.                                                 *
* Official git repository: https://github.com/jovibor/HexCtrl/                          *
* This software is available under "The HexCtrl License", see the LICENSE file.         *
****************************************************************************************/
module;
#include <SDKDDKVer.h>
#include "../HexCtrl.h"
#include "dep/rapidjson-amalgam.h"
#include "res/HexCtrlRes.h"
#include <Windows.h>
#include <commctrl.h>
#include <algorithm>
#include <bit>
#include <cassert>
#include <cmath>
#include <chrono>
#include <cwctype>
#include <format>
#include <fstream>
#include <limits>
#include <memory>
#include <numeric>
#include <optional>
#include <random>
#include <ranges>
#include <ratio>
#include <span>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>
export module HEXCTRL;

import :CHexScroll;
import :CHexSelection;
import :CHexDlgBkmMgr;
import :CHexDlgCodepage;
import :CHexDlgDataInterp;
import :CHexDlgGoTo;
import :CHexDlgModify;
import :CHexDlgProgress;
import :CHexDlgSearch;
import :CHexDlgTemplMgr;
import :HexUtility;

using namespace HEXCTRL::INTERNAL;

namespace HEXCTRL::INTERNAL {
	class CHexDlgAbout final {
	public:
		CHexDlgAbout(HINSTANCE hInstRes) { assert(hInstRes != nullptr); m_hInstRes = hInstRes; }
		auto DoModal(HWND hWndParent = nullptr) -> INT_PTR;
		[[nodiscard]] auto ProcessMsg(const MSG& msg) -> INT_PTR;
	private:
		void CreateRes();
		auto WMCommand(const MSG& msg) -> INT_PTR;
		auto WMDestroy() -> INT_PTR;
		auto WMDPIChanged(const MSG& msg) -> INT_PTR;
		auto WMInitDialog(const MSG& msg) -> INT_PTR;
	private:
		GDIUT::CLinkCtrl m_LinkGithub;
		GDIUT::CWnd m_Wnd;      //Main window.
		HINSTANCE m_hInstRes { };
		HBITMAP m_hBmpLogo { }; //Logo bitmap.
	};
}

auto CHexDlgAbout::DoModal(HWND hWndParent)->INT_PTR {
	return ::DialogBoxParamW(m_hInstRes, MAKEINTRESOURCEW(IDD_HEXCTRL_ABOUT),
		hWndParent, GDIUT::DlgProc<CHexDlgAbout>, reinterpret_cast<LPARAM>(this));
}

auto CHexDlgAbout::ProcessMsg(const MSG& msg)->INT_PTR {
	switch (msg.message) {
	case WM_COMMAND: return WMCommand(msg);
	case WM_DESTROY: return WMDestroy();
	case WM_DPICHANGED: return WMDPIChanged(msg);
	case WM_INITDIALOG: return WMInitDialog(msg);
	default:
		return 0;
	}
}

void CHexDlgAbout::CreateRes() {
	::DeleteObject(m_hBmpLogo);
	const auto iSizeIcon = static_cast<int>(32 * GDIUT::GetDPIScaleForHWND(m_Wnd));
	m_hBmpLogo = static_cast<HBITMAP>(::LoadImageW(m_hInstRes, MAKEINTRESOURCEW(IDB_HEXCTRL_LOGO),
		IMAGE_BITMAP, iSizeIcon, iSizeIcon, LR_CREATEDIBSECTION));
	m_Wnd.GetDlgItem(IDC_HEXCTRL_ABOUT_LOGO).SendMsg(STM_SETIMAGE, IMAGE_BITMAP, reinterpret_cast<LPARAM>(m_hBmpLogo));
}

auto CHexDlgAbout::WMCommand(const MSG& msg)->INT_PTR {
	const auto uCtrlID = LOWORD(msg.wParam);
	switch (uCtrlID) {
	case IDOK:
	case IDCANCEL:
		m_Wnd.EndDialog(IDOK);
		break;
	default:
		return FALSE;
	}
	return TRUE;
}

auto CHexDlgAbout::WMDestroy()->INT_PTR {
	::DeleteObject(m_hBmpLogo);

	return TRUE;
}

auto CHexDlgAbout::WMDPIChanged([[maybe_unused]] const MSG& msg)->INT_PTR {
	m_LinkGithub.WMDPIChanged();
	CreateRes();
	return 0;
}

auto CHexDlgAbout::WMInitDialog(const MSG& msg)->INT_PTR {
	m_Wnd.Attach(msg.hwnd);
	m_LinkGithub.Initialize(m_Wnd, IDC_HEXCTRL_ABOUT_STAT_LINKGH);
	CreateRes();

	const auto wstrVersion = std::format(L"Hex Control for Windows apps, v{}.{}.{}\r\nCopyright © 2018-present Jovibor",
		HEXCTRL_VERSION_MAJOR, HEXCTRL_VERSION_MINOR, HEXCTRL_VERSION_PATCH);
	::SetWindowTextW(m_Wnd.GetDlgItem(IDC_HEXCTRL_ABOUT_STAT_VERSION), wstrVersion.data());

	return TRUE;
}


//CHexCtrl.

namespace HEXCTRL::INTERNAL {
	class CHexCtrl final : public IHexCtrl {
	public:
		explicit CHexCtrl();
		CHexCtrl(const CHexCtrl&) = delete;
		CHexCtrl(CHexCtrl&&) = delete;
		CHexCtrl& operator=(const CHexCtrl&) = delete;
		CHexCtrl& operator=(CHexCtrl&&) = delete;
		~CHexCtrl()override;
		void ClearData()override;
		bool Create(const HEXCREATE& hc)override;
		bool CreateDialogCtrl(UINT uCtrlID, HWND hWndParent)override;
		void Delete()override;
		bool DeleteData(HEXSPAN hs)override;
		void DestroyWindow()override;
		void ExecuteCmd(EHexCmd eCmd)override;
		[[nodiscard]] auto GetActualWidth()const -> int override;
		[[nodiscard]] auto GetBaseAddress()const -> std::uint64_t override;
		[[nodiscard]] auto GetBookmarks() -> IHexBookmarks* override;
		[[nodiscard]] auto GetCacheSize()const -> std::uint32_t override;
		[[nodiscard]] auto GetCapacity()const -> std::uint32_t override;
		[[nodiscard]] auto GetCaretPos()const -> std::uint64_t override;
		[[nodiscard]] auto GetCharsExtraSpace()const -> std::uint32_t override;
		[[nodiscard]] auto GetCodepage()const -> int override;
		[[nodiscard]] auto GetColors()const -> const HEXCOLORS & override;
		[[nodiscard]] auto GetData(HEXSPAN hss)const -> SpanByte override;
		[[nodiscard]] auto GetDataSize()const -> std::uint64_t override;
		[[nodiscard]] auto GetDateInfo()const -> std::tuple<std::uint32_t, wchar_t> override;
		[[nodiscard]] auto GetDlgItemHandle(EHexDlgItem eItem)const -> HWND override;
		[[nodiscard]] auto GetFont(bool fMain = true)const -> LOGFONTW override;
		[[nodiscard]] auto GetGroupSize()const -> std::uint32_t override;
		[[nodiscard]] auto GetHWND()const -> HWND override;
		[[nodiscard]] auto GetMenuHandle()const -> HMENU override;
		[[nodiscard]] auto GetPagesCount()const -> std::uint64_t override;
		[[nodiscard]] auto GetPagePos()const -> std::uint64_t override;
		[[nodiscard]] auto GetPageSize()const -> std::uint32_t override;
		[[nodiscard]] auto GetScrollRatio()const -> std::tuple<float, bool> override;
		[[nodiscard]] auto GetSelection()const -> SpanCHexSpan override;
		[[nodiscard]] auto GetTemplates() -> IHexTemplates* override;
		[[nodiscard]] auto GetUnprintableChar()const -> wchar_t override;
		[[nodiscard]] auto GetWndHandle(EHexWnd eWnd, bool fCreate)const -> HWND override;
		void GoToOffset(std::uint64_t u64Offset, int iPosAt = 0)override;
		[[nodiscard]] bool HasSelection()const override;
		[[nodiscard]] auto HitTest(POINT pt, bool fScreen)const -> std::optional<HEXHITTEST> override;
		bool InsertData(std::uint64_t u64Offset, SpanCByte spnData)override;
		[[nodiscard]] bool IsAutoFitCapacity()const override;
		[[nodiscard]] bool IsCmdAvail(EHexCmd eCmd)const override;
		[[nodiscard]] bool IsCreated()const override;
		[[nodiscard]] bool IsDataSet()const override;
		[[nodiscard]] bool IsHexCharsUpper()const override;
		[[nodiscard]] bool IsInfoBarShown()const override;
		[[nodiscard]] bool IsInsertMode()const override;
		[[nodiscard]] bool IsMutable()const override;
		[[nodiscard]] bool IsOffsetAsHex()const override;
		[[nodiscard]] auto IsOffsetVisible(std::uint64_t u64Offset)const -> HEXVISION override;
		[[nodiscard]] bool IsResizable()const override;
		[[nodiscard]] bool IsVirtual()const override;
		[[nodiscard]] auto MapFlatToVirtual(std::uint64_t u64OffsetFlat)const -> std::optional<std::uint64_t> override;
		[[nodiscard]] auto MapVirtualToFlat(std::uint64_t u64OffsetVirt)const -> std::optional<std::uint64_t> override;
		void ModifyData(const HEXMODIFY& hm)override;
		[[nodiscard]] bool PreTranslateMsg(MSG* pMsg)override;
		[[nodiscard]] auto ProcessMsg(const MSG& msg) -> LRESULT;
		void Redraw()override;
		void SetAutoFitCapacity(bool fAutoFit) override;
		void SetBaseAddress(std::uint64_t u64BaseAddr)override;
		void SetCacheSize(std::uint32_t u32Size)override;
		void SetCapacity(std::uint32_t u32Capacity)override;
		void SetCaretPos(std::uint64_t u64Offset, bool fHighLow = true)override;
		void SetCharsExtraSpace(std::uint32_t u32Space)override;
		void SetCodepage(int iCodepage)override;
		void SetColors(const HEXCOLORS& hc)override;
		bool SetConfig(std::wstring_view wsvPath)override;
		void SetData(const HEXDATA& hd)override;
		void SetDateInfo(std::uint32_t u32Format, wchar_t wchSepar)override;
		void SetDlgProperties(EHexWnd eWnd, std::uint64_t u64Flags)override;
		void SetFont(const LOGFONTW& lf, bool fMain = true)override;
		void SetGroupSize(std::uint32_t u32Size)override;
		void SetHexCharsUpper(bool fUpper)override;
		void SetInsertMode(bool fInsert)override;
		void SetMenuItem(EHexMenuItem eItem, const MENUITEMINFOW& mii)override;
		void SetMutable(bool fMutable)override;
		void SetOffsetAsHex(bool fAsHex)override;
		void SetPageSize(std::uint32_t u32Size, std::wstring_view wsvName)override;
		void SetRedraw(bool fRedraw)override;
		void SetResizable(bool fResizable)override;
		void SetScrollRatio(float flRatio, bool fLines)override;
		void SetSelection(SpanCHexSpan spnSel, bool fHighlight = false)override;
		void SetUnprintableChar(wchar_t wch)override;
		void SetVirtualColors(IHexVirtColors* pHexVirtColors)override;
		void SetVirtualData(IHexVirtData* pHexVirtData)override;
		void SetWindowPos(HWND hWndAfter, int iX, int iY, int iWidth, int iHeight, UINT uFlags)override;
		void ShowInfoBar(bool fShow, HEXINFOBAR hib = { })override;
	private:
		struct KEYBIND; struct UNDO; struct MENUITEM; enum class EClipboard : std::uint8_t;
		void AddHexSpaces(std::wstring& wstr, std::uint32_t u32Chunk)const;
		void ApplyNewDataSize(std::uint64_t u64NewSize);
		[[nodiscard]] auto BuildDataToDraw(std::uint64_t u64StartLine, int iLines) -> std::tuple<std::wstring_view, std::wstring_view>;
		void BuildTextMultiByte(int iCodepage, SpanCByte spnData, SpanWchar spnTextOut)const;
		void BuildTextStateful(int iCodepage, SpanCByte spnData, SpanWchar spnTextOut)const;
		void BuildTextUTF16(SpanCByte spnData, SpanWchar spnTextOut)const;
		auto CalcCapacityForWidth(int iClientWidth)const -> std::uint32_t;
		auto CalcHexAreaPosX(std::uint64_t u64Offset)const -> int;  //X position for the offset in the hex-area.
		auto CalcTextAreaPosX(std::uint64_t u64Offset)const -> int; //X position for the offset in the text-area.
		void CaretMoveDown();  //Set caret one line down.
		void CaretMoveLeft();  //Set caret one chunk left.
		void CaretMoveRight(); //Set caret one chunk right.
		void CaretMoveUp();    //Set caret one line up.
		void CaretToDataBeg(); //Set caret to a data beginning.
		void CaretToDataEnd(); //Set caret to a data end.
		void CaretToLineBeg(); //Set caret to a current line beginning.
		void CaretToLineEnd(); //Set caret to a current line end.
		void CaretToPageBeg(); //Set caret to a current page beginning.
		void CaretToPageEnd(); //Set caret to a current page end.
		void ChooseFontDlg();  //The "ChooseFont" dialog.
		void ClipboardCopy(EClipboard eType);
		[[nodiscard]] auto ClipboardCopyBase64()const -> std::wstring;
		[[nodiscard]] auto ClipboardCopyCArr()const -> std::wstring;
		[[nodiscard]] auto ClipboardCopyGrepHex()const -> std::wstring;
		[[nodiscard]] auto ClipboardCopyHex()const -> std::wstring;
		[[nodiscard]] auto ClipboardCopyHexFmt()const -> std::wstring;
		[[nodiscard]] auto ClipboardCopyHexLE()const -> std::wstring;
		[[nodiscard]] auto ClipboardCopyOffset()const -> std::wstring;
		[[nodiscard]] auto ClipboardCopyPrintScreen() -> std::wstring;
		[[nodiscard]] auto ClipboardCopyTextCP()const -> std::wstring;
		void ClipboardPaste(EClipboard eType);
		[[nodiscard]] auto CreateCapacityString()const -> std::wstring;
		void CreateMenu();
		void CreatePens();
		[[nodiscard]] auto CreateTextAreaString()const -> std::wstring;
		void DeleteGDIObjects();
		bool DeleteDataImpl(HEXSPAN hs, bool fRecordUndo);
		bool DeleteSelection();
		void DrawWindow(HDC hDC)const;
		void DrawInfoBar(HDC hDC)const;
		void DrawOffsets(HDC hDC, std::uint64_t u64StartLine, int iLines)const;
		void DrawHexText(HDC hDC, std::uint64_t u64StartLine, int iLines, std::wstring_view wsvHex, std::wstring_view wsvText)const;
		void DrawTemplates(HDC hDC, std::uint64_t u64StartLine, int iLines, std::wstring_view wsvHex, std::wstring_view wsvText)const;
		void DrawBookmarks(HDC hDC, std::uint64_t u64StartLine, int iLines, std::wstring_view wsvHex, std::wstring_view wsvText)const;
		void DrawSelection(HDC hDC, std::uint64_t u64StartLine, int iLines, std::wstring_view wsvHex, std::wstring_view wsvText)const;
		void DrawSelHighlight(HDC hDC, std::uint64_t u64StartLine, int iLines, std::wstring_view wsvHex, std::wstring_view wsvText)const;
		void DrawCaret(HDC hDC, std::uint64_t u64StartLine, int iLines, std::wstring_view wsvHex, std::wstring_view wsvText)const;
		void DrawDataInterp(HDC hDC, std::uint64_t u64StartLine, int iLines, std::wstring_view wsvHex, std::wstring_view wsvText)const;
		void DrawPageLines(HDC hDC, std::uint64_t u64StartLine, int iLines)const;
		void FillWithZeros(); //Fill selection with zeros.
		[[nodiscard]] auto FontPointsFromScaledPixels(long iSizePixels)const -> float;  //Get font size in points from size in scaled pixels.
		[[nodiscard]] auto FontScaledPixelsFromPoints(float flSizePoints)const -> long; //Get font size in scaled pixels from size in points.
		void FontSizeIncDec(bool fInc = true); //Increase or decrease font size by minimum amount.
		[[nodiscard]] auto GetBottomLine()const -> std::uint64_t; //Returns current bottom line number in view.
		[[nodiscard]] auto GetCapacityImpl()const -> std::uint32_t;
		[[nodiscard]] auto GetCaretPosImpl()const -> std::uint64_t;
		[[nodiscard]] auto GetCharsWidthArray()const -> const int*;
		[[nodiscard]] auto GetCharWidthExtras()const -> int;  //Width of the one char with extra space, in px.
		[[nodiscard]] auto GetCharWidthNative()const -> int;  //Width of the one char, in px.
		[[nodiscard]] auto GetCommandFromKey(UINT uKey, bool fCtrl, bool fShift, bool fAlt)const -> std::optional<EHexCmd>; //Get command from keybinding.
		[[nodiscard]] auto GetCommandFromMenu(WORD wMenuID)const -> std::optional<EHexCmd>; //Get command from menuID.
		[[nodiscard]] auto GetDataSizeImpl()const -> std::uint64_t;
		[[nodiscard]] auto GetDigitsOffset()const -> std::uint32_t;
		[[nodiscard]] auto GetDPIScale()const -> float;
		[[nodiscard]] long GetFontSizeInPixels(bool fMain)const;
		[[nodiscard]] auto GetHexChars()const -> const wchar_t*;
		[[nodiscard]] auto GetPagePosImpl()const -> std::uint64_t;
		[[nodiscard]] auto GetPageSizeImpl()const -> std::uint32_t;
		[[nodiscard]] auto GetPagesCountImpl()const -> std::uint64_t;
		[[nodiscard]] auto GetRectTextClipArea()const -> GDIUT::CRect; //Returns clip rect of the text area.
		[[nodiscard]] auto GetRectTextCaption()const -> GDIUT::CRect;  //Returns rect of the text caption area.
		[[nodiscard]] auto GetSelectedLines()const -> std::uint64_t;   //Get amount of selected lines.
		[[nodiscard]] auto GetScrollPageSize()const -> std::uint64_t;  //Get the "Page" size of the scroll.
		[[nodiscard]] auto GetTopLine()const -> std::uint64_t;         //Returns current top line number in view.
		[[nodiscard]] auto HitTest(POINT pt)const -> std::optional<HEXHITTEST>; //Is any hex chunk withing given point?
		[[nodiscard]] auto HitTestOrEnd(POINT pt, bool fAllowAppend, bool fClampTop)const -> std::optional<HEXHITTEST>;
		bool InsertDataImpl(std::uint64_t u64Offset, SpanCByte spnData, bool fRecordUndo);
		[[nodiscard]] bool IsAutoFitCapacityImpl()const;
		[[nodiscard]] bool IsCurTextArea()const; //Whether last focus was set at Text or Hex chunks area.
		[[nodiscard]] bool IsDataSetImpl()const; //Internal implementation of the interface IsDataSet method.
		[[nodiscard]] bool IsDrawable()const;    //Should WM_PAINT be handled atm or not.
		[[nodiscard]] bool IsInsertModeImpl()const;
		[[nodiscard]] bool IsMutableImpl()const;
		[[nodiscard]] bool IsOffsetAsHexImpl()const;
		[[nodiscard]] bool IsPageVisible()const;
		[[nodiscard]] bool IsResizableImpl()const;
		[[nodiscard]] bool IsScrollCursor()const;
		[[nodiscard]] bool IsVirtualImpl()const;
		void MakeUndo(SpanCHexSpan spnHexSpan);
		void MakeUndoDelete(HEXSPAN hs);
		void MakeUndoInsert(std::uint64_t u64Offset, std::uint64_t u64Size);
		void ModifyBlockAndRemainders(const HEXMODIFY& hm, const auto& FuncBlockWorker, SpanCByte spnBlockOper,
			const auto& FuncRemWorker, std::uint64_t u64Stride)const;
		bool ModifyDataChunked(HEXSPAN hs, const auto& FuncModify, std::uint64_t u64Stride)const;
		void ModifyDataOnce(const HEXMODIFY& hm);
		void ModifyDataOperation(const HEXMODIFY& hm);
		void ModifyDataRand(const HEXMODIFY& hm);
		void ModifyDataRepeat(const HEXMODIFY& hm);
		bool ModifyWorker(const HEXMODIFY& hm, const auto& FuncWorker, SpanCByte spnOper)const; //Main "Modify" method with different workers.
		void NotifyVirtualSetData(SpanCByte spnData, const HEXSPAN& hs)const; //Call OnHexSetData if in virtual mode.
		[[nodiscard]] auto OffsetToWstr(std::uint64_t u64Offset)const -> std::wstring; //Format offset as std::wstring.
		void OnCaretPosChange(std::uint64_t u64Offset); //On changing caret position.
		void OnModifyData();                    //When data has been modified.
		template<typename T> requires std::is_class_v<T>
		void ParentNotify(const T& tData)const; //Notify parent with a struct/class object.
		void ParentNotify(UINT uCode)const;     //Same as above, but only for notification codes.
		void Print(); //Printing routine.
		bool ReadDataChunked(HEXSPAN hs, SpanByte spnDst)const;
		[[nodiscard]] auto ReadSelectedBytes()const -> std::vector<std::uint8_t>;
		void RecalcAll(bool fPrinter = false, HDC hDCPrinter = nullptr, LPCRECT pRCPrinter = nullptr); //Recalculates all sizes for window/printer DC.
		void RecalcClientArea(int iWidth, int iHeight);
		void RecalcLayout();
		void RecalcOffsetDigits();
		void Redo();
		void RedrawImpl();  //Internal implementation of the interface Redraw method.
		void ReplaceUnprintable(SpanWchar spnWstr, bool fASCII, bool fCRLF)const; //Substitute all unprintable wchar symbols with specified wchar.
		void ScrollOffsetH(std::uint64_t u64Offset); //Scroll horizontally to given offset.
		void SelAll();      //Select all.
		void SelAddDown();  //Down Key pressed with the Shift.
		void SelAddLeft();  //Left Key pressed with the Shift.
		void SelAddRight(); //Right Key pressed with the Shift.
		void SelAddUp();    //Up Key pressed with the Shift.
		void SetCapacityImpl(std::uint32_t dwCapacity, bool fRedraw = true, bool fNotify = true);
		void SetCaretPosImpl(std::uint64_t u64Offset, bool fHighLow = true, bool fRedraw = true);
		void SetCodepageImpl(int iCodepage, bool fRedraw = true, bool fNotify = true);
		bool SetConfigImpl(std::wstring_view wsvPath);
		void SetDateInfoImpl(std::uint32_t u32Format, wchar_t wchSepar);
		void SetFontImpl(const LOGFONTW& lf, bool fMain, bool fRedraw = true, bool fNotify = true);
		void SetFontSizeInPoints(float flSizePoints, bool fMain); //Set font size in points.
		void SetGroupSizeImpl(std::uint32_t u32Size, bool fRedraw = true, bool fNotify = true);
		void SetSelectionImpl(SpanCHexSpan spnSel, bool fRedraw = true, bool fHighlight = false);
		void SetScrollCursor(bool fSet);
		void SetUnprintableCharImpl(wchar_t wch, bool fRedraw = true);
		void SnapshotDataForUndo(SpanCHexSpan spnHexSpan); //Takes currently modifiable data snapshot.
		void TTTrackShow(bool fShow, bool fTimer, const wchar_t* pwszText = nullptr);
		void Undo();
		void UpdateDPIScale(); //Set new DPI scale factor according to current DPI.
		auto WMChar(const MSG& msg) -> LRESULT;
		auto WMCommand(const MSG& msg) -> LRESULT;
		auto WMContextMenu(const MSG& msg) -> LRESULT;
		auto WMDestroy() -> LRESULT;
		auto WMDPIChangedAfterParent() -> LRESULT;
		auto WMEraseBkgnd(const MSG& msg) -> LRESULT;
		auto WMGetDlgCode(const MSG& msg) -> LRESULT;
		auto WMHelp(const MSG& msg) -> LRESULT;
		auto WMHScroll(const MSG& msg) -> LRESULT;
		auto WMInitMenuPopup(const MSG& msg) -> LRESULT;
		auto WMKeyDown(const MSG& msg) -> LRESULT;
		auto WMKeyUp(const MSG& msg) -> LRESULT;
		auto WMLButtonDblClk(const MSG& msg) -> LRESULT;
		auto WMLButtonDown(const MSG& msg) -> LRESULT;
		auto WMLButtonUp() -> LRESULT;
		auto WMMButtonDown(const MSG& msg) -> LRESULT;
		auto WMMouseMove(const MSG& msg) -> LRESULT;
		auto WMMouseWheel(const MSG& msg) -> LRESULT;
		auto WMNCActivate(const MSG& msg) -> LRESULT;
		auto WMNCCalcSize(const MSG& msg) -> LRESULT;
		auto WMNCPaint(const MSG& msg) -> LRESULT;
		auto WMPaint() -> LRESULT;
		auto WMRButtonDown(const MSG& msg) -> LRESULT;
		auto WMSetCursor(const MSG& msg) -> LRESULT;
		auto WMSetFocus(const MSG& msg) -> LRESULT;
		auto WMSize(const MSG& msg) -> LRESULT;
		auto WMTimer(const MSG& msg) -> LRESULT;
		auto WMVScroll(const MSG& msg) -> LRESULT;
		bool WriteDataChunked(HEXSPAN hs, SpanCByte spnSrc)const;
		[[nodiscard]] static bool IsOperationSafe(const HEXMODIFY& hm);
		[[nodiscard]] static auto OperDataTypeToSize(EHexDataType eDataType) -> std::uint32_t;
		static void ModifyOperScalar(std::byte* pData, const HEXMODIFY& hm, SpanCByte); //Modify operation scalar.
		static auto CALLBACK SubclassProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam,
			UINT_PTR uIDSubclass, DWORD_PTR dwRefData)->LRESULT;
	private:
		using AlignedDeleter = decltype([](std::byte* pData)noexcept { ::_aligned_free(pData); });
		static constexpr auto s_pwszClassName { L"HexCtrl_MainWnd" }; //HexCtrl unique Window Class name.
		static constexpr auto s_uIDTTooltip { 0x01UL };               //Timer ID for the tooltip.
		static constexpr auto s_uIDTScrollCursor { 0x02UL };          //Timer ID for the scroll cursor.
		static constexpr auto s_iFirstHorzLinePx { 0 };               //First horizontal line indent.
		static constexpr auto s_iFirstVertLinePx { 0 };               //First vertical line indent.
		static constexpr auto s_u32VKMouseWheelUp { 0x0100UL };       //Artificial Virtual Key for a Mouse-Wheel Up event.
		static constexpr auto s_u32VKMouseWheelDown { 0x0101UL };     //Artificial Virtual Key for a Mouse-Wheel Down event.
		static constexpr auto s_u32VKMiddleButtonDown { 0x0102UL };   //Artificial Virtual Key for a Middle Button Down event.
		static constexpr auto s_u32CacheSizeMin { 0x10000U };         //64KB minimum cache size.
		CHexDlgBkmMgr m_DlgBkmMgr;            //"Bookmark manager" dialog.
		CHexDlgCodepage m_DlgCodepage;        //"Codepage" dialog.
		CHexDlgDataInterp m_DlgDataInterp;    //"Data interpreter" dialog.
		CHexDlgGoTo m_DlgGoTo;                //"GoTo..." dialog.
		CHexDlgModify m_DlgModify;            //"Modify..." dialog.
		CHexDlgSearch m_DlgSearch;            //"Search..." dialog.
		CHexDlgTemplMgr m_DlgTemplMgr;        //"Template manager..." dialog.
		CHexSelection m_Selection;            //Selection class.
		CHexScroll m_ScrollV;                 //Vertical scroll bar.
		CHexScroll m_ScrollH;                 //Horizontal scroll bar.
		HEXCOLORS m_stColors;                 //All HexCtrl colors.
		HEXDATA m_stData;                     //Main data struct.
		HINSTANCE m_hInstRes { };             //Hinstance of the HexCtrl resources.
		GDIUT::CBackBufferDC m_BackBufferDC;
		GDIUT::CWnd m_Wnd;                    //Main window.
		GDIUT::CWnd m_WndTT;                  //Tooltip window.
		GDIUT::CMenu m_MenuMain;              //Main popup menu.
		GDIUT::CPoint m_ptScrollCursorClick;  //Scroll cursor click coordinates.
		std::wstring m_wstrPageName;          //Name of the sector/page.
		std::vector<std::vector<UNDO>> m_vecUndo; //Undo data.
		std::vector<std::vector<UNDO>> m_vecRedo; //Redo data.
		std::vector<KEYBIND> m_vecKeyBind;    //Vector of key bindings.
		std::vector<int> m_vecCharsWidth;     //Vector of chars widths.
		std::unordered_map<EHexMenuItem, MENUITEM> m_umapMenuItems; //m_MenuMain items.
		std::unique_ptr<std::byte[], AlignedDeleter> m_uptrDrawBuff; //Buffer for hex/text data to draw from.
		std::uint32_t m_u32SizeDrawBuff { 0 };//Capacity in bytes of m_uptrDrawBuff.
		HFONT m_hFntMain { };                 //Main Hex chunks font.
		HFONT m_hFntInfoBar { };              //Font for bottom Info bar.
		HPEN m_hPenLinesMain { };             //Pen for main lines.
		HPEN m_hPenLinesTempl { };            //Pen for templates' fields (vertical lines).
		const wchar_t* m_pwszTTText { };      //Current tooltip text.
		std::chrono::steady_clock::time_point m_tmTT; //Start time of the tooltip.
		std::uint64_t m_u64CaretPos { };      //Current caret position.
		std::uint64_t m_u64CursorNow { };     //The cursor's current clicked pos.
		std::uint64_t m_u64CursorPrev { };    //The cursor's previously clicked pos, used in selection resolutions.
		SIZE m_sizeFontMain { 1, 1 };         //Main font letter's size (width, height).
		SIZE m_sizeFontInfo { 1, 1 };         //Info window font letter's size (width, height).
		POINT m_stMenuClickedPt { };          //RMouse coords when clicked.
		std::uint32_t m_u32Capacity { };      //How many bytes are displayed in one row.
		std::uint32_t m_u32GroupSize { 1 };   //Current data grouping size.
		std::uint32_t m_u32CapacityBlockSize { }; //Size of the block before a space delimiter.
		std::uint32_t m_u32DigitsOffsetDec { 10UL }; //Amount of digits for "Offset" in Decimal mode, 10 is max for 32bit number.
		std::uint32_t m_u32DigitsOffsetHex { 8UL }; //Amount of digits for "Offset" in Hex mode, 8 is max for 32bit number.
		std::uint32_t m_u32PageSize { };      //Size of a page to print additional lines between.
		std::uint32_t m_u32DateFormat { };    //Current date format. See https://docs.microsoft.com/en-gb/windows/win32/intl/locale-idate
		std::uint32_t m_u32CharsExtraSpace { }; //Extra space between chars.
		std::uint32_t m_u32MaxChars { };      //Current codepage max-chars.
		int m_iSizeHexBytePx { };             //Size in px of two hex letters representing one byte.
		int m_iIndentTextXPx { };             //Indent in px of the text beginning.
		int m_iIndentFirstHexChunkXPx { };    //First hex chunk indent in px.
		int m_iIndentCapTextYPx { };          //Caption text (0 1 2... D E F...) vertical offset.
		int m_iDistanceGroupedHexChunkPx { }; //Distance between beginning of the two hex grouped chunks, in px.
		int m_iDistanceBetweenCharsPx { };    //Distance between beginning of the two text chars in px.
		int m_iSpaceBetweenBlocksPx { };      //Additional space between hex chunks after half of capacity, in px.
		int m_iWidthClientAreaPx { };         //Width of the HexCtrl window client area.
		int m_iStartWorkAreaYPx { };          //Start Y of the area where all drawing occurs.
		int m_iEndWorkAreaPx { };             //End of the area where all drawing occurs.
		int m_iHeightClientAreaPx { };        //Height of the HexCtrl window client area.
		int m_iHeightTopRectPx { };           //Height of the header where offsets (0 1 2... D E F...) reside.
		int m_iHeightWorkAreaPx { };          //Height in px of the working area where all drawing occurs.
		int m_iHeightInfoBarPx { };           //Height of the bottom Info rect.
		int m_iHeightBottomOffAreaPx { };     //Height of the not visible rect from window's bottom to m_iThirdHorizLine.
		int m_iSecondHorzLinePx { };          //Second horizontal line indent.
		int m_iThirdHorzLinePx { };           //Third horizontal line indent.
		int m_iFourthHorzLinePx { };          //Fourth horizontal line indent.
		int m_iSecondVertLinePx { };          //Second vert line indent.
		int m_iThirdVertLinePx { };           //Third vert line indent.
		int m_iFourthVertLinePx { };          //Fourth vert line indent.
		int m_iCodePage { -1 };               //Current code-page for Text area. -1 for default.
		float m_flScrollRatio { };            //Ratio for how much to scroll with mouse-wheel.
		float m_flDPIScale { 1.F };           //DPI scale factor for window.
		wchar_t m_wchUnprintable { };         //Replacement char for unprintable characters.
		wchar_t m_wchDateSepar { };           //Date separator.
		HEXINFOBAR m_hib;                     //InfoBar data to show.
		bool m_fCreated { false };            //Is control created or not.
		bool m_fCustom { false };             //For custom control in a dialog.
		bool m_fDataSet { false };            //Is data set or not.
		bool m_fInfoBar { true };             //Show bottom Info window or not.
		bool m_fCaretHigh { true };           //Caret's High or Low bits position (first or last digit in hex chunk).
		bool m_fCursorTextArea { false };     //Whether last focus was set at ASCII or Hex chunks area.
		bool m_fLMousePressed { false };      //Is left mouse button pressed.
		bool m_fClickWithAlt { false };       //Mouse click was with Alt pressed.
		bool m_fClickBelowEnd { false };      //Mouse click at empty space before the data end.
		bool m_fOffsetHex { false };          //Print offset numbers as Hex or as Decimals.
		bool m_fRedraw { true };              //Should WM_PAINT be handled or not.
		bool m_fScrollLines { false };        //Page scroll in "Screen * m_flScrollRatio" or in lines.
		bool m_fHexCharsUpper { true };       //Hex chars printed in UPPER or lower case.
		bool m_fScrollCursor { false };       //Is scroll cursor active atm?
		bool m_fAutoFitCapacity { false };    //Auto fit capacity to current view width.
		bool m_fInsertMode { false };         //Insert (true) vs Overwrite (false) mode.
	};
}

export HEXCTRLAPI HEXCTRL::IHexCtrlPtr HEXCTRL::CreateHexCtrl() {
	return IHexCtrlPtr { new HEXCTRL::INTERNAL::CHexCtrl() };
}

struct CHexCtrl::KEYBIND { //Key bindings.
	EHexCmd eCmd { };
	WORD    wMenuID { };
	UINT    uKey { };
	bool    fCtrl { };
	bool    fShift { };
	bool    fAlt { };
};

struct CHexCtrl::UNDO {
	enum class EType : std::uint8_t { UNDO_OVERWRITE, UNDO_INSERT, UNDO_DELETE };
	EType                  eType { EType::UNDO_OVERWRITE };
	std::uint64_t          u64Offset { }; //Start byte offset.
	std::uint64_t          u64Size { };   //Byte count (used for INSERT undo, where vecData is empty).
	std::vector<std::byte> vecData;       //Original bytes (used for OVERWRITE and DELETE undo).
};

struct CHexCtrl::MENUITEM {
	HMENU hMenuSub { }; //If it's not null, then it's popup menu (submenu) of the m_MenuMain.
	UINT  uMenuID { };  //If hMenuSub is null, then it's menu ID within the m_MenuMain.
};

enum class CHexCtrl::EClipboard : std::uint8_t {
	COPY_HEX, COPY_HEXLE, COPY_HEXFMT, COPY_BASE64, COPY_CARR,
	COPY_GREPHEX, COPY_PRNTSCRN, COPY_OFFSET, COPY_TEXT_CP,
	PASTE_HEX, PASTE_TEXT_UTF16, PASTE_TEXT_CP
};

CHexCtrl::CHexCtrl() {
	//CS_GLOBALCLASS flag creates window class which is global to a whole app.
	//This window class can be accessed from the app itself and from any dll this app uses.
	//If HexCtrl is used as a regular dll, its window class will be registered with
	//the hInstance of the dll and hence will be unavailable from the main app.
	//It's mostly vital for the Custom controls within dialogs, which must have access to custom
	//classes names during dialog creation.
	if (WNDCLASSEXW wc { }; ::GetClassInfoExW(nullptr, s_pwszClassName, &wc) == FALSE) {
		wc.cbSize = sizeof(WNDCLASSEXW);
		wc.style = CS_GLOBALCLASS | CS_DBLCLKS | CS_HREDRAW | CS_VREDRAW;
		wc.lpfnWndProc = GDIUT::WndProc<CHexCtrl>;
		wc.hCursor = static_cast<HCURSOR>(::LoadImageW(nullptr, IDC_ARROW, IMAGE_CURSOR, 0, 0, LR_DEFAULTSIZE | LR_SHARED));
		wc.lpszClassName = s_pwszClassName;
		if (::RegisterClassExW(&wc) == 0) {
			ut::DBG_REPORT(L"RegisterClassExW failed.");
			return;
		}
	}
}

CHexCtrl::~CHexCtrl() {
	DeleteGDIObjects();
	//The UnregisterClassW() call is unneded here, Windows automatically 
	//unregisters application classes on module/process unload.
}

void CHexCtrl::ClearData() {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return; }

	m_stData = { };
	m_fDataSet = false;
	m_fLMousePressed = false;
	m_fClickBelowEnd = false;
	m_fInsertMode = false;
	m_u64CursorPrev = 0;
	m_u64CaretPos = 0;
	m_u64CursorNow = 0;
	m_uptrDrawBuff.reset();
	m_u32SizeDrawBuff = 0;
	m_vecUndo.clear();
	m_vecRedo.clear();
	m_ScrollV.SetScrollPos(0);
	m_ScrollH.SetScrollPos(0);
	m_ScrollV.SetScrollSizes(0, 0, 0);
	m_DlgBkmMgr.RemoveAll();
	m_DlgDataInterp.ClearData();
	m_DlgSearch.ClearData();
	m_Selection.ClearAll();
	RedrawImpl();
}

bool CHexCtrl::Create(const HEXCREATE& hc) {
	if (IsCreated()) { ut::DBG_REPORT(L"Already created."); return false; }

	if (hc.fCustom) {
		m_Wnd = ::GetDlgItem(hc.hWndParent, hc.uID);
		if (m_Wnd.IsNull()) {
			ut::DBG_REPORT(L"GetDlgItem failed.");
			return false;
		}

		if (::SetWindowSubclass(m_Wnd, SubclassProc, reinterpret_cast<UINT_PTR>(this), 0) == FALSE) {
			ut::DBG_REPORT(L"SubclassDlgItem failed, check HEXCREATE parameters.");
			return false;
		}

		m_fCustom = true;
	}
	else {
		const GDIUT::CRect rc = hc.rect;
		if (m_Wnd = ::CreateWindowExW(hc.dwExStyle, s_pwszClassName, L"HexCtrl", hc.dwStyle, rc.left, rc.top, rc.Width(),
			rc.Height(), hc.hWndParent, reinterpret_cast<HMENU>(static_cast<UINT_PTR>(hc.uID)), nullptr, this); m_Wnd.IsNull()) {
			ut::DBG_REPORT(L"CreateWindowExW failed, check HEXCREATE parameters.");
			return false;
		}
	}

	if (hc.pColors != nullptr) {
		m_stColors = *hc.pColors;
	}

	m_hInstRes = hc.hInstRes != nullptr ? hc.hInstRes : ut::GetCurrModuleHinst();
	m_u32Capacity = std::clamp(hc.dwCapacity, 1U, 100U);
	m_flScrollRatio = hc.flScrollRatio;
	m_fScrollLines = hc.fScrollLines;
	m_fInfoBar = hc.fInfoBar;
	m_fOffsetHex = hc.fOffsetHex;
	m_fAutoFitCapacity = hc.fAutoFitCapacity;

	//Actual scroll sizes are set in the RecalcAll.
	m_ScrollV.Create(m_Wnd, m_hInstRes, true, m_stColors.clrScrollBar, m_stColors.clrScrollThumb, m_stColors.clrScrollArrow);
	m_ScrollH.Create(m_Wnd, m_hInstRes, false, m_stColors.clrScrollBar, m_stColors.clrScrollThumb, m_stColors.clrScrollArrow, &m_ScrollV);

	//Tooltips.
	m_WndTT.Attach(::CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, nullptr, TTS_ALWAYSTIP | TTS_NOPREFIX,
		CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, m_Wnd, nullptr, nullptr, nullptr));
	m_WndTT.SendMsg(TTM_SETMAXTIPWIDTH, 0, 400); //To allow the use of a newline \n.
	const TTTOOLINFOW ti { .cbSize { sizeof(TTTOOLINFOW) }, .uFlags { TTF_TRACK } };
	m_WndTT.SendMsg(TTM_ADDTOOLW, 0, reinterpret_cast<LPARAM>(&ti));

	UpdateDPIScale();
	CreateMenu();
	CreatePens();

	//Default main font.
	const LOGFONTW lfMain { .lfHeight { -FontScaledPixelsFromPoints(11.F) }, .lfWeight { FW_NORMAL },
		.lfQuality { CLEARTYPE_QUALITY }, .lfPitchAndFamily { FIXED_PITCH }, .lfFaceName { L"Consolas" } };
	SetFontImpl(hc.pLogFont != nullptr ? *hc.pLogFont : lfMain, true, false, false);

	//Info area font, independent from the main font, its size is a bit smaller than the default main font.
	const LOGFONTW lfInfo { .lfHeight { -FontScaledPixelsFromPoints(11.F) + 1 }, .lfWeight { FW_NORMAL },
		.lfQuality { CLEARTYPE_QUALITY }, .lfPitchAndFamily { FIXED_PITCH }, .lfFaceName { L"Consolas" } };
	SetFontImpl(lfInfo, false, false, false);
	SetCodepageImpl(-1, false, false);
	SetConfigImpl(L"");
	SetDateInfoImpl(0xFFFFFFFFUL, L'/');
	SetGroupSizeImpl(std::clamp(hc.dwGroupSize, 1U, 64U), false, false);
	SetUnprintableCharImpl(L'.', false);

	//All dialogs are initialized after the main window, to set the parent handle correctly.
	m_DlgBkmMgr.Initialize(*this, m_hInstRes);
	m_DlgDataInterp.Initialize(*this, m_hInstRes);
	m_DlgCodepage.Initialize(*this, m_hInstRes);
	m_DlgGoTo.Initialize(*this, m_hInstRes);
	m_DlgSearch.Initialize(*this, m_hInstRes);
	m_DlgTemplMgr.Initialize(*this, m_hInstRes);
	m_DlgModify.Initialize(*this, m_hInstRes);

	RedrawImpl();

	return m_fCreated = true;
}

bool CHexCtrl::CreateDialogCtrl(UINT uCtrlID, HWND hWndParent) {
	if (IsCreated()) { ut::DBG_REPORT(L"Already created."); return false; }

	return Create({ .hWndParent { hWndParent }, .uID { uCtrlID }, .fCustom { true } });
}

void CHexCtrl::Delete() {
	//At this point the HexCtrl window should be destroyed anyway.
	//This call is just to make sure it is.
	DestroyWindow();

	delete this;
}

bool CHexCtrl::DeleteData(HEXSPAN hs) {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return false; }
	if (!IsResizableImpl()) { return false; }

	return DeleteDataImpl(hs, true);
}

void CHexCtrl::DestroyWindow() {
	if (m_Wnd.IsWindow()) {
		m_Wnd.DestroyWindow();
	}
}

void CHexCtrl::ExecuteCmd(EHexCmd eCmd) {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return; }
	if (!IsCmdAvail(eCmd)) return;

	using enum EHexCmd;
	switch (eCmd) {
	case CMD_SEARCH_DLG:
		ParentNotify(HEXCTRL_MSG_DLGSEARCH);
		m_DlgSearch.ShowWindow(SW_SHOW);
		break;
	case CMD_SEARCH_NEXT:
		m_DlgSearch.SearchNextPrev(true);
		m_Wnd.SetFocus();
		break;
	case CMD_SEARCH_PREV:
		m_DlgSearch.SearchNextPrev(false);
		m_Wnd.SetFocus();
		break;
	case CMD_NAV_GOTO_DLG:
		ParentNotify(HEXCTRL_MSG_DLGGOTO);
		m_DlgGoTo.ShowWindow(SW_SHOW);
		break;
	case CMD_NAV_REPFWD:
		m_DlgGoTo.Repeat();
		break;
	case CMD_NAV_REPBKW:
		m_DlgGoTo.Repeat(false);
		break;
	case CMD_NAV_DATABEG:
		CaretToDataBeg();
		break;
	case CMD_NAV_DATAEND:
		CaretToDataEnd();
		break;
	case CMD_NAV_PAGEBEG:
		CaretToPageBeg();
		break;
	case CMD_NAV_PAGEEND:
		CaretToPageEnd();
		break;
	case CMD_NAV_LINEBEG:
		CaretToLineBeg();
		break;
	case CMD_NAV_LINEEND:
		CaretToLineEnd();
		break;
	case CMD_GROUPDATA_BYTE:
		SetGroupSize(1);
		break;
	case CMD_GROUPDATA_WORD:
		SetGroupSize(2);
		break;
	case CMD_GROUPDATA_DWORD:
		SetGroupSize(4);
		break;
	case CMD_GROUPDATA_QWORD:
		SetGroupSize(8);
		break;
	case CMD_GROUPDATA_INC:
		SetGroupSize(GetGroupSize() + 1);
		break;
	case CMD_GROUPDATA_DEC:
		SetGroupSize(GetGroupSize() - 1);
		break;
	case CMD_BKM_ADD: {
		VecHexSpan vecSpan;
		if (HasSelection()) {
			const auto spnSel = GetSelection();
			vecSpan.assign(spnSel.begin(), spnSel.end());
		}
		else {
			vecSpan.assign({ { GetCaretPosImpl(), 1 } });
		}
		m_DlgBkmMgr.AddBkm(HEXBKM { .vecSpan { std::move(vecSpan) }, .stClr { .clrBk { GetColors().clrBkBkm },
			.clrText { GetColors().clrFontBkm } } });
		RedrawImpl();
		break;
	}
	case CMD_BKM_REMOVE:
		m_DlgBkmMgr.RemoveByOffset(GetCaretPosImpl());
		RedrawImpl();
		break;
	case CMD_BKM_NEXT:
		m_DlgBkmMgr.GoNext();
		break;
	case CMD_BKM_PREV:
		m_DlgBkmMgr.GoPrev();
		break;
	case CMD_BKM_REMOVEALL:
		m_DlgBkmMgr.RemoveAll();
		RedrawImpl();
		break;
	case CMD_BKM_DLG_MGR:
		ParentNotify(HEXCTRL_MSG_DLGBKMMGR);
		m_DlgBkmMgr.ShowWindow(SW_SHOW);
		break;
	case CMD_CLPBRD_COPY_HEX:
		ClipboardCopy(EClipboard::COPY_HEX);
		break;
	case CMD_CLPBRD_COPY_HEXLE:
		ClipboardCopy(EClipboard::COPY_HEXLE);
		break;
	case CMD_CLPBRD_COPY_HEXFMT:
		ClipboardCopy(EClipboard::COPY_HEXFMT);
		break;
	case CMD_CLPBRD_COPY_TEXTCP:
		ClipboardCopy(EClipboard::COPY_TEXT_CP);
		break;
	case CMD_CLPBRD_COPY_BASE64:
		ClipboardCopy(EClipboard::COPY_BASE64);
		break;
	case CMD_CLPBRD_COPY_CARR:
		ClipboardCopy(EClipboard::COPY_CARR);
		break;
	case CMD_CLPBRD_COPY_GREPHEX:
		ClipboardCopy(EClipboard::COPY_GREPHEX);
		break;
	case CMD_CLPBRD_COPY_PRNTSCRN:
		ClipboardCopy(EClipboard::COPY_PRNTSCRN);
		break;
	case CMD_CLPBRD_COPY_OFFSET:
		ClipboardCopy(EClipboard::COPY_OFFSET);
		break;
	case CMD_CLPBRD_PASTE_HEX:
		ClipboardPaste(EClipboard::PASTE_HEX);
		break;
	case CMD_CLPBRD_PASTE_TEXTUTF16:
		ClipboardPaste(EClipboard::PASTE_TEXT_UTF16);
		break;
	case CMD_CLPBRD_PASTE_TEXTCP:
		ClipboardPaste(EClipboard::PASTE_TEXT_CP);
		break;
	case CMD_MODIFY_OPERS_DLG:
		ParentNotify(HEXCTRL_MSG_DLGMODIFY);
		m_DlgModify.ShowWindow(SW_SHOW, 0);
		break;
	case CMD_MODIFY_FILLZEROS:
		FillWithZeros();
		break;
	case CMD_MODIFY_FILLDATA_DLG:
		ParentNotify(HEXCTRL_MSG_DLGMODIFY);
		m_DlgModify.ShowWindow(SW_SHOW, 1);
		break;
	case CMD_MODIFY_UNDO:
		Undo();
		break;
	case CMD_MODIFY_REDO:
		Redo();
		break;
	case CMD_SEL_MARKSTARTEND:
		m_Selection.SetMarkStartEnd(GetCaretPosImpl());
		RedrawImpl();
		break;
	case CMD_SEL_ALL:
		SelAll();
		break;
	case CMD_SEL_ADDLEFT:
		SelAddLeft();
		break;
	case CMD_SEL_ADDRIGHT:
		SelAddRight();
		break;
	case CMD_SEL_ADDUP:
		SelAddUp();
		break;
	case CMD_SEL_ADDDOWN:
		SelAddDown();
		break;
	case CMD_DATAINTERP_DLG:
		ParentNotify(HEXCTRL_MSG_DLGDATAINTERP);
		m_DlgDataInterp.ShowWindow(SW_SHOW);
		break;
	case CMD_CODEPAGE_DLG:
		ParentNotify(HEXCTRL_MSG_DLGCODEPAGE);
		m_DlgCodepage.ShowWindow(SW_SHOW);
		break;
	case CMD_APPEAR_FONT_DLG:
		ChooseFontDlg();
		break;
	case CMD_APPEAR_FONTINC:
		FontSizeIncDec(true);
		break;
	case CMD_APPEAR_FONTDEC:
		FontSizeIncDec(false);
		break;
	case CMD_APPEAR_CAPACINC:
		m_fAutoFitCapacity = false;
		SetCapacityImpl(GetCapacityImpl() + 1);
		break;
	case CMD_APPEAR_CAPACDEC:
		m_fAutoFitCapacity = false;
		SetCapacityImpl(GetCapacityImpl() - 1);
		break;
	case CMD_PRINT_DLG:
		Print();
		break;
	case CMD_ABOUT_DLG: {
		CHexDlgAbout dlgAbout(m_hInstRes);
		dlgAbout.DoModal(m_Wnd);
		break;
	}
	case CMD_CARET_LEFT:
		CaretMoveLeft();
		break;
	case CMD_CARET_RIGHT:
		CaretMoveRight();
		break;
	case CMD_CARET_UP:
		CaretMoveUp();
		break;
	case CMD_CARET_DOWN:
		CaretMoveDown();
		break;
	case CMD_CARET_INSERT:
		SetInsertMode(!IsInsertModeImpl());
		break;
	case CMD_CARET_DELETE:
		if (HasSelection()) {
			DeleteSelection();
		}
		else {
			DeleteDataImpl({ GetCaretPosImpl(), 1 }, true);
		}
		m_fCaretHigh = true;
		RedrawImpl();
		break;
	case CMD_CARET_BACKSPACE:
		if (HasSelection()) {
			DeleteSelection();
		}
		else if (const auto u64Caret = GetCaretPosImpl(); u64Caret > 0) {
			DeleteDataImpl({ u64Caret - 1, 1 }, true);
		}
		m_fCaretHigh = true;
		RedrawImpl();
		break;
	case CMD_SCROLL_CURSOR:
		SetScrollCursor(!IsScrollCursor());
		break;
	case CMD_SCROLL_PAGEUP:
		m_ScrollV.ScrollPageUp();
		break;
	case CMD_SCROLL_PAGEDOWN:
		m_ScrollV.ScrollPageDown();
		break;
	case CMD_TEMPL_APPLYCURR:
		m_DlgTemplMgr.ApplyCurr(GetCaretPosImpl());
		RedrawImpl();
		break;
	case CMD_TEMPL_DISAPPLY:
		m_DlgTemplMgr.DisapplyByOffset(GetCaretPosImpl());
		RedrawImpl();
		break;
	case CMD_TEMPL_DISAPPALL:
		m_DlgTemplMgr.DisapplyAll();
		RedrawImpl();
		break;
	case CMD_TEMPL_DLG_MGR:
		ParentNotify(HEXCTRL_MSG_DLGTEMPLMGR);
		m_DlgTemplMgr.ShowWindow(SW_SHOW);
		break;
	default:
		break;
	}
}

auto CHexCtrl::GetActualWidth()const->int {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return { }; }

	return m_iFourthVertLinePx + 1; //+1px is the Pen width the line was drawn with.
}

auto CHexCtrl::GetBaseAddress()const->std::uint64_t {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return { }; }

	return m_stData.u64BaseAddress;
}

auto CHexCtrl::GetBookmarks()->IHexBookmarks* {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return { }; }

	return &m_DlgBkmMgr;
}

auto CHexCtrl::GetCacheSize()const->std::uint32_t {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return { }; }
	if (!IsDataSetImpl()) { ut::DBG_REPORT_NO_DATA_SET(); return { }; }

	return m_stData.dwCacheSize;
}

auto CHexCtrl::GetCapacity()const->std::uint32_t {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return { }; }

	return GetCapacityImpl();
}

auto CHexCtrl::GetCaretPos()const->std::uint64_t {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return { }; }
	if (!IsDataSetImpl()) { ut::DBG_REPORT_NO_DATA_SET(); return { }; }

	return GetCaretPosImpl();
}

auto CHexCtrl::GetCharsExtraSpace()const->std::uint32_t {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return { }; }

	return m_u32CharsExtraSpace;
}

auto CHexCtrl::GetCodepage()const->int {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return { }; }

	return m_iCodePage;
}

auto CHexCtrl::GetColors()const->const HEXCOLORS& {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); }

	return m_stColors;
}

auto CHexCtrl::GetData(HEXSPAN hss)const->SpanByte {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return { }; }
	if (!IsDataSetImpl()) { ut::DBG_REPORT_NO_DATA_SET(); return { }; }
	assert(hss.ullSize > 0);

	if (!IsVirtualImpl()) {
		const auto u64DataSize = GetDataSizeImpl();
		if ((hss.ullOffset < u64DataSize) && (hss.ullSize <= u64DataSize - hss.ullOffset)) {
			return { m_stData.spnData.data() + hss.ullOffset, static_cast<std::size_t>(hss.ullSize) };
		}
	}
	else {
		assert(hss.ullSize <= GetCacheSize());
		return m_stData.pHexVirtData->OnHexGetData(m_Wnd, hss);
	}

	return { };
}

auto CHexCtrl::GetDataSize()const->std::uint64_t {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return { }; }

	return GetDataSizeImpl();
}

auto CHexCtrl::GetDateInfo()const->std::tuple<std::uint32_t, wchar_t> {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return { }; }

	return { m_u32DateFormat, m_wchDateSepar };
}

auto CHexCtrl::GetDlgItemHandle(EHexDlgItem eItem)const->HWND {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return { }; }

	using enum EHexDlgItem;
	switch (eItem) {
	case BKMMGR_CHK_HEX:
	case BKMMGR_CHK_TT:
		return m_DlgBkmMgr.GetDlgItemHandle(eItem);
	case DATAINTERP_CHK_HEX: case DATAINTERP_CHK_BE:
		return m_DlgDataInterp.GetDlgItemHandle(eItem);
	case FILLDATA_COMBO_DATA:
		return m_DlgModify.GetDlgItemHandle(eItem);
	case SEARCH_COMBO_FIND:	case SEARCH_COMBO_REPLACE: case SEARCH_EDIT_START:
	case SEARCH_EDIT_STEP: case SEARCH_EDIT_RNGBEG: case SEARCH_EDIT_RNGEND:
	case SEARCH_EDIT_LIMIT: case SEARCH_EDIT_WILDCARD:
		return m_DlgSearch.GetDlgItemHandle(eItem);
	case TEMPLMGR_CHK_MIN: case TEMPLMGR_CHK_TT: case TEMPLMGR_CHK_HGL:
	case TEMPLMGR_CHK_HEX: case TEMPLMGR_CHK_SWAP:
		return m_DlgTemplMgr.GetDlgItemHandle(eItem);
	default:
		ut::DBG_REPORT(L"Unsupported EHexDlgItem.");
		return { };
	};
}

auto CHexCtrl::GetFont(bool fMain)const->LOGFONTW {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return { }; }

	LOGFONTW lf;
	::GetObjectW(fMain ? m_hFntMain : m_hFntInfoBar, sizeof(lf), &lf);

	return lf;
}

auto CHexCtrl::GetGroupSize()const->std::uint32_t {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return { }; }

	return m_u32GroupSize;
}

auto CHexCtrl::GetHWND()const->HWND {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return { }; }

	return m_Wnd;
}

auto CHexCtrl::GetMenuHandle()const->HMENU {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return { }; }

	return m_MenuMain.GetSubMenu(0);
}

auto CHexCtrl::GetPagesCount()const->std::uint64_t {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return { }; }
	if (!IsDataSetImpl()) { ut::DBG_REPORT_NO_DATA_SET(); return { }; }

	return GetPagesCountImpl();
}

auto CHexCtrl::GetPagePos()const->std::uint64_t {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return { }; }
	if (!IsDataSetImpl()) { ut::DBG_REPORT_NO_DATA_SET(); return { }; }

	return GetPagePosImpl();
}

auto CHexCtrl::GetPageSize()const->std::uint32_t {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return { }; }

	return GetPageSizeImpl();
}

auto CHexCtrl::GetScrollRatio()const->std::tuple<float, bool> {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return { }; }

	return { m_flScrollRatio, m_fScrollLines };
}

auto CHexCtrl::GetSelection()const->SpanCHexSpan {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return { }; }
	if (!IsDataSetImpl()) { ut::DBG_REPORT_NO_DATA_SET(); return { }; }

	return m_Selection.GetSelection();
}

auto CHexCtrl::GetTemplates()->IHexTemplates* {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return { }; }

	return &m_DlgTemplMgr;
}

auto CHexCtrl::GetUnprintableChar()const->wchar_t {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return { }; }

	return m_wchUnprintable;
}

auto CHexCtrl::GetWndHandle(EHexWnd eWnd, bool fCreate)const->HWND {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return { }; }

	switch (eWnd) {
	case EHexWnd::WND_MAIN:
		return GetHWND();
	case EHexWnd::DLG_BKMMGR:
		if (!::IsWindow(m_DlgBkmMgr.GetHWND()) && fCreate) {
			m_DlgBkmMgr.CreateDlg();
		}
		return m_DlgBkmMgr.GetHWND();
	case EHexWnd::DLG_DATAINTERP:
		if (!::IsWindow(m_DlgDataInterp.GetHWND()) && fCreate) {
			m_DlgDataInterp.CreateDlg();
		}
		return m_DlgDataInterp.GetHWND();
	case EHexWnd::DLG_MODIFY:
		if (!::IsWindow(m_DlgModify.GetHWND()) && fCreate) {
			m_DlgModify.CreateDlg();
		}
		return m_DlgModify.GetHWND();
	case EHexWnd::DLG_SEARCH:
		if (!::IsWindow(m_DlgSearch.GetHWND()) && fCreate) {
			m_DlgSearch.CreateDlg();
		}
		return m_DlgSearch.GetHWND();
	case EHexWnd::DLG_CODEPAGE:
		if (!::IsWindow(m_DlgCodepage.GetHWND()) && fCreate) {
			m_DlgCodepage.CreateDlg();
		}
		return m_DlgCodepage.GetHWND();
	case EHexWnd::DLG_GOTO:
		if (!::IsWindow(m_DlgGoTo.GetHWND()) && fCreate) {
			m_DlgGoTo.CreateDlg();
		}
		return m_DlgGoTo.GetHWND();
	case EHexWnd::DLG_TEMPLMGR:
		if (!::IsWindow(m_DlgTemplMgr.GetHWND()) && fCreate) {
			m_DlgTemplMgr.CreateDlg();
		}
		return m_DlgTemplMgr.GetHWND();
	default:
		return { };
	}
}

void CHexCtrl::GoToOffset(std::uint64_t u64Offset, int iPosAt) {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return; }
	if (!IsDataSetImpl()) { ut::DBG_REPORT_NO_DATA_SET(); return; }

	const auto u64DataSize = GetDataSizeImpl();
	if (u64DataSize == 0) {
		if (u64Offset == 0) {
			m_ScrollV.SetScrollPos(0);
			m_ScrollH.SetScrollPos(0);
		}
		return;
	}

	const auto u64MaxOffset = (IsInsertModeImpl() && IsResizableImpl()) ? u64DataSize : (u64DataSize - 1);
	if (u64Offset > u64MaxOffset) { return; }

	const auto dwCapacity = GetCapacityImpl() > 0 ? GetCapacityImpl() : 0xFFFFFFFFUL; //To suppress warning C4724.
	const auto u64NewStartV = u64Offset / dwCapacity * m_sizeFontMain.cy;
	auto u64NewScrollV { 0ULL };

	switch (iPosAt) {
	case -1: //Position offset at the top line.
		u64NewScrollV = u64NewStartV;
		break;
	case 0: //Position offset in the vcenter.
		if (u64NewStartV > m_iHeightWorkAreaPx / 2) { //To prevent negative numbers.
			u64NewScrollV = u64NewStartV - m_iHeightWorkAreaPx / 2;
			u64NewScrollV -= u64NewScrollV % m_sizeFontMain.cy;
		}
		break;
	case 1: //Position offset at the bottom line.
		u64NewScrollV = u64NewStartV - (GetBottomLine() - GetTopLine()) * m_sizeFontMain.cy;
		break;
	default:
		break;
	}
	m_ScrollV.SetScrollPos(u64NewScrollV);

	if (m_ScrollH.IsVisible() && !IsCurTextArea()) {
		auto u64NewScrollH = (u64Offset % dwCapacity) * m_iSizeHexBytePx;
		u64NewScrollH += (u64NewScrollH / m_iDistanceGroupedHexChunkPx) * GetCharWidthExtras();
		m_ScrollH.SetScrollPos(u64NewScrollH);
	}
}

bool CHexCtrl::HasSelection()const {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return false; }

	return m_Selection.HasSelection();
}

auto CHexCtrl::HitTest(POINT pt, bool fScreen)const->std::optional<HEXHITTEST> {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return std::nullopt; }
	if (!IsDataSetImpl()) { ut::DBG_REPORT_NO_DATA_SET(); return std::nullopt; }

	if (fScreen) {
		m_Wnd.ScreenToClient(&pt);
	}

	return HitTest(pt);
}

bool CHexCtrl::InsertData(std::uint64_t u64Offset, SpanCByte spnData) {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return false; }
	if (!IsResizableImpl()) { return false; }

	return InsertDataImpl(u64Offset, spnData, true);
}

bool CHexCtrl::IsAutoFitCapacity()const {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return false; }

	return IsAutoFitCapacityImpl();
}

bool CHexCtrl::IsCmdAvail(EHexCmd eCmd)const {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return false; }

	const auto fDataSet = IsDataSetImpl();
	const auto fMutable = fDataSet ? IsMutableImpl() : false;
	const auto fSelection = fDataSet && HasSelection();
	bool fAvail;

	using enum EHexCmd;
	switch (eCmd) {
	case CMD_BKM_REMOVE:
		fAvail = fDataSet && m_DlgBkmMgr.HasBkmAtOffset(GetCaretPosImpl());
		break;
	case CMD_BKM_NEXT:
	case CMD_BKM_PREV:
	case CMD_BKM_REMOVEALL:
		fAvail = fDataSet && m_DlgBkmMgr.HasBookmarks();
		break;
	case CMD_CLPBRD_COPY_HEX:
	case CMD_CLPBRD_COPY_HEXLE:
	case CMD_CLPBRD_COPY_HEXFMT:
	case CMD_CLPBRD_COPY_TEXTCP:
	case CMD_CLPBRD_COPY_BASE64:
	case CMD_CLPBRD_COPY_CARR:
	case CMD_CLPBRD_COPY_GREPHEX:
		fAvail = fSelection;
		break;
	case CMD_CLPBRD_COPY_PRNTSCRN:
		fAvail = m_Selection.HasContiguousSel();
		break;
	case CMD_CLPBRD_PASTE_HEX:
	case CMD_CLPBRD_PASTE_TEXTUTF16:
	case CMD_CLPBRD_PASTE_TEXTCP:
		fAvail = fMutable && ::IsClipboardFormatAvailable(CF_UNICODETEXT);
		break;
	case CMD_MODIFY_OPERS_DLG:
	case CMD_MODIFY_FILLDATA_DLG:
		fAvail = fMutable;
		break;
	case CMD_MODIFY_FILLZEROS:
		fAvail = fMutable && fSelection;
		break;
	case CMD_MODIFY_UNDO:
		fAvail = !m_vecUndo.empty();
		break;
	case CMD_MODIFY_REDO:
		fAvail = !m_vecRedo.empty();
		break;
	case CMD_BKM_ADD:
	case CMD_BKM_DLG_MGR:
	case CMD_CARET_RIGHT:
	case CMD_CARET_LEFT:
	case CMD_CARET_DOWN:
	case CMD_CARET_UP:
	case CMD_CLPBRD_COPY_OFFSET:
	case CMD_NAV_GOTO_DLG:
	case CMD_NAV_DATABEG:
	case CMD_NAV_DATAEND:
	case CMD_NAV_LINEBEG:
	case CMD_NAV_LINEEND:
	case CMD_SEARCH_DLG:
	case CMD_SEL_MARKSTARTEND:
	case CMD_SEL_ALL:
		fAvail = fDataSet;
		break;
	case CMD_CARET_INSERT:
		fAvail = IsResizableImpl();
		break;
	case CMD_CARET_DELETE:
		fAvail = IsInsertModeImpl() && IsResizableImpl() && (fSelection || GetCaretPosImpl() < GetDataSizeImpl());
		break;
	case CMD_CARET_BACKSPACE:
		fAvail = IsInsertModeImpl() && IsResizableImpl() && (fSelection || GetCaretPosImpl() > 0);
		break;
	case CMD_SEARCH_NEXT:
	case CMD_SEARCH_PREV:
		fAvail = m_DlgSearch.IsSearchAvail();
		break;
	case CMD_NAV_PAGEBEG:
	case CMD_NAV_PAGEEND:
		fAvail = fDataSet && GetPagesCountImpl() > 0;
		break;
	case CMD_NAV_REPFWD:
	case CMD_NAV_REPBKW:
		fAvail = fDataSet && m_DlgGoTo.IsRepeatAvail();
		break;
	case CMD_TEMPL_APPLYCURR:
		fAvail = fDataSet && m_DlgTemplMgr.HasCurrent();
		break;
	case CMD_TEMPL_DISAPPLY:
		fAvail = fDataSet && m_DlgTemplMgr.HasApplied() && m_DlgTemplMgr.HitTest(GetCaretPosImpl()) != nullptr;
		break;
	case CMD_TEMPL_DISAPPALL:
		fAvail = fDataSet && m_DlgTemplMgr.HasApplied();
		break;
	default:
		fAvail = true;
	}

	return fAvail;
}

bool CHexCtrl::IsCreated()const {
	return m_fCreated;
}

bool CHexCtrl::IsDataSet()const {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return false; }

	return IsDataSetImpl();
}

bool CHexCtrl::IsHexCharsUpper()const {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return false; }

	return m_fHexCharsUpper;
}

bool CHexCtrl::IsInsertMode()const {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return false; }

	return IsInsertModeImpl();
}

bool CHexCtrl::IsInfoBarShown()const {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return false; }

	return m_fInfoBar;
}

bool CHexCtrl::IsMutable()const {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return false; }
	if (!IsDataSetImpl()) { ut::DBG_REPORT_NO_DATA_SET(); return false; }

	return IsMutableImpl();
}

bool CHexCtrl::IsOffsetAsHex()const {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return false; }

	return IsOffsetAsHexImpl();
}

auto CHexCtrl::IsOffsetVisible(std::uint64_t u64Offset)const->HEXVISION {
	//Returns HEXVISION with two std::int8_t for vertical and horizontal visibility respectively.
	//-1 - u64Offset is higher, or at the left, of the visible area
	// 1 - lower, or at the right
	// 0 - visible.
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return { .i8Vert { -1 }, .i8Horz { -1 } }; }
	if (!IsDataSetImpl()) { ut::DBG_REPORT_NO_DATA_SET(); return { .i8Vert { -1 }, .i8Horz { -1 } }; }

	const auto dwCapacity = GetCapacityImpl();
	const auto u64First = GetTopLine() * dwCapacity;
	const auto u64Last = (GetBottomLine() * dwCapacity) + dwCapacity;
	const auto rcClient = m_Wnd.GetClientRect();
	const auto iCx = CalcHexAreaPosX(u64Offset);
	const auto iMaxClientX = rcClient.Width() - m_iSizeHexBytePx;

	return { .i8Vert { static_cast<std::int8_t>(u64Offset < u64First ? -1 : (u64Offset >= u64Last ? 1 : 0)) },
		.i8Horz { static_cast<std::int8_t>(iCx < 0 ? -1 : (iCx >= iMaxClientX ? 1 : 0)) } };
}

bool CHexCtrl::IsResizable()const {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return false; }

	return IsResizableImpl();
}

bool CHexCtrl::IsVirtual()const {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return false; }
	if (!IsDataSetImpl()) { ut::DBG_REPORT_NO_DATA_SET(); return false; }

	return IsVirtualImpl();
}

auto CHexCtrl::MapFlatToVirtual(std::uint64_t u64OffsetFlat)const->std::optional<std::uint64_t> {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return std::nullopt; }
	if (!IsDataSetImpl()) { ut::DBG_REPORT_NO_DATA_SET(); return std::nullopt; }
	if (u64OffsetFlat >= m_stData.spnData.size()) { return std::nullopt; }

	if (IsVirtualImpl()) {
		return m_stData.pHexVirtData->OnHexMapFlatToVirtual(m_Wnd, u64OffsetFlat);
	}

	//Guard against uint64 overflow when base address + offset exceeds UINT64_MAX.
	if (u64OffsetFlat > (std::numeric_limits<std::uint64_t>::max)() - m_stData.u64BaseAddress) {
		return std::nullopt;
	}

	return m_stData.u64BaseAddress + u64OffsetFlat;
}

auto CHexCtrl::MapVirtualToFlat(std::uint64_t u64OffsetVirt)const->std::optional<std::uint64_t> {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return std::nullopt; }
	if (!IsDataSetImpl()) { ut::DBG_REPORT_NO_DATA_SET(); return std::nullopt; }

	if (!IsVirtualImpl()) {
		if (u64OffsetVirt < m_stData.u64BaseAddress) {
			return std::nullopt;
		}

		const auto u64Flat = u64OffsetVirt - m_stData.u64BaseAddress;
		return u64Flat < m_stData.spnData.size() ? std::optional<std::uint64_t> { u64Flat } : std::nullopt;
	}

	const auto optFlat = m_stData.pHexVirtData->OnHexMapVirtualToFlat(m_Wnd, u64OffsetVirt);
	if (optFlat && *optFlat >= m_stData.spnData.size()) {
		return std::nullopt;
	}

	return optFlat;
}

void CHexCtrl::ModifyData(const HEXMODIFY& hm) {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return; }
	if (!IsDataSetImpl() || !IsMutableImpl()) return;
	if (hm.vecSpan.empty()) { ut::DBG_REPORT(L"Data to modify is empty."); return; }

	const auto u64DataSize = GetDataSizeImpl();
	for (const auto& hs : hm.vecSpan) {
		if (hs.ullSize == 0 || hs.ullOffset >= u64DataSize || hs.ullSize > (u64DataSize - hs.ullOffset)) {
			ut::DBG_REPORT(L"Invalid or out-of-bounds span.");
			return;
		}
	}

	using enum EHexModifyMode;
	const ut::CSafeRedraw srguard(this);

	switch (hm.eModifyMode) {
	case MODIFY_ONCE:
		ModifyDataOnce(hm);
		break;
	case MODIFY_OPERATION:
		ModifyDataOperation(hm);
		break;
	case MODIFY_RAND_MT19937:
	case MODIFY_RAND_FAST:
		ModifyDataRand(hm);
		break;
	case MODIFY_REPEAT:
		ModifyDataRepeat(hm);
		break;
	default:
		return;
	}

	OnModifyData();
}

bool CHexCtrl::PreTranslateMsg(MSG* pMsg) {
	if (m_DlgBkmMgr.PreTranslateMsg(pMsg)) { return true; }
	if (m_DlgDataInterp.PreTranslateMsg(pMsg)) { return true; }
	if (m_DlgModify.PreTranslateMsg(pMsg)) { return true; }
	if (m_DlgSearch.PreTranslateMsg(pMsg)) { return true; }
	if (m_DlgCodepage.PreTranslateMsg(pMsg)) { return true; }
	if (m_DlgGoTo.PreTranslateMsg(pMsg)) { return true; }
	if (m_DlgTemplMgr.PreTranslateMsg(pMsg)) { return true; }

	return false;
}

auto CHexCtrl::ProcessMsg(const MSG& msg)->LRESULT {
	switch (msg.message) {
	case WM_CHAR: return WMChar(msg);
	case WM_COMMAND: return WMCommand(msg);
	case WM_CONTEXTMENU: return WMContextMenu(msg);
	case WM_DESTROY: return WMDestroy();
	case WM_DPICHANGED_AFTERPARENT: return WMDPIChangedAfterParent();
	case WM_ERASEBKGND: return WMEraseBkgnd(msg);
	case WM_GETDLGCODE: return WMGetDlgCode(msg);
	case WM_HELP: return WMHelp(msg);
	case WM_HSCROLL: return WMHScroll(msg);
	case WM_INITMENUPOPUP: return WMInitMenuPopup(msg);
	case WM_SYSKEYDOWN:
	case WM_KEYDOWN: return WMKeyDown(msg);
	case WM_KEYUP: return WMKeyUp(msg);
	case WM_LBUTTONDBLCLK: return WMLButtonDblClk(msg);
	case WM_LBUTTONDOWN: return WMLButtonDown(msg);
	case WM_CAPTURECHANGED:
	case WM_LBUTTONUP: return WMLButtonUp();
	case WM_MBUTTONDOWN: return WMMButtonDown(msg);
	case WM_MOUSEMOVE: return WMMouseMove(msg);
	case WM_MOUSEWHEEL: return WMMouseWheel(msg);
	case WM_NCACTIVATE: return WMNCActivate(msg);
	case WM_NCCALCSIZE: return WMNCCalcSize(msg);
	case WM_NCPAINT: return WMNCPaint(msg);
	case WM_PAINT: return WMPaint();
	case WM_RBUTTONDOWN: return WMRButtonDown(msg);
	case WM_SETCURSOR: return WMSetCursor(msg);
	case WM_SETFOCUS: return WMSetFocus(msg);
	case WM_SIZE: return WMSize(msg);
	case WM_TIMER: return WMTimer(msg);
	case WM_VSCROLL: return WMVScroll(msg);
	default: return GDIUT::DefWndProc(msg);
	}
}

void CHexCtrl::Redraw() {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return; }

	RedrawImpl();
}

void CHexCtrl::SetAutoFitCapacity(bool fAutoFit) {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return; }

	if (m_fAutoFitCapacity = fAutoFit; m_fAutoFitCapacity) {
		SetCapacityImpl(GetCapacityImpl());
	}
}

void CHexCtrl::SetBaseAddress(std::uint64_t u64BaseAddr) {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return; }

	m_stData.u64BaseAddress = u64BaseAddr;
	RecalcOffsetDigits();
	RecalcLayout();
	RedrawImpl();
}

void CHexCtrl::SetCacheSize(std::uint32_t u32Size) {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return; }

	m_stData.dwCacheSize = (std::max)(u32Size, s_u32CacheSizeMin);

	if (IsDataSetImpl() && IsVirtualImpl()) {
		RedrawImpl();
	}
}

void CHexCtrl::SetCapacity(std::uint32_t u32Capacity) {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return; }

	m_fAutoFitCapacity = false;
	SetCapacityImpl(u32Capacity);
}

void CHexCtrl::SetCaretPos(std::uint64_t u64Offset, bool fHighLow) {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return; }
	if (!IsDataSetImpl()) { ut::DBG_REPORT_NO_DATA_SET(); return; }

	const auto u64MaxOffset = (IsInsertModeImpl() && IsResizableImpl()) ? GetDataSizeImpl() : (GetDataSizeImpl() - 1);
	if (u64Offset > u64MaxOffset) { ut::DBG_REPORT(L"Offset is out of data range."); return; }

	SetCaretPosImpl(u64Offset, fHighLow, true);
}

void CHexCtrl::SetCharsExtraSpace(std::uint32_t u32Space) {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return; }

	m_u32CharsExtraSpace = (std::min)(u32Space, 10U);
	RecalcLayout();
	RedrawImpl();
}

void CHexCtrl::SetCodepage(int iCodepage) {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return; }

	SetCodepageImpl(iCodepage);
}

void CHexCtrl::SetColors(const HEXCOLORS& hc) {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return; }

	m_stColors = hc;
	CreatePens();
	m_ScrollV.SetColors(hc.clrScrollBar, hc.clrScrollThumb, hc.clrScrollArrow);
	m_ScrollH.SetColors(hc.clrScrollBar, hc.clrScrollThumb, hc.clrScrollArrow);
	RedrawImpl();
}

bool CHexCtrl::SetConfig(std::wstring_view wsvPath) {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return false; }

	return SetConfigImpl(wsvPath);
}

void CHexCtrl::SetData(const HEXDATA& hd) {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return; }

	const bool fResizableEmpty = hd.spnData.empty() && hd.pHexVirtData != nullptr && hd.fMutable && hd.fResizable;
	if (hd.spnData.empty() && !fResizableEmpty) {
		ut::DBG_REPORT(L"Data size can't be zero.");
		return;
	}

	ClearData();

	m_stData = hd;
	m_stData.dwCacheSize = (std::max)(hd.dwCacheSize, s_u32CacheSizeMin); //Minimum cache size for VirtualData mode.
	m_fDataSet = true;
	if (fResizableEmpty) {
		m_fInsertMode = true;
	}
	RecalcOffsetDigits();
	RecalcLayout();
	RedrawImpl();
	m_DlgDataInterp.UpdateData(); //Update data if DI dialog is opened.
}

void CHexCtrl::SetDateInfo(std::uint32_t u32Format, wchar_t wchSepar) {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return; }

	SetDateInfoImpl(u32Format, wchSepar);
}

void CHexCtrl::SetDlgProperties(EHexWnd eWnd, std::uint64_t u64Flags) {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return; }

	using enum EHexWnd;
	switch (eWnd) {
	case DLG_BKMMGR:
		m_DlgBkmMgr.SetDlgProperties(u64Flags);
		break;
	case DLG_DATAINTERP:
		m_DlgDataInterp.SetDlgProperties(u64Flags);
		break;
	case DLG_MODIFY:
		m_DlgModify.SetDlgProperties(u64Flags);
		break;
	case DLG_SEARCH:
		m_DlgSearch.SetDlgProperties(u64Flags);
		break;
	case DLG_CODEPAGE:
		m_DlgCodepage.SetDlgProperties(u64Flags);
		break;
	case DLG_GOTO:
		m_DlgGoTo.SetDlgProperties(u64Flags);
		break;
	case DLG_TEMPLMGR:
		m_DlgTemplMgr.SetDlgProperties(u64Flags);
		break;
	default:
		break;
	}
}

void CHexCtrl::SetFont(const LOGFONTW& lf, bool fMain) {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return; }

	SetFontImpl(lf, fMain);
}

void CHexCtrl::SetGroupSize(std::uint32_t u32Size) {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return; }

	SetGroupSizeImpl(u32Size);
}

void CHexCtrl::SetHexCharsUpper(bool fUpper) {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return; }

	m_fHexCharsUpper = fUpper;
	RedrawImpl();
}

void CHexCtrl::SetInsertMode(bool fInsert) {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return; }

	const bool fOldInsert = m_fInsertMode;
	if (!IsResizableImpl()) {
		m_fInsertMode = false;
	}
	else if (GetDataSizeImpl() == 0) {
		m_fInsertMode = true;
	}
	else {
		m_fInsertMode = fInsert;
	}

	if (IsDataSetImpl()) {
		const auto u64DataSize = GetDataSizeImpl();
		if (!m_fInsertMode && u64DataSize > 0 && m_u64CaretPos >= u64DataSize) {
			m_u64CaretPos = u64DataSize - 1;
			m_fCaretHigh = true;
		}
		if (fOldInsert != m_fInsertMode && (u64DataSize % GetCapacityImpl()) == 0) {
			RecalcAll();
		}
	}

	RedrawImpl();
}

void CHexCtrl::SetMenuItem(EHexMenuItem eItem, const MENUITEMINFOW& mii) {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return; }

	const auto it = m_umapMenuItems.find(eItem);
	if (it == m_umapMenuItems.end()) {
		return;
	}

	const auto& item = it->second;
	if (item.hMenuSub == nullptr) {
		m_MenuMain.SetItemInfo(item.uMenuID, mii, true);
	}
	else {
		//Returns parent HMENU and position within it, of the hMenuSubFind popup menu (submenu).
		const auto lmbSubMenuPos = [](HMENU hMenu, HMENU hMenuSubFind) {
			struct FINDITEM {
				HMENU hMenuSub { };
				int iPos { -1 };
			};
			const auto _lmbSubMenuPos = [](const auto& lmbSelf, HMENU hMenu, HMENU hMenuSubFind)->std::optional<FINDITEM> {
				const auto menu = GDIUT::CMenu(hMenu);
				for (auto i = 0; i < menu.GetItemsCount(); ++i) {
					if (const auto menuSub = menu.GetSubMenu(i); menuSub.IsMenu()) {
						if (menuSub == hMenuSubFind) {
							return FINDITEM { menu, i };
						}

						if (const auto opt = lmbSelf(lmbSelf, menuSub, hMenuSubFind); opt) {
							return opt;
						}
					}
				}
				return std::nullopt;
				};
			return _lmbSubMenuPos(_lmbSubMenuPos, hMenu, hMenuSubFind);
			};

		if (const auto opt = lmbSubMenuPos(m_MenuMain, item.hMenuSub); opt) {
			GDIUT::CMenu(opt->hMenuSub).SetItemInfo(opt->iPos, mii, false);
		}
	}
}

void CHexCtrl::SetMutable(bool fMutable) {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return; }
	if (!IsDataSetImpl()) { ut::DBG_REPORT_NO_DATA_SET(); return; }

	m_stData.fMutable = fMutable;
	if (!IsResizableImpl() && IsInsertModeImpl()) {
		SetInsertMode(false);
		return;
	}
	RedrawImpl();
}

void CHexCtrl::SetOffsetAsHex(bool fAsHex) {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return; }

	m_fOffsetHex = fAsHex;
	RecalcLayout();
	RedrawImpl();
	ParentNotify(HEXCTRL_MSG_SETOFFSETMODE);
}

void CHexCtrl::SetPageSize(std::uint32_t u32Size, std::wstring_view wsvName) {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return; }

	m_u32PageSize = u32Size;
	m_wstrPageName = wsvName;
	if (IsDataSetImpl()) {
		RedrawImpl();
	}
}

void CHexCtrl::SetRedraw(bool fRedraw) {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return; }

	m_fRedraw = fRedraw;
	if (m_fRedraw) {
		RedrawImpl();
	}
}

void CHexCtrl::SetResizable(bool fResizable) {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return; }
	if (!IsDataSetImpl()) { ut::DBG_REPORT_NO_DATA_SET(); return; }

	m_stData.fResizable = fResizable;
	if (!IsResizableImpl() && IsInsertModeImpl()) {
		SetInsertMode(false);
		return;
	}
	RedrawImpl();
}

void CHexCtrl::SetScrollRatio(float flRatio, bool fLines) {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return; }

	m_flScrollRatio = flRatio;
	m_fScrollLines = fLines;
	m_ScrollV.SetScrollPageSize(GetScrollPageSize());
}

void CHexCtrl::SetSelection(SpanCHexSpan spnSel, bool fHighlight) {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return; }
	if (!IsDataSetImpl()) { ut::DBG_REPORT_NO_DATA_SET(); return; }

	SetSelectionImpl(spnSel, true, fHighlight);
}

void CHexCtrl::SetUnprintableChar(wchar_t wch) {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return; }

	SetUnprintableCharImpl(wch);
}

void CHexCtrl::SetVirtualColors(IHexVirtColors* pHexVirtColors) {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return; }

	m_stData.pHexVirtColors = pHexVirtColors;
	if (IsDataSetImpl()) {
		RedrawImpl();
	}
}

void CHexCtrl::SetVirtualData(IHexVirtData* pHexVirtData) {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return; }

	if (m_stData.pHexVirtData == pHexVirtData) {
		return;
	}

	m_stData.pHexVirtData = pHexVirtData;

	//If switching out of virtual mode without a backing memory pointer, clear the view safely.
	if (pHexVirtData == nullptr && m_stData.spnData.data() == nullptr && !m_stData.spnData.empty()) {
		ClearData();
		return;
	}

	if (!IsResizableImpl() && IsInsertModeImpl()) {
		SetInsertMode(false);
	}

	if (IsDataSetImpl()) {
		RecalcOffsetDigits();
		RecalcLayout();
		RedrawImpl();
	}
}

void CHexCtrl::SetWindowPos(HWND hWndAfter, int iX, int iY, int iWidth, int iHeight, UINT uFlags) {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return; }

	m_Wnd.SetWindowPos(hWndAfter, iX, iY, iWidth, iHeight, uFlags);
}

void CHexCtrl::ShowInfoBar(bool fShow, HEXINFOBAR hib) {
	if (!IsCreated()) { ut::DBG_REPORT_NOT_CREATED(); return; }

	m_fInfoBar = fShow;
	m_hib = hib;
	RecalcAll();
	RedrawImpl();
}


//CHexCtrl Private methods.

void CHexCtrl::AddHexSpaces(std::wstring& wstr, std::uint32_t u32Chunk)const {
	if (wstr.empty()) //Only adding spaces if there are chars beforehead.
		return;

	if ((u32Chunk % GetGroupSize()) == 0) {
		wstr += L' ';
	}

	//Additional space between capacity halves, only in 1 byte grouping size.
	if (GetGroupSize() == 1 && u32Chunk == m_u32CapacityBlockSize) {
		wstr += L"  ";
	}
}

void CHexCtrl::ApplyNewDataSize(std::uint64_t u64NewSize) {
	//Update non-owning span size while preserving nullptr data pointer in virtual mode.
	m_stData.spnData = { m_stData.spnData.data(), static_cast<std::size_t>(u64NewSize) };

	if (u64NewSize == 0) {
		m_fDataSet = IsResizableImpl();
		if (m_fDataSet) {
			m_fInsertMode = true;
		}
		m_u64CaretPos = 0;
		m_u64CursorNow = 0;
		m_u64CursorPrev = 0;
		m_Selection.ClearAll();
		m_DlgBkmMgr.RemoveAll();
		m_DlgTemplMgr.DisapplyAll();
		m_DlgDataInterp.ClearData();
		m_ScrollV.SetScrollPos(0);
		m_ScrollH.SetScrollPos(0);
	}
	else {
		const auto u64MaxCaret = (IsInsertModeImpl() && IsResizableImpl()) ? u64NewSize : (u64NewSize - 1);
		if (m_u64CaretPos > u64MaxCaret) {
			m_u64CaretPos = u64MaxCaret;
		}
		if (m_u64CursorNow >= u64NewSize) {
			m_u64CursorNow = u64NewSize - 1;
		}
		if (m_u64CursorPrev >= u64NewSize) {
			m_u64CursorPrev = u64NewSize - 1;
		}
	}

	RecalcOffsetDigits();
	RecalcLayout();
	ParentNotify(HEXCTRL_MSG_SETDATASIZE);
	OnModifyData();
	OnCaretPosChange(GetCaretPosImpl());
	RedrawImpl();
}

auto CHexCtrl::BuildDataToDraw(std::uint64_t u64StartLine, int iLines)->std::tuple<std::wstring_view, std::wstring_view> {
	if (!IsDataSetImpl() || iLines <= 0)
		return { };

	const auto u64OffsetStart = u64StartLine * GetCapacityImpl(); //Offset of the visible data to print.
	const auto u64DataSize = GetDataSizeImpl();
	if (u64OffsetStart >= u64DataSize) {
		return { };
	}

	const auto u64MaxBytes = u64DataSize - u64OffsetStart;
	const auto u32BytesToDraw = static_cast<std::uint32_t>((std::min)(static_cast<std::uint64_t>(iLines)
		* GetCapacityImpl(), u64MaxBytes));
	const auto spnData = GetData({ .ullOffset { u64OffsetStart }, .ullSize { u32BytesToDraw } });
	assert(!spnData.empty());
	assert(spnData.size() >= u32BytesToDraw);
	if (spnData.size() < u32BytesToDraw) {
		return { };
	}

	//Ensure scratch buffer holds (u32BytesToDraw * 2) wchar_t for Hex + u32BytesToDraw wchar_t for Text.
	const auto u32HexWchars = u32BytesToDraw * 2; //Each byte consists of two letters (e.g. FF, A9, 00).
	const auto u32SizeDrawBuff = static_cast<std::uint32_t>((u32HexWchars + u32BytesToDraw) * sizeof(wchar_t));
	if (m_u32SizeDrawBuff < u32SizeDrawBuff) {
		const auto pNewBuff = static_cast<std::byte*>(::_aligned_malloc(u32SizeDrawBuff, 32));
		if (pNewBuff == nullptr) {
			return { };
		}

		m_uptrDrawBuff.reset(pNewBuff);
		m_u32SizeDrawBuff = u32SizeDrawBuff;
	}

	const auto pHexOut = reinterpret_cast<wchar_t*>(m_uptrDrawBuff.get());
	const auto pTextOut = pHexOut + u32HexWchars;
	const auto pDataBegin = reinterpret_cast<const std::uint8_t*>(spnData.data()); //Pointer to data to print.

	//Hex nibbles to draw.
	const auto pwszHexChars = GetHexChars();
	for (std::size_t i = 0; i < u32BytesToDraw; ++i) {
		const auto u8Byte = pDataBegin[i];
		pHexOut[i * 2] = pwszHexChars[(u8Byte >> 4) & 0x0F];
		pHexOut[i * 2 + 1] = pwszHexChars[u8Byte & 0x0F];
	}

	//Text to draw.
	const auto iCodepage = GetCodepage();
	const SpanCByte spnVisibleData { spnData.data(), u32BytesToDraw };
	const SpanWchar spnTextOut { pTextOut, u32BytesToDraw };

	if (iCodepage == -1) { //ASCII codepage: single-pass conversion + unprintable replacement.
		const auto wchUnprint = m_wchUnprintable;
		for (std::size_t i = 0; i < u32BytesToDraw; ++i) {
			const auto u8Byte = pDataBegin[i];
			pTextOut[i] = (u8Byte >= 0x20 && u8Byte <= 0x7E) ? static_cast<wchar_t>(u8Byte) : wchUnprint;
		}
	}
	else if (iCodepage == 0) { //UTF-16.
		BuildTextUTF16(spnVisibleData, spnTextOut);
	}
	else if (m_u32MaxChars == 1) {
		if (::MultiByteToWideChar(iCodepage, 0, reinterpret_cast<LPCCH>(pDataBegin),
			static_cast<int>(u32BytesToDraw), pTextOut, static_cast<int>(u32BytesToDraw)) > 0) {
			ReplaceUnprintable(spnTextOut, false, true);
		}
		else {
			std::ranges::fill(spnTextOut, m_wchUnprintable);
		}
	}
	else if (iCodepage == CP_UTF8 || iCodepage == 54936 || m_u32MaxChars == 2) { //Multi-byte CP (UTF-8, GB18030, DBCS).
		BuildTextMultiByte(iCodepage, spnVisibleData, spnTextOut);
	}
	else { //Complex/stateful multi-byte CP with m_u32MaxChars > 2 (ISCII 57002-57011, ISO-2022 5022x, UTF-7 65000, EUC).
		BuildTextStateful(iCodepage, spnVisibleData, spnTextOut);
	}

	return { std::wstring_view { pHexOut, u32HexWchars }, std::wstring_view { pTextOut, u32BytesToDraw } };
}

void CHexCtrl::BuildTextMultiByte(int iCodepage, SpanCByte spnData, SpanWchar spnTextOut)const {
	const auto pDataBegin = reinterpret_cast<const std::uint8_t*>(spnData.data());
	const auto uzSize = spnData.size();
	std::ranges::fill(spnTextOut, L' ');

	for (std::size_t itByte = 0; itByte < uzSize; ) {
		const auto u8Lead = pDataBegin[itByte];

		//Fast-path for single-byte ASCII characters in UTF-8 (0x00..0x7F):
		//UTF-8 is backward-compatible with ASCII, so any byte with the high bit clear (< 0x80)
		//maps 1:1 to its UTF-16 wchar_t code point without multi-byte decoding.
		//Filtering printable range [0x20..0x7E] inline also avoids calling MultiByteToWideChar
		//and std::iswprint on the most common characters in binary/text dumps.
		if ((iCodepage == CP_UTF8 || iCodepage == 54936) && u8Lead < 0x80) {
			spnTextOut[itByte] = (u8Lead >= 0x20 && u8Lead <= 0x7E) ? static_cast<wchar_t>(u8Lead) : m_wchUnprintable;
			++itByte;
			continue;
		}

		//Determine expected byte length of the multi-byte character from its lead byte.
		std::size_t uzSeqLen = 1;
		if (iCodepage == CP_UTF8) {
			if ((u8Lead & 0xE0) == 0xC0) { uzSeqLen = 2; }
			else if ((u8Lead & 0xF0) == 0xE0) { uzSeqLen = 3; }
			else if ((u8Lead & 0xF8) == 0xF0) { uzSeqLen = 4; }
		}
		else if (iCodepage == 54936) {
			//GB18030: 2-byte or 4-byte sequence ([0x81..0xFE][0x30..0x39] lead pair indicates 4-byte).
			if (u8Lead >= 0x81 && u8Lead <= 0xFE) {
				uzSeqLen = ((itByte + 1) < uzSize
					&& pDataBegin[itByte + 1] >= 0x30 && pDataBegin[itByte + 1] <= 0x39) ? 4 : 2;
			}
		}
		else if (::IsDBCSLeadByteEx(static_cast<UINT>(iCodepage), u8Lead) != FALSE) {
			//Double-Byte Character Set (e.g., Shift-JIS, GBK, Big5): lead byte + 1 trail byte.
			uzSeqLen = 2;
		}

		//Clamp sequence length so truncated multi-byte sequences at the end of the visible
		//buffer do not read past uzSize.
		if (itByte + uzSeqLen > uzSize) {
			uzSeqLen = uzSize - itByte;
		}

		wchar_t wchBuf[2] { };
		//Decode the sequence strictly (MB_ERR_INVALID_CHARS rejects malformed or truncated bytes).
		//On success, place the decoded glyph at the lead byte's column and advance past all
		//bytes of the sequence (leaving pre-filled spaces in the trail byte positions).
		const int iConverted = ::MultiByteToWideChar(iCodepage, MB_ERR_INVALID_CHARS,
			reinterpret_cast<LPCCH>(pDataBegin + itByte), static_cast<int>(uzSeqLen), wchBuf, 2);

		if (iConverted == 1) {
			const bool fPrintable = (wchBuf[0] >= 0x20 && wchBuf[0] <= 0x7E)
				|| (!ut::IsUTF16Surrogate(wchBuf[0]) && std::iswprint(wchBuf[0]));
			spnTextOut[itByte] = fPrintable ? wchBuf[0] : m_wchUnprintable;
			itByte += uzSeqLen;
		}
		else if (iConverted == 2 && ut::IsUTF16HighSurrogate(wchBuf[0]) && ut::IsUTF16LowSurrogate(wchBuf[1])) {
			//Write both UTF-16 surrogate units across two character columns so GDI renders the glyph.
			spnTextOut[itByte] = wchBuf[0];
			if (itByte + 1 < uzSize) {
				spnTextOut[itByte + 1] = wchBuf[1];
			}
			itByte += uzSeqLen;
		}
		else {
			//Invalid or incomplete multi-byte sequence: mark the lead byte as unprintable
			//and advance by 1 byte to resynchronize on the next byte.
			spnTextOut[itByte] = m_wchUnprintable;
			++itByte;
		}
	}
}

void CHexCtrl::BuildTextStateful(int iCodepage, SpanCByte spnData, SpanWchar spnTextOut)const {
	const auto uzSize = spnData.size();
	std::ranges::fill(spnTextOut, L' ');
	const auto dwCapacity = GetCapacityImpl();
	wchar_t wchLineBuf[256]; //Max capacity is clamped to 100, so 256 wchar_t safely holds worst-case expansion.

	for (std::size_t uzLineOffset = 0; uzLineOffset < uzSize; uzLineOffset += dwCapacity) {
		const auto iLineBytes = static_cast<int>((std::min)(static_cast<std::size_t>(dwCapacity), uzSize - uzLineOffset));
		//Do not pass MB_ERR_INVALID_CHARS here, as Windows rejects it with ERROR_INVALID_FLAGS on ISCII/ISO-2022/UTF-7.
		const int iConverted = ::MultiByteToWideChar(iCodepage, 0,
			reinterpret_cast<LPCCH>(spnData.data() + uzLineOffset), iLineBytes,
			wchLineBuf, static_cast<int>(std::size(wchLineBuf)));

		if (iConverted > 0) {
			const auto iCopyCount = (std::min)(iConverted, iLineBytes);
			std::copy_n(wchLineBuf, iCopyCount, spnTextOut.data() + uzLineOffset);
			ReplaceUnprintable(spnTextOut.subspan(uzLineOffset, static_cast<std::size_t>(iCopyCount)), false, true);
		}
		else {
			std::fill_n(spnTextOut.data() + uzLineOffset, iLineBytes, m_wchUnprintable);
		}
	}
}

void CHexCtrl::BuildTextUTF16(SpanCByte spnData, SpanWchar spnTextOut)const {
	std::ranges::fill(spnTextOut, L' ');
	const auto uzWchars = spnData.size() / sizeof(wchar_t);
	for (std::size_t i = 0; i < uzWchars; ) {
		const auto wch = ut::LoadUnaligned<wchar_t>(spnData.data() + (i * sizeof(wchar_t)));

		if (ut::IsUTF16HighSurrogate(wch) && (i + 1) < uzWchars) {
			const auto wchLow = ut::LoadUnaligned<wchar_t>(spnData.data() + ((i + 1) * sizeof(wchar_t)));
			if (ut::IsUTF16LowSurrogate(wchLow)) {
				spnTextOut[i * sizeof(wchar_t)] = wch;
				spnTextOut[i * sizeof(wchar_t) + 1] = wchLow;
				i += 2;
				continue;
			}
		}

		const bool fPrintable = (wch >= 0x20 && wch <= 0x7E) || (!ut::IsUTF16Surrogate(wch) && std::iswprint(wch));
		spnTextOut[i * sizeof(wchar_t)] = fPrintable ? wch : m_wchUnprintable;
		++i;
	}
}

auto CHexCtrl::CalcCapacityForWidth(int iClientWidth)const->std::uint32_t {
	const auto iCharWidth = GetCharWidthNative();
	const auto iCharWidthExt = GetCharWidthExtras();
	const auto iOffsetWidth = static_cast<int>(GetDigitsOffset()) * iCharWidth + iCharWidth * 2;
	const auto iFixedChrome = iOffsetWidth + (iCharWidth * 3) + 1; //Margins + vertical border lines.
	const auto iAvailable = iClientWidth - iFixedChrome;
	if (iAvailable <= 0) {
		return m_u32GroupSize;
	}

	//Cost per group of size G = m_u32GroupSize:
	//Hex: (2 * G * iCharWidthExt + iCharWidthExt) + Text: (G * iCharWidthExt).
	const auto iGroupBytes = static_cast<int>(m_u32GroupSize);
	const auto iGroupWidthPx = (3 * iGroupBytes + 1) * iCharWidthExt;
	const auto iExtraHalfSpace = (m_u32GroupSize == 1) ? (iCharWidthExt * 2) : 0;

	auto u32Groups = static_cast<std::uint32_t>((std::max)(1, (iAvailable - iExtraHalfSpace) / iGroupWidthPx));
	auto u32Cap = u32Groups * m_u32GroupSize;
	if (u32Cap > 100U) {
		u32Cap = 100U - (100U % m_u32GroupSize);
	}

	return (std::max)(u32Cap, m_u32GroupSize);
}

auto CHexCtrl::CalcHexAreaPosX(std::uint64_t u64Offset)const->int {
	//Computes x position in client coordinates for the given offset in the hex-area.
	const std::uint32_t u32Mod = u64Offset % GetCapacityImpl();
	const auto iBetweenBlocks { u32Mod >= m_u32CapacityBlockSize ? m_iSpaceBetweenBlocksPx : 0 };
	return static_cast<int>(((m_iIndentFirstHexChunkXPx + iBetweenBlocks + u32Mod * m_iSizeHexBytePx)
		+ (u32Mod / GetGroupSize()) * GetCharWidthExtras()) - m_ScrollH.GetScrollPos());
}

auto CHexCtrl::CalcTextAreaPosX(std::uint64_t u64Offset)const->int {
	//Computes x position in client coordinates for the given offset in the text-area.
	const std::uint32_t u32Mod = u64Offset % GetCapacityImpl();
	return static_cast<int>((m_iIndentTextXPx + u32Mod * GetCharWidthExtras()) - m_ScrollH.GetScrollPos());
}

void CHexCtrl::CaretMoveDown() {
	const auto u64OldPos = m_u64CaretPos;
	const auto u64DataSize = GetDataSizeImpl();
	const auto u64MaxPos = (IsInsertModeImpl() && IsResizableImpl()) ? u64DataSize : (u64DataSize - 1);
	const auto u64NewPos = (u64OldPos + GetCapacityImpl() > u64MaxPos) ? u64OldPos : (u64OldPos + GetCapacityImpl());
	SetCaretPosImpl(u64NewPos, m_fCaretHigh, false);

	const auto hvOld = IsOffsetVisible(u64OldPos);
	const auto hvNew = IsOffsetVisible(u64NewPos);
	if (hvOld.i8Vert == 0 && hvNew.i8Vert != 0) {
		m_ScrollV.ScrollLineDown();
	}

	RedrawImpl();
}

void CHexCtrl::CaretMoveLeft() {
	const auto u64OldPos = m_u64CaretPos;
	auto u64NewPos { 0ULL };

	if (IsCurTextArea() || !IsMutableImpl()) {
		if (u64OldPos == 0) //To avoid underflow.
			return;
		u64NewPos = u64OldPos - 1;
	}
	else {
		if (u64OldPos == GetDataSizeImpl()) {
			if (u64OldPos == 0)
				return;
			u64NewPos = u64OldPos - 1;
			m_fCaretHigh = false;
		}
		else if (m_fCaretHigh) {
			if (u64OldPos == 0) //To avoid underflow.
				return;
			u64NewPos = u64OldPos - 1;
			m_fCaretHigh = false;
		}
		else {
			u64NewPos = u64OldPos;
			m_fCaretHigh = true;
		}
	}

	SetCaretPosImpl(u64NewPos, m_fCaretHigh, false);

	const auto hvOld = IsOffsetVisible(u64OldPos);
	const auto hvNew = IsOffsetVisible(u64NewPos);
	if (hvOld.i8Vert == 0 && hvNew.i8Vert != 0) {
		m_ScrollV.ScrollLineUp();
	}
	else if (hvNew.i8Horz != 0 && !IsCurTextArea()) { //Do not horz scroll when in text area.
		ScrollOffsetH(u64NewPos);
	}

	RedrawImpl();
}

void CHexCtrl::CaretMoveRight() {
	if (!IsDataSetImpl())
		return;

	const auto u64OldPos = m_u64CaretPos;
	const auto u64DataSize = GetDataSizeImpl();
	const bool fCanAppend = IsInsertModeImpl() && IsResizableImpl();
	const auto u64MaxPos = fCanAppend ? u64DataSize : (u64DataSize - 1);
	auto u64NewPos { 0ULL };

	if (IsCurTextArea() || !IsMutableImpl()) {
		u64NewPos = u64OldPos + 1;
	}
	else {
		if (u64OldPos == u64DataSize) {
			return; //Already at EOF append slot.
		}
		if (m_fCaretHigh) {
			u64NewPos = u64OldPos;
			m_fCaretHigh = false;
		}
		else {
			u64NewPos = u64OldPos + 1;
			m_fCaretHigh = (u64OldPos != u64DataSize - 1) || fCanAppend;
		}
	}

	if (u64NewPos > u64MaxPos) {
		u64NewPos = u64MaxPos;
	}

	SetCaretPosImpl(u64NewPos, m_fCaretHigh, false);

	const auto hvOld = IsOffsetVisible(u64OldPos);
	const auto hvNew = IsOffsetVisible(u64NewPos);
	if (hvOld.i8Vert == 0 && hvNew.i8Vert != 0) {
		m_ScrollV.ScrollLineDown();
	}
	else if (hvNew.i8Horz != 0 && !IsCurTextArea()) { //Do not horz scroll when in text area.
		ScrollOffsetH(u64NewPos);
	}

	RedrawImpl();
}

void CHexCtrl::CaretMoveUp() {
	const auto ullOldPos = m_u64CaretPos;
	const auto ullNewPos = ullOldPos >= GetCapacityImpl() ? ullOldPos - GetCapacityImpl() : ullOldPos;
	SetCaretPosImpl(ullNewPos, m_fCaretHigh, false);

	const auto stOld = IsOffsetVisible(ullOldPos);
	const auto stNew = IsOffsetVisible(ullNewPos);
	if (stOld.i8Vert == 0 && stNew.i8Vert != 0) {
		m_ScrollV.ScrollLineUp();
	}

	RedrawImpl();
}

void CHexCtrl::CaretToDataBeg() {
	SetCaretPosImpl(0ULL, true, false);
	GoToOffset(0ULL);
}

void CHexCtrl::CaretToDataEnd() {
	const auto u64DataSize = GetDataSizeImpl();
	if (u64DataSize == 0) {
		SetCaretPosImpl(0ULL, true, false);
		GoToOffset(0ULL);
		return;
	}

	const auto u64Pos = (IsInsertModeImpl() && IsResizableImpl()) ? u64DataSize : (u64DataSize - 1);
	SetCaretPosImpl(u64Pos, true, false);
	GoToOffset(u64Pos);
}

void CHexCtrl::CaretToLineBeg() {
	const auto dwCapacity = GetCapacityImpl() > 0 ? GetCapacityImpl() : 0xFFFFFFFFUL; //To suppress warning C4724.
	const auto ullPos = GetCaretPosImpl() - (GetCaretPosImpl() % dwCapacity);
	SetCaretPosImpl(ullPos);
	if (!IsOffsetVisible(ullPos)) {
		GoToOffset(ullPos);
	}
}

void CHexCtrl::CaretToLineEnd() {
	const auto u64DataSize = GetDataSizeImpl();
	if (u64DataSize == 0) {
		return;
	}

	const auto u64MaxPos = (IsInsertModeImpl() && IsResizableImpl()) ? u64DataSize : (u64DataSize - 1);
	auto u64Pos = GetCaretPosImpl() + (GetCapacityImpl() - (GetCaretPosImpl() % GetCapacityImpl())) - 1;
	if (u64Pos > u64MaxPos) {
		u64Pos = u64MaxPos;
	}
	SetCaretPosImpl(u64Pos);
	if (!IsOffsetVisible(u64Pos)) {
		GoToOffset(u64Pos);
	}
}

void CHexCtrl::CaretToPageBeg() {
	if (GetPageSizeImpl() == 0)
		return;

	const auto ullPos = GetCaretPosImpl() - (GetCaretPosImpl() % GetPageSizeImpl());
	SetCaretPosImpl(ullPos);
	if (!IsOffsetVisible(ullPos)) {
		GoToOffset(ullPos);
	}
}

void CHexCtrl::CaretToPageEnd() {
	if (GetPageSizeImpl() == 0)
		return;

	const auto u64DataSize = GetDataSizeImpl();
	if (u64DataSize == 0) {
		return;
	}

	const auto u64MaxPos = (IsInsertModeImpl() && IsResizableImpl()) ? u64DataSize : (u64DataSize - 1);
	auto u64Pos = GetCaretPosImpl() + (GetPageSizeImpl() - (GetCaretPosImpl() % GetPageSizeImpl())) - 1;
	if (u64Pos > u64MaxPos) {
		u64Pos = u64MaxPos;
	}
	SetCaretPosImpl(u64Pos);
	if (!IsOffsetVisible(u64Pos)) {
		GoToOffset(u64Pos);
	}
}

void CHexCtrl::ChooseFontDlg() {
	auto lf = GetFont();
	auto stClr = GetColors();
	CHOOSEFONTW chf { .lStructSize { sizeof(CHOOSEFONTW) }, .hwndOwner { m_Wnd }, .lpLogFont { &lf },
		.Flags { CF_EFFECTS | CF_FIXEDPITCHONLY | CF_FORCEFONTEXIST | CF_INITTOLOGFONTSTRUCT | CF_NOSIMULATIONS },
		.rgbColors { stClr.clrFontHex } };

	if (::ChooseFontW(&chf) != FALSE) {
		stClr.clrFontHex = chf.rgbColors;
		SetColors(stClr);
		SetFont(lf);
	}
}

void CHexCtrl::ClipboardCopy(EClipboard eType) {
	const auto u64SelSize = m_Selection.GetTotalSize();
	if (eType != EClipboard::COPY_OFFSET && u64SelSize == 0) {
		return;
	}

	if (eType != EClipboard::COPY_OFFSET && u64SelSize > (1024ULL * 1024ULL * 8ULL)) { //8MB
		::MessageBoxW(m_Wnd, L"Selection size is too big to copy.\r\nTry selecting less.", L"Error", MB_ICONERROR);
		return;
	}

	std::wstring wstrData;
	switch (eType) {
	case EClipboard::COPY_HEX:
		wstrData = ClipboardCopyHex();
		break;
	case EClipboard::COPY_HEXLE:
		wstrData = ClipboardCopyHexLE();
		break;
	case EClipboard::COPY_HEXFMT:
		wstrData = ClipboardCopyHexFmt();
		break;
	case EClipboard::COPY_TEXT_CP:
		wstrData = ClipboardCopyTextCP();
		break;
	case EClipboard::COPY_BASE64:
		wstrData = ClipboardCopyBase64();
		break;
	case EClipboard::COPY_CARR:
		wstrData = ClipboardCopyCArr();
		break;
	case EClipboard::COPY_GREPHEX:
		wstrData = ClipboardCopyGrepHex();
		break;
	case EClipboard::COPY_PRNTSCRN:
		wstrData = ClipboardCopyPrintScreen();
		break;
	case EClipboard::COPY_OFFSET:
		wstrData = ClipboardCopyOffset();
		break;
	default:
		break;
	}

	if (wstrData.empty()) {
		return;
	}

	constexpr auto uzCharSize { sizeof(wchar_t) };
	const std::size_t uzMemSize = (wstrData.size() * uzCharSize) + uzCharSize;
	const auto hMem = ::GlobalAlloc(GMEM_MOVEABLE, uzMemSize);
	if (!hMem) {
		ut::DBG_REPORT(L"GlobalAlloc error.");
		return;
	}

	const auto lpMemLock = ::GlobalLock(hMem);
	if (!lpMemLock) {
		ut::DBG_REPORT(L"GlobalLock error.");
		::GlobalFree(hMem);
		return;
	}

	std::memcpy(lpMemLock, wstrData.data(), uzMemSize);
	::GlobalUnlock(hMem);
	if (::OpenClipboard(m_Wnd)) {
		::EmptyClipboard();
		if (::SetClipboardData(CF_UNICODETEXT, hMem) == nullptr) {
			::GlobalFree(hMem);
		}
		::CloseClipboard();
	}
	else {
		::GlobalFree(hMem);
	}
}

auto CHexCtrl::ClipboardCopyBase64()const->std::wstring {
	static constexpr auto pwszBase64Map { L"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/" };
	const auto vecData = ReadSelectedBytes();
	if (vecData.empty()) {
		return { };
	}

	std::wstring wstrData;
	wstrData.reserve(((vecData.size() + 2) / 3) * 4); //Exact Base64 capacity formula.
	auto uValA = 0U;
	auto iValB = -6;
	for (const auto u8Byte : vecData) {
		uValA = (uValA << 8) | u8Byte;
		iValB += 8;
		while (iValB >= 0) {
			wstrData += pwszBase64Map[(uValA >> iValB) & 0x3F];
			iValB -= 6;
		}
	}

	if (iValB > -6) {
		wstrData += pwszBase64Map[((uValA << 8) >> (iValB + 8)) & 0x3F];
	}

	while (wstrData.size() % 4) {
		wstrData += L'=';
	}

	return wstrData;
}

auto CHexCtrl::ClipboardCopyCArr()const->std::wstring {
	const auto vecData = ReadSelectedBytes();
	if (vecData.empty()) {
		return { };
	}

	const auto pwszHexChars = GetHexChars();
	std::wstring wstrData;
	wstrData.reserve((vecData.size() * 6) + 64); //6 chars per byte: "0xFF, "
	wstrData = std::format(L"unsigned char data[{}] = {{\r\n", vecData.size());

	for (std::size_t i { 0 }; i < vecData.size(); ++i) {
		wstrData += L"0x";
		wstrData += pwszHexChars[(vecData[i] & 0xF0) >> 4];
		wstrData += pwszHexChars[vecData[i] & 0x0F];
		if (i < vecData.size() - 1) {
			wstrData += L",";
		}
		wstrData += ((i + 1) % 16 == 0) ? L"\r\n" : L" ";
	}
	if (wstrData.back() != L'\n') {
		wstrData += L"\r\n";
	}
	wstrData += L"};";
	return wstrData;
}

auto CHexCtrl::ClipboardCopyGrepHex()const->std::wstring {
	const auto vecData = ReadSelectedBytes();
	if (vecData.empty()) {
		return { };
	}

	const auto pwszHexChars = GetHexChars();
	std::wstring wstrData;
	wstrData.reserve(vecData.size() * 4);

	for (const auto u8Byte : vecData) {
		wstrData += L"\\x";
		wstrData += pwszHexChars[(u8Byte & 0xF0) >> 4];
		wstrData += pwszHexChars[u8Byte & 0x0F];
	}
	return wstrData;
}

auto CHexCtrl::ClipboardCopyHex()const->std::wstring {
	const auto vecData = ReadSelectedBytes();
	if (vecData.empty()) {
		return { };
	}

	const auto pwszHexChars = GetHexChars();
	std::wstring wstrData;
	wstrData.reserve(vecData.size() * 2);

	for (const auto u8Byte : vecData) {
		wstrData += pwszHexChars[(u8Byte & 0xF0) >> 4];
		wstrData += pwszHexChars[u8Byte & 0x0F];
	}
	return wstrData;
}

auto CHexCtrl::ClipboardCopyHexFmt()const->std::wstring {
	const auto vecData = ReadSelectedBytes();
	if (vecData.empty()) {
		return { };
	}

	const auto u64SelStart = m_Selection.GetFirstOffset();
	const auto uzSelSize = vecData.size();
	const auto u32GroupSize = GetGroupSize();
	const auto u32Capacity = GetCapacityImpl();
	const auto pwszHexChars = GetHexChars();

	std::wstring wstrData;
	wstrData.reserve(uzSelSize * 3);
	if (m_Selection.HasContiguousSel()) {
		auto dwTail = m_Selection.GetLineLength();
		for (std::size_t i { 0 }; i < uzSelSize; ++i) {
			const auto u8Byte = vecData[i];
			wstrData += pwszHexChars[(u8Byte & 0xF0) >> 4];
			wstrData += pwszHexChars[u8Byte & 0x0F];

			if (i < (uzSelSize - 1) && (dwTail - 1) != 0) {
				if (((m_Selection.GetLineLength() - dwTail + 1) % u32GroupSize) == 0) { //Add space after hex full chunk, grouping size depending.
					wstrData += L" ";
				}
			}
			if (--dwTail == 0 && i < (uzSelSize - 1)) { //Next row.
				wstrData += L"\r\n";
				dwTail = m_Selection.GetLineLength();
			}
		}
	}
	else {
		//How many spaces are needed to be inserted at the beginning.
		const std::uint32_t u32ModStart = u64SelStart % u32Capacity;

		//When to insert first "\r\n".
		auto dwTail = u32Capacity - u32ModStart;
		const std::uint32_t u32NextBlock = (u32Capacity % 2) ? m_u32CapacityBlockSize + 2 : m_u32CapacityBlockSize + 1;

		//If at least two rows are selected.
		if (u32ModStart + uzSelSize > u32Capacity) {
			std::uint32_t u32Count = (u32ModStart * 2) + (u32ModStart / u32GroupSize);
			//Additional spaces between halves. Only in 1 byte grouping size.
			u32Count += (u32GroupSize == 1) ? (dwTail <= m_u32CapacityBlockSize ? 2 : 0) : 0;
			wstrData.insert(0, static_cast<std::size_t>(u32Count), L' ');
		}

		for (std::size_t i { 0 }; i < uzSelSize; ++i) {
			const auto u8Byte = vecData[i];
			wstrData += pwszHexChars[(u8Byte & 0xF0) >> 4];
			wstrData += pwszHexChars[u8Byte & 0x0F];

			if (i < (uzSelSize - 1) && (dwTail - 1) != 0) {
				if (u32GroupSize == 1 && dwTail == u32NextBlock) {
					wstrData += L"   "; //Additional spaces between halves. Only in 1 byte grouping size.
				}
				else if (((u32Capacity - dwTail + 1) % u32GroupSize) == 0) { //Add space after hex full chunk, ShowAs_size depending.
					wstrData += L" ";
				}
			}
			if (--dwTail == 0 && i < (uzSelSize - 1)) { //Next row.
				wstrData += L"\r\n";
				dwTail = u32Capacity;
			}
		}
	}

	return wstrData;
}

auto CHexCtrl::ClipboardCopyHexLE()const->std::wstring {
	const auto vecData = ReadSelectedBytes();
	if (vecData.empty()) {
		return { };
	}

	const auto pwszHexChars = GetHexChars();
	std::wstring wstrData;
	wstrData.reserve(vecData.size() * 2);

	for (const auto u8Byte : std::views::reverse(vecData)) {
		wstrData += pwszHexChars[(u8Byte & 0xF0) >> 4];
		wstrData += pwszHexChars[u8Byte & 0x0F];
	}
	return wstrData;
}

auto CHexCtrl::ClipboardCopyOffset()const->std::wstring {
	return (IsOffsetAsHexImpl() ? L"0x" : L"") + OffsetToWstr(GetCaretPosImpl());
}

auto CHexCtrl::ClipboardCopyPrintScreen()->std::wstring {
	if (!m_Selection.HasContiguousSel()) //Only works with contiguous selection.
		return { };

	const auto u64SelStart = m_Selection.GetFirstOffset();
	const auto u64SelSize = m_Selection.GetTotalSize();
	const auto dwCapacity = GetCapacityImpl();
	const auto dwGroupSize = GetGroupSize();

	std::wstring wstrRet = L"Offset";
	if (const auto uzDigits = static_cast<std::size_t>(GetDigitsOffset()); uzDigits > wstrRet.size()) {
		const auto uzPad = uzDigits - wstrRet.size();
		wstrRet.insert(0, uzPad / 2, L' ');
		wstrRet.append(uzPad - (uzPad / 2), L' ');
	}
	wstrRet += L"   "; //Spaces to Capacity.
	wstrRet += CreateCapacityString();
	wstrRet += L"   "; //Spaces to Text.

	const auto wstrTextTitle = CreateTextAreaString();
	if (const auto iSize = static_cast<int>(dwCapacity) - static_cast<int>(wstrTextTitle.size()); iSize > 0) {
		wstrRet.append(static_cast<std::size_t>(iSize / 2), L' ');
	}
	wstrRet += wstrTextTitle;
	wstrRet += L"\r\n";

	std::uint32_t u32ModStart = static_cast<std::uint32_t>(u64SelStart % dwCapacity);
	const auto u64Lines = GetSelectedLines();
	const auto u64StartLine = u64SelStart / dwCapacity;
	std::wstring wstrDataText;
	wstrDataText.reserve(dwCapacity);
	std::uint64_t u64BytesPrinted { 0 };

	for (std::uint64_t u64Line { 0 }; u64Line < u64Lines; ++u64Line) {
		const auto u64LineCurr = u64StartLine + u64Line;
		const auto [wsvHex, wsvText] = BuildDataToDraw(u64LineCurr, 1);
		wstrRet += OffsetToWstr(u64LineCurr * dwCapacity);
		wstrRet.append(3, L' ');

		for (std::uint32_t itChunk { 0 }; itChunk < dwCapacity; ++itChunk) {
			if (u32ModStart > 0) {
				wstrRet += L"  ";
				wstrDataText += L' ';
				--u32ModStart;
			}
			else if (u64BytesPrinted < u64SelSize) {
				wstrRet += wsvHex[itChunk * 2];
				wstrRet += wsvHex[itChunk * 2 + 1];
				wstrDataText += wsvText[itChunk];
				++u64BytesPrinted;
			}
			else {
				wstrRet += L"  ";
				wstrDataText += L' ';
			}

			//Additional space between grouped Hex chunks.
			if (((itChunk + 1) % dwGroupSize) == 0 && itChunk < (dwCapacity - 1)) {
				wstrRet += L' ';
			}

			//Additional space between capacity halves, only in 1 byte grouping size.
			if (dwGroupSize == 1 && itChunk == (m_u32CapacityBlockSize - 1)) {
				wstrRet += L"  ";
			}
		}

		wstrRet += L"   "; //Text beginning.
		wstrRet += wstrDataText;
		if (u64Line < u64Lines - 1) {
			wstrRet += L"\r\n";
		}
		wstrDataText.clear();
	}

	return wstrRet;
}

auto CHexCtrl::ClipboardCopyTextCP()const->std::wstring {
	const auto vecData = ReadSelectedBytes();
	if (vecData.empty()) {
		return { };
	}

	std::wstring wstrText;
	const auto iCodepage = GetCodepage();
	if (iCodepage == -1) { //ASCII codepage: assign unsigned bytes directly without sign-extension.
		wstrText.assign(vecData.begin(), vecData.end());
	}
	else if (iCodepage == 0) { //UTF-16.
		const auto uzSizeWstr = vecData.size() / sizeof(wchar_t);
		wstrText.resize(uzSizeWstr);
		std::memcpy(wstrText.data(), vecData.data(), uzSizeWstr * sizeof(wchar_t));
		if ((vecData.size() % sizeof(wchar_t)) != 0) {
			wstrText.push_back(m_wchUnprintable);
		}
	}
	else {
		wstrText = ut::StrToWstr({ reinterpret_cast<const char*>(vecData.data()), vecData.size() }, iCodepage);
		std::ranges::replace(wstrText, L'\uFFFD', m_wchUnprintable);
	}
	ReplaceUnprintable(wstrText, iCodepage == -1, false);

	return wstrText;
}

void CHexCtrl::ClipboardPaste(EClipboard eType) {
	if (!IsMutableImpl() || !::OpenClipboard(m_Wnd))
		return;

	const auto hClpbrd = ::GetClipboardData(CF_UNICODETEXT);
	if (!hClpbrd) {
		::CloseClipboard();
		return;
	}

	const auto uzSizeClpbrd = ::GlobalSize(hClpbrd);
	if (uzSizeClpbrd == 0) {
		::CloseClipboard();
		return;
	}

	const auto pDataClpbrd = static_cast<wchar_t*>(::GlobalLock(hClpbrd));
	if (pDataClpbrd == nullptr) {
		::CloseClipboard();
		return;
	}

	const auto u64DataSize = GetDataSizeImpl();
	const auto u64CaretPos = GetCaretPosImpl();
	const bool fInsert = IsInsertModeImpl() && IsResizableImpl();
	HEXMODIFY hmd { .eModifyMode { EHexModifyMode::MODIFY_ONCE } };
	std::uint64_t u64SizeToPaste { };
	std::vector<std::byte> vecDataToPaste; //Actual data to paste, must outlive the hmd.
	const auto uzMaxChars = uzSizeClpbrd / sizeof(wchar_t);
	const auto wsvWstringClpbrd = std::wstring_view(pDataClpbrd, ::wcsnlen(pDataClpbrd, uzMaxChars));
	const auto lmbPasteUTF16 = [&]() {
		u64SizeToPaste = wsvWstringClpbrd.size() * sizeof(wchar_t);
		if (!fInsert && u64CaretPos + u64SizeToPaste > u64DataSize) {
			u64SizeToPaste = u64DataSize - u64CaretPos;
		}
		hmd.spnOperData = { reinterpret_cast<const std::byte*>(pDataClpbrd), static_cast<std::size_t>(u64SizeToPaste) };
		};

	switch (eType) {
	case EClipboard::PASTE_TEXT_UTF16:
		lmbPasteUTF16();
		break;
	case EClipboard::PASTE_TEXT_CP: {
		auto iCodepage = GetCodepage();
		if (iCodepage == 0) { //UTF-16.
			lmbPasteUTF16();
			break;
		}

		if (iCodepage == -1) { //ASCII.
			iCodepage = 1252;  //ANSI-Latin codepage for default ASCII.
		}

		vecDataToPaste = ut::RangeToVecBytes(ut::WstrToStr(wsvWstringClpbrd, iCodepage));
		u64SizeToPaste = vecDataToPaste.size();
		if (!fInsert && u64CaretPos + u64SizeToPaste > u64DataSize) {
			u64SizeToPaste = u64DataSize - u64CaretPos;
		}

		hmd.spnOperData = { vecDataToPaste.data(), static_cast<std::size_t>(u64SizeToPaste) };
		break;
	}
	case EClipboard::PASTE_HEX: {
		auto optData = ut::WstrToHexBytes(wsvWstringClpbrd);
		if (!optData) {
			::GlobalUnlock(hClpbrd);
			::CloseClipboard();
			return;
		}

		vecDataToPaste = std::move(*optData);
		u64SizeToPaste = vecDataToPaste.size();
		if (!fInsert && u64CaretPos + u64SizeToPaste > u64DataSize) {
			u64SizeToPaste = u64DataSize - u64CaretPos;
		}

		hmd.spnOperData = { vecDataToPaste.data(), static_cast<std::size_t>(u64SizeToPaste) };
		break;
	}
	default:
		break;
	}

	if (u64SizeToPaste > 0) {
		if (fInsert) {
			InsertDataImpl(u64CaretPos, hmd.spnOperData, true);
		}
		else {
			hmd.vecSpan.emplace_back(u64CaretPos, u64SizeToPaste);
			ModifyData(hmd);
		}
		RedrawImpl();
	}

	::GlobalUnlock(hClpbrd);
	::CloseClipboard();
}

auto CHexCtrl::CreateCapacityString()const->std::wstring {
	const auto dwCapacity = GetCapacityImpl();
	std::wstring wstrCapacity;
	wstrCapacity.reserve(static_cast<std::size_t>(dwCapacity) * 3);
	for (auto i { 0U }; i < dwCapacity; ++i) {
		wstrCapacity += m_fOffsetHex ? std::format(L"{: >2X}", i) : std::format(L"{: >2d}", i);

		//Additional space between hex chunk's blocks.
		if ((((i + 1) % m_u32GroupSize) == 0) && (i < (dwCapacity - 1))) {
			wstrCapacity += L" ";
		}

		//Additional space between hex halves.
		if (m_u32GroupSize == 1 && i == (m_u32CapacityBlockSize - 1)) {
			wstrCapacity += L"  ";
		}
	}

	return wstrCapacity;
}

void CHexCtrl::CreateMenu() {
	if (!m_MenuMain.IsMenu()) {
		if (!m_MenuMain.LoadMenuW(m_hInstRes, IDR_HEXCTRL_MENU)) {
			ut::DBG_REPORT(L"LoadMenuW failed.");
			return;
		}
	}

	//Returns parent HMENU for the given menu item ID.
	const auto lmbHMENUFromID = [](HMENU hMenu, UINT uMenuID)->HMENU {
		const auto _lmbHMENUFromID = [](const auto& lmbSelf, HMENU hMenu, UINT uMenuID)->HMENU {
			const auto menu = GDIUT::CMenu(hMenu);
			for (auto i = 0; i < menu.GetItemsCount(); ++i) {
				if (menu.GetItemID(i) == uMenuID) {
					return hMenu;
				}

				if (const auto menuSub = menu.GetSubMenu(i); menuSub.IsMenu()) {
					if (const auto hMenuParent = lmbSelf(lmbSelf, menuSub, uMenuID); hMenuParent != nullptr) {
						return hMenuParent;
					}
				}
			}
			return nullptr;
			};

		return _lmbHMENUFromID(_lmbHMENUFromID, hMenu, uMenuID);
		};

	using enum EHexMenuItem;
	std::unordered_map<EHexMenuItem, MENUITEM> umapMenuItems {
		{ IDM_SEARCH_POPUP, { .hMenuSub { lmbHMENUFromID(m_MenuMain, IDM_HEXCTRL_SEARCH_SEARCH) } } },
		{ IDM_SEARCH_SEARCH, { .uMenuID { IDM_HEXCTRL_SEARCH_SEARCH } } },
		{ IDM_SEARCH_NEXT, { .uMenuID { IDM_HEXCTRL_SEARCH_NEXT } } },
		{ IDM_SEARCH_PREV, { .uMenuID { IDM_HEXCTRL_SEARCH_PREV } } },
		{ IDM_GROUPDATA_POPUP, { .hMenuSub { lmbHMENUFromID(m_MenuMain, IDM_HEXCTRL_GROUPDATA_1BYTE) } } },
		{ IDM_GROUPDATA_1BYTE, { .uMenuID { IDM_HEXCTRL_GROUPDATA_1BYTE } } },
		{ IDM_GROUPDATA_2BYTE, { .uMenuID { IDM_HEXCTRL_GROUPDATA_2BYTE } } },
		{ IDM_GROUPDATA_4BYTE, { .uMenuID { IDM_HEXCTRL_GROUPDATA_4BYTE } } },
		{ IDM_GROUPDATA_8BYTE, { .uMenuID { IDM_HEXCTRL_GROUPDATA_8BYTE } } },
		{ IDM_GROUPDATA_INC, { .uMenuID { IDM_HEXCTRL_GROUPDATA_INC } } },
		{ IDM_GROUPDATA_DEC, { .uMenuID { IDM_HEXCTRL_GROUPDATA_DEC } } },
		{ IDM_NAV_POPUP, { .hMenuSub { lmbHMENUFromID(m_MenuMain, IDM_HEXCTRL_NAV_GOTO) } } },
		{ IDM_NAV_GOTO, { .uMenuID { IDM_HEXCTRL_NAV_GOTO } } },
		{ IDM_NAV_REPFWD, { .uMenuID { IDM_HEXCTRL_NAV_REPFWD } } },
		{ IDM_NAV_REPBKW, { .uMenuID { IDM_HEXCTRL_NAV_REPBKW } } },
		{ IDM_NAV_DATABEG, { .uMenuID { IDM_HEXCTRL_NAV_DATABEG } } },
		{ IDM_NAV_DATAEND, { .uMenuID { IDM_HEXCTRL_NAV_DATAEND } } },
		{ IDM_NAV_PAGEBEG, { .uMenuID { IDM_HEXCTRL_NAV_PAGEBEG } } },
		{ IDM_NAV_PAGEEND, { .uMenuID { IDM_HEXCTRL_NAV_PAGEEND } } },
		{ IDM_NAV_LINEBEG, { .uMenuID { IDM_HEXCTRL_NAV_LINEBEG } } },
		{ IDM_NAV_LINEEND, { .uMenuID { IDM_HEXCTRL_NAV_LINEEND } } },
		{ IDM_BKM_POPUP, { .hMenuSub { lmbHMENUFromID(m_MenuMain, IDM_HEXCTRL_BKM_ADD) } } },
		{ IDM_BKM_ADD, { .uMenuID { IDM_HEXCTRL_BKM_ADD } } },
		{ IDM_BKM_REMOVE, { .uMenuID { IDM_HEXCTRL_BKM_REMOVE } } },
		{ IDM_BKM_GONEXT, { .uMenuID { IDM_HEXCTRL_BKM_GONEXT } } },
		{ IDM_BKM_GOPREV, { .uMenuID { IDM_HEXCTRL_BKM_GOPREV } } },
		{ IDM_BKM_REMOVEALL, { .uMenuID { IDM_HEXCTRL_BKM_REMOVEALL } } },
		{ IDM_BKM_BKMMGR, { .uMenuID { IDM_HEXCTRL_BKM_BKMMGR } } },
		{ IDM_CLPBRD_POPUP, { .hMenuSub { lmbHMENUFromID(m_MenuMain, IDM_HEXCTRL_CLPBRD_COPYHEX) } } },
		{ IDM_CLPBRD_COPYHEX, { .uMenuID { IDM_HEXCTRL_CLPBRD_COPYHEX } } },
		{ IDM_CLPBRD_COPYHEXLE, { .uMenuID { IDM_HEXCTRL_CLPBRD_COPYHEXLE } } },
		{ IDM_CLPBRD_COPYHEXFMT, { .uMenuID { IDM_HEXCTRL_CLPBRD_COPYHEXFMT } } },
		{ IDM_CLPBRD_COPYTEXTCP, { .uMenuID { IDM_HEXCTRL_CLPBRD_COPYTEXTCP } } },
		{ IDM_CLPBRD_COPYBASE64, { .uMenuID { IDM_HEXCTRL_CLPBRD_COPYBASE64 } } },
		{ IDM_CLPBRD_COPYCARR, { .uMenuID { IDM_HEXCTRL_CLPBRD_COPYCARR } } },
		{ IDM_CLPBRD_COPYGREPHEX, { .uMenuID { IDM_HEXCTRL_CLPBRD_COPYGREPHEX } } },
		{ IDM_CLPBRD_COPYPRNTSCRN, { .uMenuID { IDM_HEXCTRL_CLPBRD_COPYPRNTSCRN } } },
		{ IDM_CLPBRD_COPYCAROFF, { .uMenuID { IDM_HEXCTRL_CLPBRD_COPYCAROFF } } },
		{ IDM_CLPBRD_PASTEHEX, { .uMenuID { IDM_HEXCTRL_CLPBRD_PASTEHEX } } },
		{ IDM_CLPBRD_PASTEUTF16, { .uMenuID { IDM_HEXCTRL_CLPBRD_PASTEUTF16 } } },
		{ IDM_CLPBRD_PASTETEXTCP, { .uMenuID { IDM_HEXCTRL_CLPBRD_PASTETEXTCP } } },
		{ IDM_MODIFY_POPUP, { .hMenuSub { lmbHMENUFromID(m_MenuMain, IDM_HEXCTRL_MODIFY_OPERS) } } },
		{ IDM_MODIFY_OPERS, { .uMenuID { IDM_HEXCTRL_MODIFY_OPERS } } },
		{ IDM_MODIFY_FILLZEROS, { .uMenuID { IDM_HEXCTRL_MODIFY_FILLZEROS } } },
		{ IDM_MODIFY_FILLDATA, { .uMenuID { IDM_HEXCTRL_MODIFY_FILLDATA } } },
		{ IDM_MODIFY_UNDO, { .uMenuID { IDM_HEXCTRL_MODIFY_UNDO } } },
		{ IDM_MODIFY_REDO, { .uMenuID { IDM_HEXCTRL_MODIFY_REDO } } },
		{ IDM_SEL_POPUP, { .hMenuSub { lmbHMENUFromID(m_MenuMain, IDM_HEXCTRL_SEL_MARKSTARTEND) } } },
		{ IDM_SEL_MARKSTARTEND, { .uMenuID { IDM_HEXCTRL_SEL_MARKSTARTEND } } },
		{ IDM_SEL_SELALL, { .uMenuID { IDM_HEXCTRL_SEL_ALL } } },
		{ IDM_TEMPL_POPUP, { .hMenuSub { lmbHMENUFromID(m_MenuMain, IDM_HEXCTRL_TEMPL_APPLYCURR) } } },
		{ IDM_TEMPL_APPLYCURR, { .uMenuID { IDM_HEXCTRL_TEMPL_APPLYCURR } } },
		{ IDM_TEMPL_DISAPPLY, { .uMenuID { IDM_HEXCTRL_TEMPL_DISAPPLY } } },
		{ IDM_TEMPL_DISAPPLYALL, { .uMenuID { IDM_HEXCTRL_TEMPL_DISAPPLYALL } } },
		{ IDM_TEMPL_TEMPLMGR, { .uMenuID { IDM_HEXCTRL_TEMPL_TEMPLMGR } } },
		{ IDM_DATAVIEW_POPUP, { .hMenuSub { lmbHMENUFromID(m_MenuMain, IDM_HEXCTRL_DATAINTERP) } } },
		{ IDM_DATAVIEW_DATAINTERP, { .uMenuID { IDM_HEXCTRL_DATAINTERP } } },
		{ IDM_DATAVIEW_TEXTCP, { .uMenuID { IDM_HEXCTRL_TEXTCODEPAGE } } },
		{ IDM_APPEAR_POPUP, { .hMenuSub { lmbHMENUFromID(m_MenuMain, IDM_HEXCTRL_APPEAR_CHOOSEFONT) } } },
		{ IDM_APPEAR_CHOOSEFONT, { .uMenuID { IDM_HEXCTRL_APPEAR_CHOOSEFONT } } },
		{ IDM_APPEAR_INCFONT, { .uMenuID { IDM_HEXCTRL_APPEAR_INCFONT } } },
		{ IDM_APPEAR_DECFONT, { .uMenuID { IDM_HEXCTRL_APPEAR_DECFONT } } },
		{ IDM_APPEAR_INCCAPAC, { .uMenuID { IDM_HEXCTRL_APPEAR_INCCAPAC } } },
		{ IDM_APPEAR_DECCAPAC, { .uMenuID { IDM_HEXCTRL_APPEAR_DECCAPAC } } },
		{ IDM_OTHER_POPUP, { .hMenuSub { lmbHMENUFromID(m_MenuMain, IDM_HEXCTRL_OTHER_PRINT) } } },
		{ IDM_OTHER_PRINT, { .uMenuID { IDM_HEXCTRL_OTHER_PRINT } } },
		{ IDM_OTHER_ABOUT, { .uMenuID { IDM_HEXCTRL_OTHER_ABOUT } } }
	};
	m_umapMenuItems = std::move(umapMenuItems);
}

void CHexCtrl::CreatePens() {
	::DeleteObject(m_hPenLinesMain);
	::DeleteObject(m_hPenLinesTempl);
	m_hPenLinesMain = ::CreatePen(PS_SOLID, 1, m_stColors.clrLinesMain);
	m_hPenLinesTempl = ::CreatePen(PS_SOLID, 1, m_stColors.clrLinesTempl);
}

auto CHexCtrl::CreateTextAreaString()const->std::wstring {
	switch (const auto iCP = GetCodepage(); iCP) {
	case -1:
		return L"ASCII";
	case 0:
		return L"UTF-16";
	default:
		return std::format(L"Codepage {}", iCP);
	}
}

bool CHexCtrl::DeleteDataImpl(HEXSPAN hs, bool fRecordUndo) {
	if (!IsDataSetImpl() || hs.ullSize == 0) {
		return false;
	}

	const auto u64DataSize = GetDataSizeImpl();
	if (hs.ullOffset >= u64DataSize || hs.ullSize > (u64DataSize - hs.ullOffset)) {
		ut::DBG_REPORT(L"Delete span is out of data range.");
		return false;
	}

	if (fRecordUndo) {
		MakeUndoDelete(hs);
	}

	const auto optNewSize = m_stData.pHexVirtData->OnHexDeleteData(m_Wnd, hs);
	if (!optNewSize) {
		if (fRecordUndo && !m_vecUndo.empty()) {
			m_vecUndo.pop_back(); //Rollback unapplied undo snapshot.
		}
		return false;
	}

	const auto u64NewSize = *optNewSize;
	if (u64NewSize > 0) {
		const auto u64DelBeg = hs.ullOffset;
		const auto u64DelEnd = hs.ullOffset + hs.ullSize;
		if (m_u64CaretPos >= u64DelEnd) {
			m_u64CaretPos -= hs.ullSize;
		}
		else if (m_u64CaretPos >= u64DelBeg) {
			const auto u64MaxCaret = (IsInsertModeImpl() && IsResizableImpl()) ? u64NewSize : (u64NewSize - 1);
			m_u64CaretPos = (std::min)(u64DelBeg, u64MaxCaret);
		}
	}

	ApplyNewDataSize(u64NewSize);

	return true;
}

bool CHexCtrl::DeleteSelection() {
	if (!IsResizableImpl() || !HasSelection()) {
		return false;
	}

	const auto spnSel = GetSelection();
	//Sort spans in descending order so deleting later offsets does not invalidate earlier ones.
	VecHexSpan vecSorted(spnSel.begin(), spnSel.end());
	std::ranges::sort(vecSorted, std::greater<> { }, &HEXSPAN::ullOffset);

	//Record all spans in one compound UNDO entry before mutating data.
	m_vecRedo.clear();
	const auto u64TotalSize = std::accumulate(vecSorted.begin(), vecSorted.end(), std::uint64_t { 0 },
		[](std::uint64_t u64Sum, const HEXSPAN& hs) { return u64Sum + hs.ullSize; });

	const bool fRecordUndo = (u64TotalSize <= 1024ULL * 1024ULL * 10ULL);
	if (fRecordUndo) {
		if (m_vecUndo.size() >= 512U) {
			m_vecUndo.erase(m_vecUndo.begin(), m_vecUndo.begin() + 64U);
		}
		auto& vecUndo = m_vecUndo.emplace_back();
		try {
			vecUndo.reserve(vecSorted.size());
			for (const auto& hs : vecSorted) {
				auto& undo = vecUndo.emplace_back(UNDO { .eType { UNDO::EType::UNDO_DELETE },
					.u64Offset { hs.ullOffset }, .u64Size { hs.ullSize } });
				undo.vecData.resize(static_cast<std::size_t>(hs.ullSize));
				if (!ReadDataChunked(hs, undo.vecData)) {
					m_vecUndo.clear();
					break;
				}
			}
		}
		catch (const std::bad_alloc&) {
			m_vecUndo.clear();
			m_vecRedo.clear();
		}
	}

	m_Selection.ClearAll();
	for (const auto& hs : vecSorted) {
		if (!DeleteDataImpl(hs, false)) {
			return false;
		}
	}

	return true;
}

void CHexCtrl::DeleteGDIObjects() {
	::DeleteObject(m_hFntMain);
	m_hFntMain = nullptr;
	::DeleteObject(m_hFntInfoBar);
	m_hFntInfoBar = nullptr;
	::DeleteObject(m_hPenLinesMain);
	m_hPenLinesMain = nullptr;
	::DeleteObject(m_hPenLinesTempl);
	m_hPenLinesTempl = nullptr;
}

void CHexCtrl::DrawWindow(HDC hDC)const {
	const auto iScrollH = static_cast<int>(m_ScrollH.GetScrollPos());
	const auto iFirstVertX = s_iFirstVertLinePx - iScrollH;
	const auto iSecondVertX = m_iSecondVertLinePx - iScrollH;
	const auto iThirdVertX = m_iThirdVertLinePx - iScrollH;
	const auto iFourthVertX = m_iFourthVertLinePx - iScrollH;
	GDIUT::CRect rcClient(s_iFirstVertLinePx, s_iFirstHorzLinePx, s_iFirstVertLinePx + m_iWidthClientAreaPx,
		s_iFirstHorzLinePx + m_iHeightClientAreaPx);
	GDIUT::CRect rcOffset(iFirstVertX, s_iFirstHorzLinePx, iSecondVertX, m_iThirdHorzLinePx);
	GDIUT::CRect rcHex(iSecondVertX, s_iFirstHorzLinePx, iThirdVertX, m_iThirdHorzLinePx);
	GDIUT::CRect rcText(iThirdVertX, s_iFirstHorzLinePx, iFourthVertX, m_iThirdHorzLinePx);
	GDIUT::CDC dc(hDC);
	dc.FillSolidRect(rcClient, m_stColors.clrBk);       //Client area bk.
	dc.FillSolidRect(rcOffset, m_stColors.clrBkOffset); //Offset area bk.
	dc.FillSolidRect(rcHex, m_stColors.clrBkHex);       //Hex area bk.
	dc.FillSolidRect(rcText, m_stColors.clrBkText);     //Text area bk.
	dc.SelectObject(m_hPenLinesMain);

	//First horizontal line.
	dc.MoveTo(iFirstVertX, s_iFirstHorzLinePx);
	dc.LineTo(iFourthVertX, s_iFirstHorzLinePx);

	//Second horizontal line.
	dc.MoveTo(iFirstVertX, m_iSecondHorzLinePx);
	dc.LineTo(iFourthVertX, m_iSecondHorzLinePx);

	//Third horizontal line.
	dc.MoveTo(iFirstVertX, m_iThirdHorzLinePx);
	dc.LineTo(iFourthVertX, m_iThirdHorzLinePx);

	//Fourth horizontal line.
	dc.MoveTo(iFirstVertX, m_iFourthHorzLinePx);
	dc.LineTo(iFourthVertX, m_iFourthHorzLinePx);

	//First Vertical line.
	dc.MoveTo(iFirstVertX, s_iFirstHorzLinePx);
	dc.LineTo(iFirstVertX, m_iFourthHorzLinePx);

	//Second Vertical line.
	dc.MoveTo(iSecondVertX, s_iFirstHorzLinePx);
	dc.LineTo(iSecondVertX, m_iThirdHorzLinePx);

	//Third Vertical line.
	dc.MoveTo(iThirdVertX, s_iFirstHorzLinePx);
	dc.LineTo(iThirdVertX, m_iThirdHorzLinePx);

	//Fourth Vertical line.
	dc.MoveTo(iFourthVertX, s_iFirstHorzLinePx);
	dc.LineTo(iFourthVertX, m_iFourthHorzLinePx);

	//«Offset» text.
	GDIUT::CRect rcCaptionOffset(iFirstVertX, s_iFirstHorzLinePx, iSecondVertX,
		m_iSecondHorzLinePx);
	dc.SelectObject(m_hFntMain);
	dc.SetTextColor(m_stColors.clrFontCaption);
	dc.SetBkColor(m_stColors.clrBkOffset);
	dc.DrawTextW(L"Offset", rcCaptionOffset, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

	//Capacity numbers.
	const auto wstrCapacity = CreateCapacityString();
	dc.SetBkColor(m_stColors.clrBkHex);
	::ExtTextOutW(dc, m_iIndentFirstHexChunkXPx - iScrollH, s_iFirstHorzLinePx + m_iIndentCapTextYPx, 0, nullptr,
		wstrCapacity.data(), static_cast<UINT>(wstrCapacity.size()), GetCharsWidthArray());

	//Text area caption.
	dc.SetBkColor(m_stColors.clrBkText);
	auto rcCaptionText = GetRectTextCaption();
	dc.DrawTextW(CreateTextAreaString(), rcCaptionText, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

void CHexCtrl::DrawInfoBar(HDC hDC)const {
	if (!IsDataSetImpl() || !IsInfoBarShown())
		return;

	const auto iScrollH = static_cast<int>(m_ScrollH.GetScrollPos());
	const auto fHex = IsOffsetAsHexImpl();
	const auto iFourthVertX = m_iFourthVertLinePx - iScrollH;
	const auto iClientRight = s_iFirstVertLinePx + m_iWidthClientAreaPx;

	//Default info bar ends at the fourth vertical line.
	GDIUT::CRect rcInfoBar(s_iFirstVertLinePx + 1 - iScrollH, m_iThirdHorzLinePx + 1,
		iFourthVertX, m_iFourthHorzLinePx);
	auto rcInfoBarText = rcInfoBar;
	rcInfoBarText.left = s_iFirstVertLinePx + 5; //Draw the text beginning with a little indent.
	rcInfoBarText.right = iClientRight;          //Allow text to prolong into the client area past the fourth vertical line.

	GDIUT::CDC dc(hDC);
	if (rcInfoBar.right > rcInfoBar.left) {
		dc.FillSolidRect(rcInfoBar, m_stColors.clrBkInfoBar); //Info bar rect.
	}
	const auto fntOld = dc.SelectObject(m_hFntInfoBar);
	const auto penOld = dc.SelectObject(m_hPenLinesMain);
	dc.SetBkColor(m_stColors.clrBkInfoBar);

	//Fill full height [m_iThirdHorzLinePx .. m_iFourthHorzLinePx + 1] past the fourth vertical line
	//so there are no 1px gaps at the top or bottom where DrawWindow's border lines stop.
	const auto lmbExtendBk = [&](int iNewRight) {
		const auto iClampedRight = (std::min)(iNewRight, iClientRight - 1);
		if (iClampedRight > rcInfoBar.right) {
			GDIUT::CRect rcExt((std::max)(rcInfoBar.left, rcInfoBar.right), m_iThirdHorzLinePx,
				iClampedRight, m_iFourthHorzLinePx + 1);
			dc.FillSolidRect(rcExt, m_stColors.clrBkInfoBar);
			dc.MoveTo(rcExt.left, m_iThirdHorzLinePx);
			dc.LineTo(rcExt.right, m_iThirdHorzLinePx);
			dc.MoveTo(rcExt.left, m_iFourthHorzLinePx);
			dc.LineTo(rcExt.right, m_iFourthHorzLinePx);
			rcInfoBar.right = iClampedRight;
		}
		};

	const auto lmbDraw = [&](std::wstring_view wsvParam, std::wstring_view wsvData = { }) {
		if (rcInfoBarText.left >= rcInfoBarText.right) {
			return;
		}

		//Calculate total segment width so background is filled before drawing text.
		const auto iParamWidth = static_cast<int>(wsvParam.size()) * m_sizeFontInfo.cx;
		const auto iDataWidth = static_cast<int>(wsvData.size()) * m_sizeFontInfo.cx;
		lmbExtendBk(rcInfoBarText.left + iParamWidth + iDataWidth + m_sizeFontInfo.cx);

		const auto iPrevLeft = rcInfoBarText.left;
		if (!wsvParam.empty()) {
			dc.SetTextColor(m_stColors.clrFontInfoParam);
			dc.DrawTextW(wsvParam, &rcInfoBarText, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
			rcInfoBarText.left += iParamWidth;
		}
		if (!wsvData.empty() && rcInfoBarText.left < rcInfoBarText.right) {
			dc.SetTextColor(m_stColors.clrFontInfoData);
			dc.DrawTextW(wsvData, &rcInfoBarText, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
			rcInfoBarText.left += iDataWidth;
		}
		rcInfoBarText.left += m_sizeFontInfo.cx; //Additional space to the next segment's left side.

		const auto iVertLineX = rcInfoBarText.left - (m_sizeFontInfo.cx / 2); //Vertical line after current segment.
		if (iVertLineX > iPrevLeft && iVertLineX < rcInfoBarText.right) {
			dc.MoveTo(iVertLineX, rcInfoBarText.top);
			dc.LineTo(iVertLineX, rcInfoBarText.bottom);
		}
		};

	if (m_hib.fCaret) {
		const auto u64CaretPos = MapFlatToVirtual(GetCaretPosImpl()).value_or(GetCaretPosImpl());
		lmbDraw(L"Caret: ", std::vformat(ut::GetLocale(), fHex ? L"0x{:X}" : L"{:L}",
			std::make_wformat_args(u64CaretPos)));
	}

	if (m_hib.fPage && IsPageVisible()) { //Page/Sector.
		const auto u64PagePos = GetPagePosImpl();
		const auto u64PagesCount = GetPagesCountImpl();
		lmbDraw(std::format(L"{}: ", m_wstrPageName), std::vformat(ut::GetLocale(), fHex ? L"0x{:X}/0x{:X}" : L"{:L}/{:L}",
			std::make_wformat_args(u64PagePos, u64PagesCount)));
	}

	if (m_hib.fSelection && HasSelection()) {
		const auto u64SelStart = MapFlatToVirtual(m_Selection.GetFirstOffset()).value_or(m_Selection.GetFirstOffset());
		const auto u64SelSize = m_Selection.GetTotalSize();
		if (u64SelSize == 1) { //In case of just one byte selected.
			lmbDraw(L"Selected: ", std::vformat(ut::GetLocale(), fHex ? L"0x{:X} [0x{:X}]" : L"{:L} [{:L}]",
				std::make_wformat_args(u64SelSize, u64SelStart)));
		}
		else {
			const auto u64SelEnd = MapFlatToVirtual(m_Selection.GetLastOffset()).value_or(m_Selection.GetLastOffset());
			lmbDraw(L"Selected: ", std::vformat(ut::GetLocale(), fHex ? L"0x{:X} [0x{:X}-0x{:X}]" : L"{:L} [{:L}-{:L}]",
				std::make_wformat_args(u64SelSize, u64SelStart, u64SelEnd)));
		}
	}

	if (m_hib.fMutable) {
		if (IsMutableImpl()) {
			if (IsResizableImpl() && m_hib.fInsertMode) {
				lmbDraw(L"RW: ", IsInsertModeImpl() ? L"INS" : L"OVR");
			}
			else {
				lmbDraw(L"RW");
			}
		}
		else {
			lmbDraw(L"RO");
		}
	}

	if (m_hib.fDataSize && rcInfoBarText.left < iClientRight) { //Data size is drawn right side aligned.
		constexpr auto u64BInKB { 1024ULL };            //Bytes in KB.
		constexpr auto u64BInMB { u64BInKB * 1024ULL }; //Bytes in MB.
		constexpr auto u64BInGB { u64BInMB * 1024ULL }; //Bytes in GB.
		const auto u64DataSize = GetDataSizeImpl();

		std::wstring wstrInfoBarDS;
		if (u64DataSize < u64BInKB) {
			wstrInfoBarDS = std::format(L"{}B", u64DataSize);
		}
		else if (u64DataSize < u64BInMB) {
			wstrInfoBarDS = std::format(L"{}KB", u64DataSize / u64BInKB);
		}
		else if (u64DataSize < u64BInGB) {
			wstrInfoBarDS = std::format(L"{:.1f}MB", u64DataSize / static_cast<float>(u64BInMB));
		}
		else { //More than or equal to 1 GB.
			wstrInfoBarDS = std::format(L"{:.1f}GB", u64DataSize / static_cast<double>(u64BInGB));
		}

		const auto iWidthTextDS = static_cast<int>(wstrInfoBarDS.size() * m_sizeFontInfo.cx);
		const auto iPad = m_sizeFontInfo.cx / 2;
		const auto iDefaultStartX = iFourthVertX - iWidthTextDS - iPad;

		//If left segments overlap the default DataSize position, push DataSize to the right.
		const auto iStartX = (std::max)(iDefaultStartX, rcInfoBarText.left - iPad);
		const auto iEndX = iStartX + iWidthTextDS + iPad;

		if (iEndX <= iClientRight) {
			lmbExtendBk(iEndX);
			dc.MoveTo(iStartX, rcInfoBar.top);
			dc.LineTo(iStartX, rcInfoBar.bottom);
			dc.SetTextColor(m_stColors.clrFontInfoParam);
			RECT rcDS { iStartX, rcInfoBar.top, iEndX, rcInfoBar.bottom };
			dc.DrawTextW(wstrInfoBarDS, &rcDS, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
		}
	}

	if (rcInfoBar.right > iFourthVertX) { //Right vertical line if rcInfoBar extends after iFourthVertX.
		dc.MoveTo(rcInfoBar.right, m_iThirdHorzLinePx);
		dc.LineTo(rcInfoBar.right, m_iFourthHorzLinePx + 1);
	}

	dc.SelectObject(penOld);
	dc.SelectObject(fntOld);
}

void CHexCtrl::DrawOffsets(HDC hDC, std::uint64_t u64StartLine, int iLines)const {
	const auto dwCapacity = GetCapacityImpl();
	const auto iScrollH = static_cast<int>(m_ScrollH.GetScrollPos());
	GDIUT::CDC dc(hDC);
	dc.SelectObject(m_hFntMain);
	const auto iX { s_iFirstVertLinePx + GetCharWidthNative() - iScrollH };
	auto iY { m_iStartWorkAreaYPx };
	COLORREF clrBkLast { CLR_INVALID };
	COLORREF clrTextLast { CLR_INVALID };

	for (auto itLine = 0; itLine < iLines; ++itLine) {
		const auto u64LineOffset = (u64StartLine + itLine) * dwCapacity;

		//Drawing offset with bk color depending on the selection range.
		const bool fSelected = m_Selection.HitTestRange({ u64LineOffset, dwCapacity });
		const auto clrBk = fSelected ? m_stColors.clrBkSel : m_stColors.clrBkOffset;
		const auto clrText = fSelected ? m_stColors.clrFontSel : m_stColors.clrFontOffset;

		if (clrBk != clrBkLast) {
			dc.SetBkColor(clrBk);
			clrBkLast = clrBk;
		}
		if (clrText != clrTextLast) {
			dc.SetTextColor(clrText);
			clrTextLast = clrText;
		}

		//Left column offset printing (00000000...0000FFFF).
		const auto wstrOffset = OffsetToWstr(u64LineOffset);
		::ExtTextOutW(dc, iX, iY, 0, nullptr, wstrOffset.data(), static_cast<UINT>(wstrOffset.size()), nullptr);
		iY += m_sizeFontMain.cy;
	}
}

void CHexCtrl::DrawHexText(HDC hDC, std::uint64_t u64StartLine, int iLines, std::wstring_view wsvHex, std::wstring_view wsvText)const {
	if (wsvText.empty())
		return;

	const auto dwCapacity = GetCapacityImpl();
	const auto pCharsWidth = GetCharsWidthArray();
	const auto u64StartOffset = u64StartLine * dwCapacity;
	const auto rcTextClip = GetRectTextClipArea();
	std::size_t uzIndexToPrint { 0 };
	HEXCOLOR clrMain { .clrBk { m_stColors.clrBkHex }, .clrText { m_stColors.clrFontHex } };
	GDIUT::CDC dc(hDC);
	dc.SelectObject(m_hFntMain);
	COLORREF clrBkLast { CLR_INVALID };
	COLORREF clrTextLast { CLR_INVALID };
	std::wstring wstrHex;
	std::wstring wstrText;
	wstrHex.reserve(dwCapacity * 3);
	wstrText.reserve(dwCapacity);

	const auto lmbSetColors = [&](const HEXCOLOR& clr) {
		if (clr.clrText != clrTextLast) {
			dc.SetTextColor(clr.clrText);
			clrTextLast = clr.clrText;
		}
		if (clr.clrBk != clrBkLast) {
			dc.SetBkColor(clr.clrBk);
			clrBkLast = clr.clrBk;
		}
		};

	for (auto itLine = 0; itLine < iLines; ++itLine) {
		wstrHex.clear();
		wstrText.clear();
		int iHexPosToPrintX { };
		int iTextPosToPrintX { };
		bool fRecalcPosition { true };
		const auto iPosToPrintY = m_iStartWorkAreaYPx + (m_sizeFontMain.cy * itLine);
		HEXCOLOR clrHexPrev; //Previous hex chunk color.
		HEXCOLOR clrTextPrev { .clrBk { m_stColors.clrBkText }, .clrText { m_stColors.clrFontText } }; //Previous text area color.
		HEXCOLOR clrTextCurr { clrTextPrev };

		const auto lmbDraw = [&]() {
			if (wstrHex.empty()) {
				return;
			}

			lmbSetColors(clrHexPrev);
			::ExtTextOutW(dc, iHexPosToPrintX, iPosToPrintY, 0, nullptr,
				wstrHex.data(), static_cast<UINT>(wstrHex.size()), pCharsWidth);
			lmbSetColors(clrTextPrev);
			::ExtTextOutW(dc, iTextPosToPrintX, iPosToPrintY, ETO_CLIPPED, &rcTextClip,
				wstrText.data(), static_cast<UINT>(wstrText.size()), pCharsWidth);
			wstrHex.clear();
			wstrText.clear();
			};

		//Main loop for printing Hex chunks and Text chars.
		for (auto itChunk { 0U }; itChunk < dwCapacity && uzIndexToPrint < wsvText.size(); ++itChunk, ++uzIndexToPrint) {
			const auto u64OffsetCurr = u64StartOffset + uzIndexToPrint;
			if (m_stData.pHexVirtColors != nullptr) {
				if (const auto optClr = m_stData.pHexVirtColors->OnHexGetColor(m_Wnd, u64OffsetCurr); optClr) {
					clrMain.clrBk = (optClr->clrBk != CLR_INVALID) ? optClr->clrBk : m_stColors.clrBkHex;
					clrMain.clrText = (optClr->clrText != CLR_INVALID) ? optClr->clrText : m_stColors.clrFontHex;
					clrTextCurr.clrBk = (optClr->clrBk != CLR_INVALID) ? optClr->clrBk : m_stColors.clrBkText;
					clrTextCurr.clrText = (optClr->clrText != CLR_INVALID) ? optClr->clrText : m_stColors.clrFontText;
				}
				else {
					clrMain = { .clrBk { m_stColors.clrBkHex }, .clrText { m_stColors.clrFontHex } };
					clrTextCurr = { .clrBk { m_stColors.clrBkText }, .clrText { m_stColors.clrFontText } };
				}
			}

			if (clrHexPrev != clrMain || clrTextPrev != clrTextCurr) { //If it's a different color.
				lmbDraw();
				fRecalcPosition = true;
				clrHexPrev = clrMain;
				clrTextPrev = clrTextCurr;
			}

			if (fRecalcPosition) {
				iHexPosToPrintX = CalcHexAreaPosX(u64OffsetCurr);
				iTextPosToPrintX = CalcTextAreaPosX(u64OffsetCurr);
				fRecalcPosition = false;
			}

			AddHexSpaces(wstrHex, itChunk);
			wstrHex += wsvHex[uzIndexToPrint * 2];
			wstrHex += wsvHex[(uzIndexToPrint * 2) + 1];
			wstrText += wsvText[uzIndexToPrint];
		}

		lmbDraw();
	}
}

void CHexCtrl::DrawTemplates(HDC hDC, std::uint64_t u64StartLine, int iLines, std::wstring_view wsvHex, std::wstring_view wsvText)const {
	if (!m_DlgTemplMgr.HasApplied())
		return;

	const auto dwCapacity = GetCapacityImpl();
	const auto pCharsWidth = GetCharsWidthArray();
	const auto iCharWidthExtras = GetCharWidthExtras();
	const auto u64StartOffset = u64StartLine * dwCapacity;
	const auto rcTextClip = GetRectTextClipArea();
	std::size_t uzIndexToPrint { };
	PCHEXTEMPLFIELD pFieldPrev { };
	COLORREF clrBkLast { CLR_INVALID };
	COLORREF clrTextLast { CLR_INVALID };
	std::wstring wstrHex;
	std::wstring wstrText;
	wstrHex.reserve(dwCapacity * 3);
	wstrText.reserve(dwCapacity);
	GDIUT::CDC dc(hDC);
	dc.SelectObject(m_hFntMain);
	const auto penOld = dc.SelectObject(m_hPenLinesTempl);

	for (auto itLine = 0; itLine < iLines; ++itLine) {
		wstrHex.clear();
		wstrText.clear();

		int iFieldHexPosToPrintX { };
		int iFieldTextPosToPrintX { };
		bool fRecalcPosition { true };
		bool fPrintLeftVertLine { true };
		const auto iPosToPrintY = m_iStartWorkAreaYPx + (m_sizeFontMain.cy * itLine);

		const auto lmbDraw = [&](bool fPrintRightVertLine = true) {
			if (wstrHex.empty())
				return;

			assert(pFieldPrev != nullptr);
			if (pFieldPrev->stClr.clrText != clrTextLast) {
				dc.SetTextColor(pFieldPrev->stClr.clrText);
				clrTextLast = pFieldPrev->stClr.clrText;
			}
			if (pFieldPrev->stClr.clrBk != clrBkLast) {
				dc.SetBkColor(pFieldPrev->stClr.clrBk);
				clrBkLast = pFieldPrev->stClr.clrBk;
			}

			const auto uHexLen = static_cast<UINT>(wstrHex.size());
			const auto uTextLen = static_cast<UINT>(wstrText.size());
			::ExtTextOutW(dc, iFieldHexPosToPrintX, iPosToPrintY, 0, nullptr, wstrHex.data(), uHexLen, pCharsWidth);
			const GDIUT::CRect rcRunClip(std::max<LONG>(rcTextClip.left, iFieldTextPosToPrintX), iPosToPrintY,
				std::min<LONG>(rcTextClip.right, iFieldTextPosToPrintX + (static_cast<int>(uTextLen) * iCharWidthExtras)),
				iPosToPrintY + m_sizeFontMain.cy);
			::ExtTextOutW(dc, iFieldTextPosToPrintX, iPosToPrintY, ETO_OPAQUE | ETO_CLIPPED, &rcRunClip, wstrText.data(), uTextLen, pCharsWidth);

			//Hex area lines.
			constexpr auto iIndentBefore = 2; //Little indent before hex line start.
			constexpr auto iIndentAfter = 1;  //Little indent after hex line end.
			const auto iLeftCoordHexLine = iFieldHexPosToPrintX - iIndentBefore;
			const auto iTopCoordHexLine = iPosToPrintY;
			const auto iRightCoordHexLine = iFieldHexPosToPrintX + (static_cast<int>(uHexLen) * iCharWidthExtras) + iIndentAfter;
			const auto iBottomCoordHexLine = iPosToPrintY + m_sizeFontMain.cy;
			dc.MoveTo(iLeftCoordHexLine, iTopCoordHexLine);
			dc.LineTo(iRightCoordHexLine, iTopCoordHexLine);    //Top horizontal hex line.
			dc.MoveTo(iLeftCoordHexLine, iBottomCoordHexLine);
			dc.LineTo(iRightCoordHexLine, iBottomCoordHexLine); //Bottom horizontal hex line.

			//Text area lines.
			const auto iLeftCoordTextLine = iFieldTextPosToPrintX;
			const auto iTopCoordTextLine = iPosToPrintY;
			const auto iRightCoordTextLine = iFieldTextPosToPrintX + (static_cast<int>(uTextLen) * iCharWidthExtras);
			const auto iBottomCoordTextLine = iPosToPrintY + m_sizeFontMain.cy;
			dc.MoveTo(iLeftCoordTextLine, iTopCoordTextLine);
			dc.LineTo(iRightCoordTextLine, iTopCoordTextLine);    //Top horizontal text line.
			dc.MoveTo(iLeftCoordTextLine, iBottomCoordTextLine);
			dc.LineTo(iRightCoordTextLine, iBottomCoordTextLine); //Bottom horizontal text line.

			if (fPrintLeftVertLine) {
				dc.MoveTo(iLeftCoordHexLine, iTopCoordHexLine);
				dc.LineTo(iLeftCoordHexLine, iBottomCoordHexLine);
				dc.MoveTo(iLeftCoordTextLine, iTopCoordTextLine);
				dc.LineTo(iLeftCoordTextLine, iBottomCoordTextLine);
			}

			if (fPrintRightVertLine) { //Right vertical field's line.
				dc.MoveTo(iRightCoordHexLine, iTopCoordHexLine);
				dc.LineTo(iRightCoordHexLine, iBottomCoordHexLine);
				dc.MoveTo(iRightCoordTextLine, iTopCoordTextLine);
				dc.LineTo(iRightCoordTextLine, iBottomCoordTextLine);
			}

			wstrHex.clear();
			wstrText.clear();
			fPrintLeftVertLine = true;
			};

		//Main loop for printing Hex chunks and Text chars.
		for (auto itChunk { 0U }; itChunk < dwCapacity && uzIndexToPrint < wsvText.size(); ++itChunk, ++uzIndexToPrint) {
			const auto u64OffsetCurr = u64StartOffset + uzIndexToPrint;
			if (const auto pFieldCurr = m_DlgTemplMgr.HitTest(u64OffsetCurr); pFieldCurr != nullptr) {
				if (itChunk == 0) {
					//This additional HitTest is needed for a case when the template field actually 
					//started on an earlier row above the view. Otherwise, a left vertical line will 
					//always be drawn at zero row, even if that field is a continuation of a previous row field.
					if (pFieldCurr == pFieldPrev || (itLine == 0 && (u64StartOffset > 0)
						&& m_DlgTemplMgr.HitTest(u64StartOffset - 1) == pFieldCurr)) {
						fPrintLeftVertLine = false;
					}
				}

				//If it's a nested field.
				if (pFieldPrev != nullptr && pFieldPrev != pFieldCurr) {
					lmbDraw();
					fRecalcPosition = true;
				}

				pFieldPrev = pFieldCurr;

				if (fRecalcPosition) {
					iFieldHexPosToPrintX = CalcHexAreaPosX(u64OffsetCurr);
					iFieldTextPosToPrintX = CalcTextAreaPosX(u64OffsetCurr);
					fRecalcPosition = false;
				}

				AddHexSpaces(wstrHex, itChunk);
				wstrHex += wsvHex[uzIndexToPrint * 2];
				wstrHex += wsvHex[(uzIndexToPrint * 2) + 1];
				wstrText += wsvText[uzIndexToPrint];
			}
			else if (pFieldPrev != nullptr) {
				lmbDraw();
				fRecalcPosition = true;
				pFieldPrev = nullptr;
			}
		}

		const auto fContinuesNextRow = (pFieldPrev != nullptr) && (u64StartOffset + uzIndexToPrint < GetDataSizeImpl())
			&& (m_DlgTemplMgr.HitTest(u64StartOffset + uzIndexToPrint) == pFieldPrev);
		lmbDraw(!fContinuesNextRow);
		if (!fContinuesNextRow) {
			pFieldPrev = nullptr;
		}
	}

	dc.SelectObject(penOld);
}

void CHexCtrl::DrawBookmarks(HDC hDC, std::uint64_t u64StartLine, int iLines, std::wstring_view wsvHex, std::wstring_view wsvText)const {
	if (!m_DlgBkmMgr.HasBookmarks())
		return;

	const auto dwCapacity = GetCapacityImpl();
	const auto pCharsWidth = GetCharsWidthArray();
	const auto iCharWidthExtras = GetCharWidthExtras();
	const auto u64StartOffset = u64StartLine * dwCapacity;
	const auto rcTextClip = GetRectTextClipArea();
	std::size_t uzIndexToPrint { };
	std::wstring wstrHex;
	std::wstring wstrText;
	wstrHex.reserve(dwCapacity * 3);
	wstrText.reserve(dwCapacity);

	GDIUT::CDC dc(hDC);
	dc.SelectObject(m_hFntMain);
	COLORREF clrBkLast { CLR_INVALID };
	COLORREF clrTextLast { CLR_INVALID };

	for (auto itLine = 0; itLine < iLines; ++itLine) {
		wstrHex.clear();
		wstrText.clear();
		int iBkmHexPosToPrintX { };
		int iBkmTextPosToPrintX { };
		bool fRecalcPosition { true };
		PCHEXBKM pBkmPrev { };
		const auto iPosToPrintY = m_iStartWorkAreaYPx + (m_sizeFontMain.cy * itLine);

		const auto lmbDraw = [&]() {
			if (wstrHex.empty())
				return;

			assert(pBkmPrev != nullptr);
			if (pBkmPrev->stClr.clrText != clrTextLast) {
				dc.SetTextColor(pBkmPrev->stClr.clrText);
				clrTextLast = pBkmPrev->stClr.clrText;
			}
			if (pBkmPrev->stClr.clrBk != clrBkLast) {
				dc.SetBkColor(pBkmPrev->stClr.clrBk);
				clrBkLast = pBkmPrev->stClr.clrBk;
			}

			::ExtTextOutW(dc, iBkmHexPosToPrintX, iPosToPrintY, 0, nullptr,
				wstrHex.data(), static_cast<UINT>(wstrHex.size()), pCharsWidth);
			const GDIUT::CRect rcRunClip(std::max<LONG>(rcTextClip.left, iBkmTextPosToPrintX), iPosToPrintY,
				std::min<LONG>(rcTextClip.right, iBkmTextPosToPrintX + (static_cast<int>(wstrText.size()) * iCharWidthExtras)),
				iPosToPrintY + m_sizeFontMain.cy);
			::ExtTextOutW(dc, iBkmTextPosToPrintX, iPosToPrintY, ETO_OPAQUE | ETO_CLIPPED, &rcRunClip,
				wstrText.data(), static_cast<UINT>(wstrText.size()), pCharsWidth);
			wstrHex.clear();
			wstrText.clear();
			};

		for (auto itChunk { 0U }; itChunk < dwCapacity && uzIndexToPrint < wsvText.size(); ++itChunk, ++uzIndexToPrint) {
			const auto u64OffsetCurr = u64StartOffset + uzIndexToPrint;
			if (const auto pBkmCurr = m_DlgBkmMgr.HitTest(u64OffsetCurr); pBkmCurr != nullptr) {
				if (pBkmPrev != nullptr && pBkmPrev != pBkmCurr) {
					lmbDraw();
					fRecalcPosition = true;
				}

				pBkmPrev = pBkmCurr;

				if (fRecalcPosition) {
					iBkmHexPosToPrintX = CalcHexAreaPosX(u64OffsetCurr);
					iBkmTextPosToPrintX = CalcTextAreaPosX(u64OffsetCurr);
					fRecalcPosition = false;
				}

				AddHexSpaces(wstrHex, itChunk);
				wstrHex += wsvHex[uzIndexToPrint * 2];
				wstrHex += wsvHex[(uzIndexToPrint * 2) + 1];
				wstrText += wsvText[uzIndexToPrint];
			}
			else if (pBkmPrev != nullptr) {
				lmbDraw();
				fRecalcPosition = true;
				pBkmPrev = nullptr;
			}
		}

		lmbDraw();
	}
}

void CHexCtrl::DrawSelection(HDC hDC, std::uint64_t u64StartLine, int iLines, std::wstring_view wsvHex, std::wstring_view wsvText)const {
	if (!HasSelection() || wsvText.empty())
		return;

	const auto dwCapacity = GetCapacityImpl();
	const auto u64StartOffset = u64StartLine * dwCapacity;
	if (!m_Selection.HitTestRange({ u64StartOffset, wsvText.size() }))
		return;

	const auto pCharsWidth = GetCharsWidthArray();
	const auto iCharWidthExtras = GetCharWidthExtras();
	const auto rcTextClip = GetRectTextClipArea();
	std::size_t uzIndexToPrint { };
	std::wstring wstrHex; //Selected Hex and Text strings to print.
	std::wstring wstrText;
	wstrHex.reserve(dwCapacity * 3);
	wstrText.reserve(dwCapacity);

	GDIUT::CDC dc(hDC);
	dc.SelectObject(m_hFntMain);
	dc.SetTextColor(m_stColors.clrFontSel);
	dc.SetBkColor(m_stColors.clrBkSel);

	for (auto itLine = 0; itLine < iLines; ++itLine) {
		wstrHex.clear();
		wstrText.clear();
		int iSelHexPosToPrintX { };
		int iSelTextPosToPrintX { };
		bool fRecalcPosition { true };
		const auto iPosToPrintY = m_iStartWorkAreaYPx + (m_sizeFontMain.cy * itLine);

		const auto lmbDraw = [&]() {
			if (wstrHex.empty())
				return;

			::ExtTextOutW(dc, iSelHexPosToPrintX, iPosToPrintY, 0, nullptr,
				wstrHex.data(), static_cast<UINT>(wstrHex.size()), pCharsWidth); //Hex selection printing.
			const GDIUT::CRect rcRunClip(std::max<LONG>(rcTextClip.left, iSelTextPosToPrintX), iPosToPrintY,
				std::min<LONG>(rcTextClip.right, iSelTextPosToPrintX + (static_cast<int>(wstrText.size()) * iCharWidthExtras)),
				iPosToPrintY + m_sizeFontMain.cy);
			::ExtTextOutW(dc, iSelTextPosToPrintX, iPosToPrintY, ETO_OPAQUE | ETO_CLIPPED, &rcRunClip,
				wstrText.data(), static_cast<UINT>(wstrText.size()), pCharsWidth); //Text selection printing.
			wstrHex.clear();
			wstrText.clear();
			};

		//Main loop for printing Hex chunks and Text chars.
		for (auto itChunk { 0U }; itChunk < dwCapacity && uzIndexToPrint < wsvText.size(); ++itChunk, ++uzIndexToPrint) {
			const auto u64OffsetCurr = u64StartOffset + uzIndexToPrint;
			if (m_Selection.HitTest(u64OffsetCurr)) {
				if (fRecalcPosition) {
					iSelHexPosToPrintX = CalcHexAreaPosX(u64OffsetCurr);
					iSelTextPosToPrintX = CalcTextAreaPosX(u64OffsetCurr);
					fRecalcPosition = false;
				}

				AddHexSpaces(wstrHex, itChunk);
				wstrHex += wsvHex[uzIndexToPrint * 2];
				wstrHex += wsvHex[(uzIndexToPrint * 2) + 1];
				wstrText += wsvText[uzIndexToPrint];
			}
			else if (!wstrHex.empty()) {
				//There can be multiple selections in one line.
				lmbDraw();
				fRecalcPosition = true;
			}
		}

		lmbDraw();
	}
}

void CHexCtrl::DrawSelHighlight(HDC hDC, std::uint64_t u64StartLine, int iLines, std::wstring_view wsvHex, std::wstring_view wsvText)const {
	if (!m_Selection.HasSelHighlight() || wsvText.empty())
		return;

	const auto dwCapacity = GetCapacityImpl();
	const auto pCharsWidth = GetCharsWidthArray();
	const auto iCharWidthExtras = GetCharWidthExtras();
	const auto u64StartOffset = u64StartLine * dwCapacity;
	const auto rcTextClip = GetRectTextClipArea();
	std::size_t uzIndexToPrint { };
	std::wstring wstrHex; //Selected Hex and Text strings to print.
	std::wstring wstrText;
	wstrHex.reserve(dwCapacity * 3);
	wstrText.reserve(dwCapacity);

	//Colors are the inverted selection colors.
	GDIUT::CDC dc(hDC);
	dc.SelectObject(m_hFntMain);
	dc.SetTextColor(m_stColors.clrBkSel);
	dc.SetBkColor(m_stColors.clrFontSel);

	for (auto itLine = 0; itLine < iLines; ++itLine) {
		wstrHex.clear();
		wstrText.clear();
		int iSelHexPosToPrintX { };
		int iSelTextPosToPrintX { };
		bool fRecalcPosition { true };
		const auto iPosToPrintY = m_iStartWorkAreaYPx + (m_sizeFontMain.cy * itLine);

		const auto lmbDraw = [&]() {
			if (wstrHex.empty())
				return;

			::ExtTextOutW(dc, iSelHexPosToPrintX, iPosToPrintY, 0, nullptr,
				wstrHex.data(), static_cast<UINT>(wstrHex.size()), pCharsWidth); //Hex selection highlight printing.
			const GDIUT::CRect rcRunClip(std::max<LONG>(rcTextClip.left, iSelTextPosToPrintX), iPosToPrintY,
				std::min<LONG>(rcTextClip.right, iSelTextPosToPrintX + (static_cast<int>(wstrText.size()) * iCharWidthExtras)),
				iPosToPrintY + m_sizeFontMain.cy);
			::ExtTextOutW(dc, iSelTextPosToPrintX, iPosToPrintY, ETO_OPAQUE | ETO_CLIPPED, &rcRunClip,
				wstrText.data(), static_cast<UINT>(wstrText.size()), pCharsWidth); //Text selection highlight printing.
			wstrHex.clear();
			wstrText.clear();
			};

		//Main loop for printing Hex chunks and Text chars.
		for (auto itChunk { 0U }; itChunk < dwCapacity && uzIndexToPrint < wsvText.size(); ++itChunk, ++uzIndexToPrint) {
			const auto u64OffsetCurr = u64StartOffset + uzIndexToPrint;
			if (m_Selection.HitTestHighlight(u64OffsetCurr)) {
				if (fRecalcPosition) {
					iSelHexPosToPrintX = CalcHexAreaPosX(u64OffsetCurr);
					iSelTextPosToPrintX = CalcTextAreaPosX(u64OffsetCurr);
					fRecalcPosition = false;
				}

				AddHexSpaces(wstrHex, itChunk);
				wstrHex += wsvHex[uzIndexToPrint * 2];
				wstrHex += wsvHex[(uzIndexToPrint * 2) + 1];
				wstrText += wsvText[uzIndexToPrint];
			}
			else if (!wstrHex.empty()) {
				//There can be multiple selection highlights in one line.
				lmbDraw();
				fRecalcPosition = true;
			}
		}

		lmbDraw();
	}
}

void CHexCtrl::DrawCaret(HDC hDC, std::uint64_t u64StartLine, int iLines, std::wstring_view wsvHex, std::wstring_view wsvText)const {
	const auto u64CaretPos = GetCaretPosImpl();
	const auto u64DataSize = GetDataSizeImpl();
	const bool fInsertCaret = IsInsertModeImpl() && IsResizableImpl();
	if (wsvHex.empty() && !(fInsertCaret && u64CaretPos == u64DataSize))
		return;

	const auto dwCapacity = GetCapacityImpl();
	const auto u64FirstVisibleOffset = u64StartLine * dwCapacity;
	const auto u64MaxVisibleOffset = fInsertCaret ? u64DataSize : (u64DataSize - 1);
	const auto u64LastVisibleOffset = (std::min)((u64StartLine + iLines) * dwCapacity - 1, u64MaxVisibleOffset);

	//Check if caret is within the drawing range.
	if (u64CaretPos < u64FirstVisibleOffset || u64CaretPos > u64LastVisibleOffset) {
		return;
	}

	auto iCaretHexPosX = CalcHexAreaPosX(u64CaretPos);
	if (!m_fCaretHigh) {
		iCaretHexPosX += GetCharWidthExtras();
	}
	const auto iCaretTextPosX = CalcTextAreaPosX(u64CaretPos);
	const auto iCaretLine = static_cast<int>((u64CaretPos / dwCapacity) - u64StartLine);
	const auto iCaretClientPosY = m_iStartWorkAreaYPx + (iCaretLine * m_sizeFontMain.cy);
	const auto clrBkCaret = m_Selection.HitTest(u64CaretPos) ? m_stColors.clrBkCaretSel : m_stColors.clrBkCaret;
	const auto rcTextClip = GetRectTextClipArea();
	GDIUT::CDC dc(hDC);

	if (fInsertCaret) {
		//In Insert (INS) mode, draw a vertical insertion bar on the left edge of the active nibble/char.
		constexpr int iCaretBarWidth { 2 };
		const GDIUT::CRect rcBarHex(iCaretHexPosX, iCaretClientPosY,
			iCaretHexPosX + iCaretBarWidth, iCaretClientPosY + m_sizeFontMain.cy);
		dc.FillSolidRect(rcBarHex, clrBkCaret);

		if (iCaretTextPosX >= rcTextClip.left && iCaretTextPosX < rcTextClip.right) {
			const GDIUT::CRect rcBarText(iCaretTextPosX, iCaretClientPosY,
				(std::min)(static_cast<LONG>(iCaretTextPosX + iCaretBarWidth), rcTextClip.right),
				iCaretClientPosY + m_sizeFontMain.cy);
			dc.FillSolidRect(rcBarText, clrBkCaret);
		}
		return;
	}

	const auto uzIndexToPrint = static_cast<std::size_t>(u64CaretPos - u64FirstVisibleOffset);
	const auto wchCaretHex = m_fCaretHigh ? wsvHex[uzIndexToPrint * 2] : wsvHex[(uzIndexToPrint * 2) + 1];
	const auto pCharsWidth = GetCharsWidthArray();
	const auto iCharWidthExtras = GetCharWidthExtras();
	const GDIUT::CRect rcRunClip(std::max<LONG>(rcTextClip.left, iCaretTextPosX), iCaretClientPosY,
		std::min<LONG>(rcTextClip.right, iCaretTextPosX + iCharWidthExtras), iCaretClientPosY + m_sizeFontMain.cy);
	dc.SelectObject(m_hFntMain);
	dc.SetTextColor(m_stColors.clrFontCaret);
	dc.SetBkColor(clrBkCaret);
	::ExtTextOutW(dc, iCaretHexPosX, iCaretClientPosY, 0, nullptr, &wchCaretHex, 1, pCharsWidth); //Hex caret printing.
	::ExtTextOutW(dc, iCaretTextPosX, iCaretClientPosY, ETO_OPAQUE | ETO_CLIPPED, &rcRunClip, &wsvText[uzIndexToPrint], 1, pCharsWidth); //Text caret printing.
}

void CHexCtrl::DrawDataInterp(HDC hDC, std::uint64_t u64StartLine, int iLines, std::wstring_view wsvHex, std::wstring_view wsvText)const {
	if (!m_DlgDataInterp.HasHighlight() || wsvText.empty())
		return;

	const auto dwHglSize = m_DlgDataInterp.GetHighlightSize();
	const auto ullCaretPos = GetCaretPosImpl();
	const auto ullHglEnd = ullCaretPos + dwHglSize;
	if (ullHglEnd > GetDataSizeImpl())
		return;

	const auto dwCapacity = GetCapacityImpl();
	const auto u64StartOffset = u64StartLine * dwCapacity;
	const auto ullViewEnd = u64StartOffset + wsvText.size();

	//Early out if the highlight range is completely outside the visible viewport.
	if (ullHglEnd <= u64StartOffset || ullCaretPos >= ullViewEnd)
		return;

	const auto pCharsWidth = GetCharsWidthArray();
	const auto iCharWidthExtras = GetCharWidthExtras();
	const auto rcTextClip = GetRectTextClipArea();
	std::size_t uzIndexToPrint { };
	std::wstring wstrHex; //Data Interpreter Hex and Text strings to print.
	std::wstring wstrText;
	wstrHex.reserve(dwCapacity * 3);
	wstrText.reserve(dwCapacity);

	GDIUT::CDC dc(hDC);
	dc.SelectObject(m_hFntMain);
	dc.SetTextColor(m_stColors.clrFontDataInterp);
	dc.SetBkColor(m_stColors.clrBkDataInterp);

	for (auto itLine = 0; itLine < iLines; ++itLine) {
		wstrHex.clear();
		wstrText.clear();
		int iDataInterpHexPosToPrintX { }; //Data Interpreter X coords.
		int iDataInterpTextPosToPrintX { };
		bool fRecalcPosition { true };
		const auto iPosToPrintY = m_iStartWorkAreaYPx + (m_sizeFontMain.cy * itLine);

		//Main loop for printing Hex chunks and Text chars.
		for (auto itChunk { 0U }; itChunk < dwCapacity && uzIndexToPrint < wsvText.size(); ++itChunk, ++uzIndexToPrint) {
			const auto u64OffsetCurr = u64StartOffset + uzIndexToPrint;
			if (u64OffsetCurr >= ullCaretPos && u64OffsetCurr < ullHglEnd) {
				if (fRecalcPosition) {
					iDataInterpHexPosToPrintX = CalcHexAreaPosX(u64OffsetCurr);
					iDataInterpTextPosToPrintX = CalcTextAreaPosX(u64OffsetCurr);
					fRecalcPosition = false;
				}

				AddHexSpaces(wstrHex, itChunk);
				wstrHex += wsvHex[uzIndexToPrint * 2];
				wstrHex += wsvHex[(uzIndexToPrint * 2) + 1];
				wstrText += wsvText[uzIndexToPrint];
			}
		}

		if (!wstrHex.empty()) {
			::ExtTextOutW(dc, iDataInterpHexPosToPrintX, iPosToPrintY, 0, nullptr,
				wstrHex.data(), static_cast<UINT>(wstrHex.size()), pCharsWidth); //Hex Data Interpreter printing.
			const GDIUT::CRect rcRunClip(std::max<LONG>(rcTextClip.left, iDataInterpTextPosToPrintX), iPosToPrintY,
				std::min<LONG>(rcTextClip.right, iDataInterpTextPosToPrintX + (static_cast<int>(wstrText.size()) * iCharWidthExtras)),
				iPosToPrintY + m_sizeFontMain.cy);
			::ExtTextOutW(dc, iDataInterpTextPosToPrintX, iPosToPrintY, ETO_OPAQUE | ETO_CLIPPED, &rcRunClip,
				wstrText.data(), static_cast<UINT>(wstrText.size()), pCharsWidth); //Text Data Interpreter printing.
		}

		if ((u64StartOffset + uzIndexToPrint) >= ullHglEnd)
			break; //Finished drawing the entire contiguous highlight.
	}
}

void CHexCtrl::DrawPageLines(HDC hDC, std::uint64_t u64StartLine, int iLines)const {
	if (!IsPageVisible())
		return;

	GDIUT::CDC dc(hDC);
	HPEN penOld { nullptr };

	//Loop for printing page lines.
	for (auto itLine = 1; itLine < iLines; ++itLine) { //Explicitly skip zero line (itLine==0).
		if (((u64StartLine + itLine) * GetCapacityImpl()) % GetPageSizeImpl() == 0) {
			if (penOld == nullptr) {
				penOld = static_cast<HPEN>(dc.SelectObject(m_hPenLinesMain));
			}
			const auto iPosToPrintY = m_iStartWorkAreaYPx + (m_sizeFontMain.cy * itLine);
			dc.MoveTo(s_iFirstVertLinePx, iPosToPrintY);
			dc.LineTo(m_iFourthVertLinePx, iPosToPrintY);
		}
	}

	if (penOld != nullptr) {
		dc.SelectObject(penOld);
	}
}

void CHexCtrl::FillWithZeros() {
	if (!IsDataSetImpl() || !HasSelection())
		return;

	std::byte byteZero { 0 };
	const auto spnSel = GetSelection();
	ModifyData({ .eModifyMode { EHexModifyMode::MODIFY_REPEAT }, .spnOperData { &byteZero, sizeof(byteZero) },
		.vecSpan { VecHexSpan(spnSel.begin(), spnSel.end()) } });
	RedrawImpl();
}

auto CHexCtrl::FontPointsFromScaledPixels(long iSizePixels)const->float {
	return GDIUT::FontPointsFromPixels(iSizePixels) / GetDPIScale();
}

auto CHexCtrl::FontScaledPixelsFromPoints(float flSizePoints)const->long {
	return std::lround(GDIUT::FontPixelsFromPoints(flSizePoints) * GetDPIScale());
}

void CHexCtrl::FontSizeIncDec(bool fInc) {
	const auto flFontSizePoints = FontPointsFromScaledPixels(GetFontSizeInPixels(true)) + (fInc ? 1 : -1);
	SetFontSizeInPoints(flFontSizePoints, true);
}

auto CHexCtrl::GetBottomLine()const->std::uint64_t {
	if (!IsDataSetImpl())
		return { };

	const auto u64DataSize = GetDataSizeImpl();
	if (u64DataSize == 0) {
		return 0;
	}

	const auto u32Capacity = GetCapacityImpl();
	const bool fExtraAppendLine = IsInsertModeImpl() && IsResizableImpl() && ((u64DataSize % u32Capacity) == 0);
	const auto u64LastDataLine = (u64DataSize / u32Capacity) - (((u64DataSize % u32Capacity) == 0 && !fExtraAppendLine) ? 1 : 0);

	auto u64LineBottom = GetTopLine();
	if (const auto iLines = m_iHeightWorkAreaPx / m_sizeFontMain.cy; iLines > 0) {
		u64LineBottom += iLines - 1;
	}

	return (std::min)(u64LineBottom, u64LastDataLine);
}

auto CHexCtrl::GetCapacityImpl()const->std::uint32_t {
	return m_u32Capacity;
}

auto CHexCtrl::GetCaretPosImpl()const->std::uint64_t {
	return m_u64CaretPos;
}

auto CHexCtrl::GetCharsWidthArray()const->const int* {
	return m_vecCharsWidth.data();
}

auto CHexCtrl::GetCharWidthExtras()const->int {
	return GetCharWidthNative() + m_u32CharsExtraSpace;
}

auto CHexCtrl::GetCharWidthNative()const->int {
	return m_sizeFontMain.cx;
}

auto CHexCtrl::GetCommandFromKey(UINT uKey, bool fCtrl, bool fShift, bool fAlt)const->std::optional<EHexCmd> {
	if (const auto it = std::find_if(m_vecKeyBind.begin(), m_vecKeyBind.end(), [=](const KEYBIND& kb) {
		return kb.fCtrl == fCtrl && kb.fShift == fShift && kb.fAlt == fAlt && kb.uKey == uKey; });
		it != m_vecKeyBind.end()) {
		return it->eCmd;
	}

	return std::nullopt;
}

auto CHexCtrl::GetCommandFromMenu(WORD wMenuID)const->std::optional<EHexCmd> {
	if (const auto it = std::find_if(m_vecKeyBind.begin(), m_vecKeyBind.end(), [=](const KEYBIND& kb) {
		return kb.wMenuID == wMenuID; }); it != m_vecKeyBind.end()) {
		return it->eCmd;
	}

	return std::nullopt;
}

auto CHexCtrl::GetDataSizeImpl()const->std::uint64_t {
	return m_stData.spnData.size();
}

auto CHexCtrl::GetDigitsOffset()const->std::uint32_t {
	return m_fOffsetHex ? m_u32DigitsOffsetHex : m_u32DigitsOffsetDec;
}

auto CHexCtrl::GetDPIScale()const->float {
	return m_flDPIScale;
}

long CHexCtrl::GetFontSizeInPixels(bool fMain)const {
	return GetFont(fMain).lfHeight;
}

auto CHexCtrl::GetHexChars()const->const wchar_t* {
	return IsHexCharsUpper() ? L"0123456789ABCDEF" : L"0123456789abcdef";
}

auto CHexCtrl::GetPagePosImpl()const->std::uint64_t {
	const auto u64PageSize = GetPageSizeImpl();
	return u64PageSize > 0 ? (GetCaretPosImpl() / u64PageSize) : 0ULL;
}

auto CHexCtrl::GetPageSizeImpl()const->std::uint32_t {
	return m_u32PageSize;
}

auto CHexCtrl::GetPagesCountImpl()const->std::uint64_t {
	const auto u64PageSize = GetPageSizeImpl();
	if (u64PageSize == 0) {
		return { };
	}

	const auto ullDataSize = GetDataSizeImpl();
	return (ullDataSize / u64PageSize) + ((ullDataSize % u64PageSize) ? 1 : 0);
}

auto CHexCtrl::GetRectTextClipArea()const->GDIUT::CRect {
	const auto iScrollH = static_cast<int>(m_ScrollH.GetScrollPos());
	const auto iCharWidth = GetCharWidthNative();
	return { m_iThirdVertLinePx - iScrollH + iCharWidth, m_iStartWorkAreaYPx,
		m_iFourthVertLinePx - iScrollH - iCharWidth, m_iEndWorkAreaPx };
}

auto CHexCtrl::GetRectTextCaption()const->GDIUT::CRect {
	const auto iScrollH { static_cast<int>(m_ScrollH.GetScrollPos()) };
	return { m_iThirdVertLinePx - iScrollH, s_iFirstHorzLinePx, m_iFourthVertLinePx - iScrollH, m_iSecondHorzLinePx };
}

auto CHexCtrl::GetSelectedLines()const->std::uint64_t {
	if (!m_Selection.HasContiguousSel())
		return 0ULL;

	const auto dwCapacity = GetCapacityImpl();
	const auto ullSelStart = m_Selection.GetFirstOffset();
	const auto ullSelEnd = m_Selection.GetLastOffset();
	const auto ullSelSize = m_Selection.GetTotalSize();
	const auto ullModStart = ullSelStart % dwCapacity;
	const auto ullModEnd = ullSelEnd % dwCapacity;
	return ullSelSize / dwCapacity + ((ullModStart > (ullModEnd + 1)) ? 2
		: ((ullSelSize % dwCapacity) ? 1 : (ullModStart > 0) ? 1 : 0));
}

auto CHexCtrl::GetScrollPageSize()const->std::uint64_t {
	const auto ullPageSize = static_cast<std::uint64_t>(m_flScrollRatio * (m_fScrollLines ? m_sizeFontMain.cy : m_iHeightWorkAreaPx));
	return ullPageSize < m_sizeFontMain.cy ? m_sizeFontMain.cy : ullPageSize;
}

auto CHexCtrl::GetTopLine()const->std::uint64_t {
	return m_ScrollV.GetScrollPos() / m_sizeFontMain.cy;
}

auto CHexCtrl::HitTest(POINT pt)const->std::optional<HEXHITTEST> {
	HEXHITTEST stHit;
	const auto iY = pt.y;
	const auto iX = pt.x + static_cast<int>(m_ScrollH.GetScrollPos()); //To compensate horizontal scroll.
	const auto ullCurLine = GetTopLine();
	const auto dwGroupSize = GetGroupSize();
	const auto dwCapacity = GetCapacityImpl();

	bool fHit { false };
	//Checking if iX is within Hex chunks area.
	if ((iX >= m_iIndentFirstHexChunkXPx) && (iX < m_iThirdVertLinePx) && (iY >= m_iStartWorkAreaYPx) && (iY <= m_iEndWorkAreaPx)) {
		int iTotalSpaceBetweenChunks { 0 };
		for (auto itCapacity = 0U; itCapacity < dwCapacity; ++itCapacity) {
			if (itCapacity > 0 && (itCapacity % dwGroupSize) == 0) {
				iTotalSpaceBetweenChunks += GetCharWidthExtras();
				if (dwGroupSize == 1 && itCapacity == m_u32CapacityBlockSize) {
					iTotalSpaceBetweenChunks += m_iSpaceBetweenBlocksPx;
				}
			}

			const auto iCurrChunkBegin = m_iIndentFirstHexChunkXPx + (m_iSizeHexBytePx * itCapacity) + iTotalSpaceBetweenChunks;
			const auto iCurrChunkEnd = iCurrChunkBegin + m_iSizeHexBytePx +
				(((itCapacity + 1) % dwGroupSize) == 0 ? GetCharWidthExtras() : 0)
				+ ((dwGroupSize == 1 && (itCapacity + 1) == m_u32CapacityBlockSize) ? m_iSpaceBetweenBlocksPx : 0);

			if (static_cast<unsigned int>(iX) < iCurrChunkEnd) { //If iX lays in-between [iCurrChunkBegin...iCurrChunkEnd).
				stHit.ullOffset = static_cast<std::uint64_t>(itCapacity) + ((iY - m_iStartWorkAreaYPx) / m_sizeFontMain.cy) *
					dwCapacity + (ullCurLine * dwCapacity);

				if ((iX - iCurrChunkBegin) < static_cast<std::uint32_t>(GetCharWidthExtras())) { //Check byte's High or Low half was hit.
					stHit.fIsHigh = true;
				}

				fHit = true;
				break;
			}
		}
	}
	//Or within Text area.
	else if ((iX >= m_iIndentTextXPx) && (iX < (m_iIndentTextXPx + m_iDistanceBetweenCharsPx * static_cast<int>(dwCapacity)))
		&& (iY >= m_iStartWorkAreaYPx) && iY <= m_iEndWorkAreaPx) {
		//Calculate u64Offset Text symbol.
		stHit.ullOffset = ((iX - static_cast<std::uint64_t>(m_iIndentTextXPx)) / m_iDistanceBetweenCharsPx) +
			((iY - m_iStartWorkAreaYPx) / m_sizeFontMain.cy) * dwCapacity + (ullCurLine * dwCapacity);
		stHit.fIsText = true;
		fHit = true;
	}

	const auto u64DataSize = GetDataSizeImpl();
	const bool fCanAppend = IsInsertModeImpl() && IsResizableImpl();
	if (fCanAppend && stHit.ullOffset == u64DataSize) {
		stHit.fIsHigh = true;
	}
	else if (stHit.ullOffset >= u64DataSize) {
		fHit = false;
	}

	return fHit ? std::optional<HEXHITTEST> { stHit } : std::nullopt;
}

auto CHexCtrl::HitTestOrEnd(POINT pt, bool fAllowAppend, bool fClampTop)const->std::optional<HEXHITTEST> {
	if (fClampTop && pt.y < m_iStartWorkAreaYPx) {
		if (!m_fClickWithAlt && IsDataSetImpl() && GetDataSizeImpl() > 0) {
			const auto u64TopOffset = GetTopLine() * GetCapacityImpl();
			return HEXHITTEST { .ullOffset { u64TopOffset }, .fIsText { IsCurTextArea() }, .fIsHigh { true } };
		}
		pt.y = m_iStartWorkAreaYPx;
	}

	if (auto optHit = HitTest(pt); optHit) {
		return optHit;
	}

	if (!IsDataSetImpl()) {
		return std::nullopt;
	}

	const auto u64DataSize = GetDataSizeImpl();
	if (u64DataSize == 0 && !fAllowAppend) {
		return std::nullopt;
	}

	const auto iX = pt.x + static_cast<int>(m_ScrollH.GetScrollPos());
	const bool fInHex = (iX >= m_iIndentFirstHexChunkXPx) && (iX < m_iThirdVertLinePx);
	const bool fInText = (iX >= m_iIndentTextXPx)
		&& (iX < (m_iIndentTextXPx + m_iDistanceBetweenCharsPx * static_cast<int>(GetCapacityImpl())));

	if ((fInHex || fInText) && pt.y >= m_iStartWorkAreaYPx && pt.y < m_iThirdHorzLinePx) {
		const bool fCanAppend = fAllowAppend && IsInsertModeImpl() && IsResizableImpl();
		const auto u64EndOffset = (u64DataSize == 0) ? 0ULL : (fCanAppend ? u64DataSize : (u64DataSize - 1));
		return HEXHITTEST { .ullOffset { u64EndOffset }, .fIsText { fInText }, .fIsHigh { fCanAppend } };
	}

	return std::nullopt;
}

bool CHexCtrl::InsertDataImpl(std::uint64_t u64Offset, SpanCByte spnData, bool fRecordUndo) {
	if (spnData.empty()) {
		return false;
	}

	const auto u64DataSize = IsDataSetImpl() ? GetDataSizeImpl() : 0ULL;
	//Allow insertion at any valid offset [0 .. u64DataSize] (u64DataSize appends at the end).
	if (u64Offset > u64DataSize) {
		ut::DBG_REPORT(L"Insert offset is out of data range.");
		return false;
	}

	const auto optNewSize = m_stData.pHexVirtData->OnHexInsertData(m_Wnd, u64Offset, spnData);
	if (!optNewSize) {
		return false;
	}

	const auto u64NewSize = *optNewSize;
	const auto u64Inserted = (u64NewSize > u64DataSize) ? (u64NewSize - u64DataSize) : static_cast<std::uint64_t>(spnData.size());

	if (fRecordUndo) {
		MakeUndoInsert(u64Offset, u64Inserted);
	}

	m_fDataSet = (u64NewSize > 0);
	if (u64NewSize > 0 && m_u64CaretPos >= u64Offset) {
		const auto u64MaxCaret = (IsInsertModeImpl() && IsResizableImpl()) ? u64NewSize : (u64NewSize - 1);
		m_u64CaretPos = (std::min)(m_u64CaretPos + u64Inserted, u64MaxCaret);
	}

	ApplyNewDataSize(u64NewSize);

	if (const auto u64CaretNew = GetCaretPosImpl(); !IsOffsetVisible(u64CaretNew)) {
		GoToOffset(u64CaretNew, 1);
		RedrawImpl();
	}

	return true;
}

bool CHexCtrl::IsAutoFitCapacityImpl()const {
	return m_fAutoFitCapacity;
}

bool CHexCtrl::IsCurTextArea()const {
	return m_fCursorTextArea;
}

bool CHexCtrl::IsDataSetImpl()const {
	return m_fDataSet;
}

bool CHexCtrl::IsDrawable()const {
	return m_fRedraw;
}

bool CHexCtrl::IsInsertModeImpl()const {
	return m_fInsertMode;
}

bool CHexCtrl::IsMutableImpl()const {
	return m_stData.fMutable;
}

bool CHexCtrl::IsOffsetAsHexImpl()const {
	return m_fOffsetHex;
}

bool CHexCtrl::IsPageVisible()const {
	const auto dwPageSize = GetPageSizeImpl();
	const auto dwCapacity = GetCapacityImpl();
	return dwPageSize > 0 && dwCapacity > 0 && (dwPageSize % dwCapacity == 0);
}

bool CHexCtrl::IsResizableImpl()const {
	return IsDataSetImpl() && IsMutableImpl() && IsVirtualImpl() && m_stData.fResizable;
}

bool CHexCtrl::IsScrollCursor()const {
	return m_fScrollCursor;
}

bool CHexCtrl::IsVirtualImpl()const {
	return m_stData.pHexVirtData != nullptr;
}

void CHexCtrl::MakeUndo(SpanCHexSpan spnHexSpan) {
	m_vecRedo.clear(); //No Redo unless we make Undo.
	SnapshotDataForUndo(spnHexSpan);
}

void CHexCtrl::MakeUndoDelete(HEXSPAN hs) {
	m_vecRedo.clear();
	if (hs.ullSize > 1024ULL * 1024ULL * 10ULL) {
		m_vecUndo.clear();
		return;
	}
	if (m_vecUndo.size() >= 512U) {
		m_vecUndo.erase(m_vecUndo.begin(), m_vecUndo.begin() + 64U);
	}
	auto& vecUndo = m_vecUndo.emplace_back();
	try {
		auto& undo = vecUndo.emplace_back(UNDO { .eType { UNDO::EType::UNDO_DELETE },
			.u64Offset { hs.ullOffset }, .u64Size { hs.ullSize } });
		undo.vecData.resize(static_cast<std::size_t>(hs.ullSize));
		if (!ReadDataChunked(hs, undo.vecData)) {
			m_vecUndo.clear();
		}
	}
	catch (const std::bad_alloc&) {
		m_vecUndo.clear();
		m_vecRedo.clear();
	}
}

void CHexCtrl::MakeUndoInsert(std::uint64_t u64Offset, std::uint64_t u64Size) {
	m_vecRedo.clear();
	if (m_vecUndo.size() >= 512U) {
		m_vecUndo.erase(m_vecUndo.begin(), m_vecUndo.begin() + 64U);
	}
	auto& vecUndo = m_vecUndo.emplace_back();
	vecUndo.emplace_back(UNDO { .eType { UNDO::EType::UNDO_INSERT }, .u64Offset { u64Offset }, .u64Size { u64Size } });
}

void CHexCtrl::ModifyBlockAndRemainders(const HEXMODIFY& hm, const auto& FuncBlockWorker, SpanCByte spnBlockOper,
	const auto& FuncRemWorker, std::uint64_t u64Stride)const {
	const auto u64BlockSize = spnBlockOper.size();
	if (!ModifyWorker(hm, FuncBlockWorker, spnBlockOper)) {
		return;
	}

	for (const auto& hs : hm.vecSpan) {
		const auto u64Rem = hs.ullSize % u64BlockSize;
		if (u64Rem < u64Stride) {
			continue;
		}

		const auto u64BytesToProcess = u64Rem - (u64Rem % u64Stride);
		const auto u64Offset = hs.ullOffset + hs.ullSize - u64Rem;
		if (!ModifyDataChunked({ .ullOffset { u64Offset }, .ullSize { u64BytesToProcess } },
			FuncRemWorker, u64Stride)) {
			return;
		}
	}
}

bool CHexCtrl::ModifyDataChunked(HEXSPAN hs, const auto& FuncModify, std::uint64_t u64Stride)const {
	assert(u64Stride > 0);
	std::uint64_t u64ChunkMaxSize = IsVirtualImpl() ? GetCacheSize() : hs.ullSize;
	if (IsVirtualImpl() && u64Stride > 1) {
		u64ChunkMaxSize -= u64ChunkMaxSize % u64Stride;
	}
	if (u64ChunkMaxSize == 0) {
		return false;
	}

	std::uint64_t u64OffsetLocal { 0 };
	while (u64OffsetLocal < hs.ullSize) {
		const auto u64Size = (std::min)(u64ChunkMaxSize, hs.ullSize - u64OffsetLocal);
		const HEXSPAN hsChunk { .ullOffset { hs.ullOffset + u64OffsetLocal }, .ullSize { u64Size } };
		const auto spnData = GetData(hsChunk);
		if (spnData.size() < u64Size) {
			return false;
		}

		FuncModify(spnData, u64OffsetLocal);
		NotifyVirtualSetData(spnData, hsChunk);
		u64OffsetLocal += u64Size;
	}

	return true;
}

void CHexCtrl::ModifyDataOnce(const HEXMODIFY& hm) {
	if (hm.spnOperData.empty()) {
		ut::DBG_REPORT(L"Operation data is empty.");
		return;
	}

	MakeUndo(hm.vecSpan);

	for (const auto& hs : hm.vecSpan) {
		const auto u64SizeToModify = (std::min)(hs.ullSize, static_cast<std::uint64_t>(hm.spnOperData.size()));
		if (u64SizeToModify == 0) {
			continue;
		}

		if (!WriteDataChunked({ hs.ullOffset, u64SizeToModify }, hm.spnOperData)) {
			break;
		}
	}
}

void CHexCtrl::ModifyDataOperation(const HEXMODIFY& hm) {
	if (!IsOperationSafe(hm)) {
		return;
	}

	using enum EHexDataType;
	using enum EHexOperMode;
	const auto u32TypeSize = OperDataTypeToSize(hm.eDataType);

	//Special case for the OPER_ASSIGN operation. This operation can easily be replaced 
	//with ModifyDataRepeat, which is significantly faster.
	//ModifyDataRepeat handles MakeUndo for this path.
	if (hm.eOperMode == OPER_ASSIGN) {
		HEXMODIFY hmsRepeat { .eModifyMode { EHexModifyMode::MODIFY_REPEAT }, .vecSpan { hm.vecSpan } };
		std::uint64_t u64Data { };
		const auto lmbAssign = [&]<typename T>() {
			auto val = ut::LoadOperData<T>(hm);
			if constexpr (sizeof(T) > 1) {
				if (hm.fBigEndian) { val = ut::ByteSwap(val); }
			}
			u64Data = val;
			hmsRepeat.spnOperData = { reinterpret_cast<const std::byte*>(&u64Data), sizeof(T) };
		};

		switch (u32TypeSize) {
		case 1: lmbAssign.template operator() < std::uint8_t > (); break;
		case 2: lmbAssign.template operator() < std::uint16_t > (); break;
		case 4: lmbAssign.template operator() < std::uint32_t > (); break;
		case 8: lmbAssign.template operator() < std::uint64_t > (); break;
		default: return;
		}

		ModifyDataRepeat(hmsRepeat);
		return;
	}

	//When at least one affected data region is >= u32SizeOfVec, we process full vector chunks
	//across all qualifying spans via SIMD, then handle trailing remainders (and smaller spans)
	//with ModifyOperScalar.
	const auto u32SizeOfVec { simd::VecTypeToSize(simd::GetVectorType()) };
	const bool fAnyVecSpan = std::ranges::any_of(hm.vecSpan, [&](const HEXSPAN& hs) {
		return hs.ullSize >= u32SizeOfVec; });

	MakeUndo(hm.vecSpan);
	if (fAnyVecSpan) {
		using PFuncWorker = void(*)(std::byte*, const HEXCTRL::HEXMODIFY&, HEXCTRL::SpanCByte);
		PFuncWorker pFuncWorker;
		switch (simd::GetVectorType()) {
		case simd::EVecType::VECTOR_128:
			pFuncWorker = simd::ModifyOperVec<simd::EVecType::VECTOR_128>;
			break;
		case simd::EVecType::VECTOR_256:
			pFuncWorker = simd::ModifyOperVec<simd::EVecType::VECTOR_256>;
			break;
		default:
			return;
		}

		const auto lmbRemWorker = [&](SpanByte spnData, std::uint64_t) {
			for (std::size_t itRem = 0; itRem + u32TypeSize <= spnData.size(); itRem += u32TypeSize) {
				ModifyOperScalar(spnData.data() + itRem, hm, { });
			}};
		ModifyBlockAndRemainders(hm, pFuncWorker, { static_cast<std::byte*>(nullptr), u32SizeOfVec }, lmbRemWorker, u32TypeSize);
	}
	else {
		ModifyWorker(hm, ModifyOperScalar, { hm.spnOperData.data(), u32TypeSize });
	}
}

void CHexCtrl::ModifyDataRand(const HEXMODIFY& hm) {
	MakeUndo(hm.vecSpan);
	std::mt19937_64 gen(std::random_device { }());
	const auto lmbRandUInt64 = [&](std::byte* pData, const HEXMODIFY&, SpanCByte) {
		assert(pData != nullptr);
		const auto u64Val = gen();
		std::memcpy(pData, &u64Val, sizeof(u64Val));
		};
	const auto lmbRandByte = [&](std::byte* pData, const HEXMODIFY&, SpanCByte) {
		assert(pData != nullptr);
		*pData = static_cast<std::byte>(gen());
		};
	constexpr auto lmbRandFast = [](std::byte* pData, const HEXMODIFY&, SpanCByte spnDataFrom) {
		assert(pData != nullptr);
		std::copy_n(spnDataFrom.data(), spnDataFrom.size(), pData);
		};

	const auto u32SizeRandBuff = IsVirtualImpl() ? (std::min)(GetCacheSize(), 1024U * 1024U) : (1024U * 1024U);

	if (hm.eModifyMode == EHexModifyMode::MODIFY_RAND_FAST) {
		const bool fAnyLargeSpan = std::ranges::any_of(hm.vecSpan, [&](const HEXSPAN& hs) {
			return hs.ullSize >= u32SizeRandBuff; });

		if (fAnyLargeSpan) {
			//Fill the uptrRandData buffer with random data of u32SizeRandBuff size.
			//Then clone this buffer to the destination data.
			//Buffer is allocated with an alignment for maximum performance.
			const std::unique_ptr<std::byte[], AlignedDeleter>
				uptrRandData(static_cast<std::byte*>(::_aligned_malloc(u32SizeRandBuff, 32)));

			if (uptrRandData != nullptr) {
				for (std::size_t it = 0; it + sizeof(std::uint64_t) <= u32SizeRandBuff; it += sizeof(std::uint64_t)) {
					const auto u64Val = gen();
					std::memcpy(&uptrRandData[it], &u64Val, sizeof(u64Val));
				}

				const auto lmbRemWorker = [&](SpanByte spnData, std::uint64_t u64OffsetLocal) {
					std::copy_n(uptrRandData.get() + static_cast<std::size_t>(u64OffsetLocal), spnData.size(), spnData.data()); };
				ModifyBlockAndRemainders(hm, lmbRandFast, { uptrRandData.get(), u32SizeRandBuff }, lmbRemWorker, 1);
				return;
			}
		}
	}

	//Fallback/MODIFY_RAND_MT19937: 64-bit chunks across all spans >= 8 bytes, plus trailing byte remainders.
	const bool fAnyUInt64Span = std::ranges::any_of(hm.vecSpan, [](const HEXSPAN& hs) {
		return hs.ullSize >= sizeof(std::uint64_t); });
	if (fAnyUInt64Span) {
		const auto lmbRemWorker = [&](SpanByte spnData, std::uint64_t) {
			for (auto& byte : spnData) {
				byte = static_cast<std::byte>(gen());
			}};
		ModifyBlockAndRemainders(hm, lmbRandUInt64, { static_cast<std::byte*>(nullptr), sizeof(std::uint64_t) }, lmbRemWorker, 1);
	}
	else {
		ModifyWorker(hm, lmbRandByte, { static_cast<std::byte*>(nullptr), sizeof(std::byte) });
	}
}

void CHexCtrl::ModifyDataRepeat(const HEXMODIFY& hm) {
	if (hm.spnOperData.empty()) {
		ut::DBG_REPORT(L"Operation data is empty.");
		return;
	}

	const auto u64SizeToFillWith = hm.spnOperData.size();
	const bool fAnyFit = std::ranges::any_of(hm.vecSpan, [&](const HEXSPAN& hs) {
		return hs.ullSize >= u64SizeToFillWith; });
	if (!fAnyFit) {
		return;
	}

	MakeUndo(hm.vecSpan);
	constexpr auto lmbRepeat = [](std::byte* pData, const HEXMODIFY&, SpanCByte spnDataFrom) {
		assert(pData != nullptr);
		std::copy_n(spnDataFrom.data(), spnDataFrom.size(), pData);
		};

	//When the repeated pattern size is a divisor of u32SizeBuffFastFill (256 bytes)
	//and at least one span is >= u32SizeBuffFastFill, we tile the pattern into an aligned
	//256-byte buffer to amortize call overhead across all qualifying spans, then fill
	//any trailing remainders (and spans < 256 bytes) directly.
	constexpr auto u32SizeBuffFastFill { 256U };
	const bool fAnyLargeSpan = std::ranges::any_of(hm.vecSpan, [&](const HEXSPAN& hs) {
		return hs.ullSize >= u32SizeBuffFastFill; });

	//Keeping u64SizeToFillWith < u32SizeBuffFastFill ensures the stack tiling buffer is only created
	//when it actually expands a smaller pattern (1, 2, 4, 8, 16, 32, 64, or 128 bytes) into a larger 256-byte block.
	if (fAnyLargeSpan && u64SizeToFillWith < u32SizeBuffFastFill && (u32SizeBuffFastFill % u64SizeToFillWith) == 0) {
		alignas(32) std::byte buffFillData[u32SizeBuffFastFill];
		for (std::size_t it = 0; it < u32SizeBuffFastFill; it += u64SizeToFillWith) {
			std::copy_n(hm.spnOperData.data(), u64SizeToFillWith, buffFillData + it);
		}

		const auto lmbRemWorker = [&](SpanByte spnData, std::uint64_t) {
			for (std::size_t itRem = 0; itRem + u64SizeToFillWith <= spnData.size(); itRem += u64SizeToFillWith) {
				std::copy_n(hm.spnOperData.data(), u64SizeToFillWith, spnData.data() + itRem);
			}};
		ModifyBlockAndRemainders(hm, lmbRepeat, { buffFillData, u32SizeBuffFastFill }, lmbRemWorker, u64SizeToFillWith);
	}
	else {
		ModifyWorker(hm, lmbRepeat, hm.spnOperData);
	}
}

bool CHexCtrl::ModifyWorker(const HEXMODIFY& hm, const auto& FuncWorker, const SpanCByte spnOper)const {
	const auto& vecSpan = hm.vecSpan;
	if (vecSpan.empty()) { return false; }

	const auto u64TotalSize = std::accumulate(vecSpan.begin(), vecSpan.end(), std::uint64_t { 0 },
		[](std::uint64_t u64Summ, const HEXSPAN& hs) { return u64Summ + hs.ullSize; });
	const auto u64DataSize = GetDataSizeImpl();
	assert(u64TotalSize > 0);

	bool fCompleted { true };
	CHexDlgProgress dlgProg(L"Modifying...", L"", 0ULL, u64TotalSize);
	const auto lmbModify = [&]() {
		constexpr std::uint64_t u64SubBlockTarget { 1024ULL * 64ULL }; //Check cancel/progress every 64 KB.
		std::uint64_t u64ProcessedTotal { 0 };
		const std::uint64_t u64SizeDataOper { spnOper.size() };

		for (const auto& hs : vecSpan) {
			const std::uint64_t u64OffsetToModify { hs.ullOffset };
			const std::uint64_t u64SizeToModify { hs.ullSize };
			const std::uint64_t u64SpanStartProcessed { u64ProcessedTotal };

			if (u64OffsetToModify >= u64DataSize) {
				u64ProcessedTotal = u64SpanStartProcessed + u64SizeToModify;
				dlgProg.SetCurrent(u64ProcessedTotal);
				continue;
			}

			//Clamp span size to actual available data size safely without overflow.
			const std::uint64_t u64MaxAvailable = u64DataSize - u64OffsetToModify;
			const std::uint64_t u64EffectiveSize = (std::min)(u64SizeToModify, u64MaxAvailable);

			//If the size of the data to modify-from is bigger than the effective span, skip to the next span.
			if (u64SizeDataOper > u64EffectiveSize) {
				u64ProcessedTotal = u64SpanStartProcessed + u64SizeToModify;
				dlgProg.SetCurrent(u64ProcessedTotal);
				continue;
			}

			if (!IsVirtualImpl() || GetCacheSize() >= u64SizeDataOper) {
				std::uint64_t u64SizeCache = IsVirtualImpl() ? GetCacheSize() : u64EffectiveSize;
				assert(u64SizeCache > 0);

				if (IsVirtualImpl()) {
					u64SizeCache -= u64SizeCache % u64SizeDataOper; //Aligning chunk size to u64SizeDataOper.
					if (u64EffectiveSize < u64SizeCache) {
						u64SizeCache = u64EffectiveSize;
					}
				}

				//Align sub-block stride to a multiple of u64SizeDataOper (at least u64SizeDataOper).
				const std::uint64_t u64SubBlockStep = (u64SubBlockTarget >= u64SizeDataOper)
					? (u64SubBlockTarget - (u64SubBlockTarget % u64SizeDataOper)) : u64SizeDataOper;

				const auto u64Chunks = u64EffectiveSize / u64SizeCache + ((u64EffectiveSize % u64SizeCache) ? 1 : 0);
				for (std::uint64_t itChunk { 0 }; itChunk < u64Chunks; ++itChunk) {
					const auto u64OffsetCurr = u64OffsetToModify + (itChunk * u64SizeCache);
					const auto u64RemainingInSpan = (u64OffsetToModify + u64EffectiveSize) - u64OffsetCurr;
					const auto u64SizeCacheCurr = (std::min)(u64SizeCache, u64RemainingInSpan);

					if (u64SizeCacheCurr < u64SizeDataOper) { //Trailing bytes smaller than u64SizeDataOper.
						break;
					}

					const auto spnData = GetData({ u64OffsetCurr, u64SizeCacheCurr });
					if (spnData.size() < u64SizeCacheCurr) {
						fCompleted = false;
						goto exit;
					}

					const auto pDataBase = spnData.data();
					const std::uint64_t u64ValidLimit = u64SizeCacheCurr - u64SizeDataOper;

					//Outer loop advances by 64 KB sub-blocks; inner loop runs unthrottled without branches or atomics.
					for (std::uint64_t u64BlockStart { 0 }; u64BlockStart <= u64ValidLimit; u64BlockStart += u64SubBlockStep) {
						const auto u64BlockEnd = (std::min)(u64BlockStart + u64SubBlockStep - u64SizeDataOper, u64ValidLimit);
						for (std::uint64_t u64Index { u64BlockStart }; u64Index <= u64BlockEnd; u64Index += u64SizeDataOper) {
							FuncWorker(pDataBase + u64Index, hm, spnOper);
						}

						if (dlgProg.IsCanceled()) {
							NotifyVirtualSetData(spnData, { u64OffsetCurr, u64SizeCacheCurr });
							fCompleted = false;
							goto exit;
						}
						dlgProg.SetCurrent(u64ProcessedTotal + u64BlockEnd + u64SizeDataOper);
					}

					NotifyVirtualSetData(spnData, { u64OffsetCurr, u64SizeCacheCurr });
					u64ProcessedTotal += u64SizeCacheCurr;
				}
			}
			else {
				//Special case for when u64SizeDataOper is larger than GetCacheSize() (only in VirtualData mode).
				const std::uint64_t u64SizeCache = GetCacheSize();
				assert(u64SizeCache > 0);
				const auto u64Repeats = u64EffectiveSize / u64SizeDataOper;

				for (std::uint64_t itRepeat { 0 }; itRepeat < u64Repeats; ++itRepeat) {
					const auto u64RepeatBaseOffset = u64OffsetToModify + (itRepeat * u64SizeDataOper);
					std::uint64_t u64OffsetSubSpan { 0 };

					while (u64OffsetSubSpan < u64SizeDataOper) {
						const auto u64SizeCacheCurr = (std::min)(u64SizeCache, u64SizeDataOper - u64OffsetSubSpan);
						const auto u64OffsetCurr = u64RepeatBaseOffset + u64OffsetSubSpan;

						const auto spnData = GetData({ u64OffsetCurr, u64SizeCacheCurr });
						if (spnData.size() < u64SizeCacheCurr) {
							fCompleted = false;
							goto exit;
						}

						FuncWorker(spnData.data(), hm, spnOper.subspan(static_cast<std::size_t>(u64OffsetSubSpan),
							static_cast<std::size_t>(u64SizeCacheCurr)));

						NotifyVirtualSetData(spnData, { u64OffsetCurr, u64SizeCacheCurr });
						u64OffsetSubSpan += u64SizeCacheCurr;
						u64ProcessedTotal += u64SizeCacheCurr;
						dlgProg.SetCurrent(u64ProcessedTotal);

						if (dlgProg.IsCanceled()) {
							fCompleted = false;
							goto exit;
						}
					}
				}
			}

			//Account for any unaligned trailing bytes in this span so total progress stays exact.
			u64ProcessedTotal = u64SpanStartProcessed + u64SizeToModify;
			dlgProg.SetCurrent(u64ProcessedTotal);
		}
	exit:
		dlgProg.OnCancel();
		};

	constexpr auto uSizeToRunThread { 1024U * 1024U * 50U }; //50MB.
	if (u64TotalSize > uSizeToRunThread) { //Spawning new thread only if data size is big enough.
		std::thread thrd(lmbModify);
		dlgProg.DoModal(m_Wnd, m_hInstRes);
		thrd.join();
	}
	else {
		lmbModify();
	}

	return fCompleted;
}

void CHexCtrl::NotifyVirtualSetData(SpanCByte spnData, const HEXSPAN& hs)const {
	if (!IsVirtualImpl())
		return;

	m_stData.pHexVirtData->OnHexSetData(m_Wnd, hs, spnData);
}

auto CHexCtrl::OffsetToWstr(std::uint64_t u64Offset)const->std::wstring {
	const auto dwDigitsOffset = GetDigitsOffset();
	u64Offset = MapFlatToVirtual(u64Offset).value_or(u64Offset);
	return std::vformat(IsOffsetAsHexImpl() ? L"{:0{}X}" : L"{:0{}}", std::make_wformat_args(u64Offset, dwDigitsOffset));
}

void CHexCtrl::OnCaretPosChange(std::uint64_t u64Offset) {
	m_DlgDataInterp.UpdateData();

	if (auto pBkm = m_DlgBkmMgr.HitTest(u64Offset); pBkm != nullptr) { //If clicked on bookmark.
		const HEXBKMINFO hbi { .hdr { m_Wnd, static_cast<UINT>(m_Wnd.GetDlgCtrlID()), HEXCTRL_MSG_BKMCLICK }, .pBkm { pBkm } };
		ParentNotify(hbi);
	}

	ParentNotify(HEXCTRL_MSG_SETCARET);
}

void CHexCtrl::OnModifyData() {
	ParentNotify(HEXCTRL_MSG_SETDATA);
	m_DlgTemplMgr.UpdateData();
	m_DlgDataInterp.UpdateData();
}

template<typename T> requires std::is_class_v<T>
void CHexCtrl::ParentNotify(const T& tData)const {
	ut::ParentNotify(m_Wnd, tData);
}

void CHexCtrl::ParentNotify(UINT uCode)const {
	ParentNotify(NMHDR { .hwndFrom { m_Wnd }, .idFrom { static_cast<UINT>(m_Wnd.GetDlgCtrlID()) }, .code { uCode } });
}

void CHexCtrl::Print() {
	PRINTPAGERANGE ppr { .nFromPage { 1 }, .nToPage { 1 } };
	PRINTDLGEXW m_pdex { .lStructSize { sizeof(PRINTDLGEXW) }, .hwndOwner { m_Wnd },
		.Flags { static_cast<DWORD>(PD_RETURNDC | PD_NOCURRENTPAGE | (m_Selection.HasContiguousSel() ?
			PD_SELECTION : (PD_NOSELECTION | PD_PAGENUMS))) }, .nPageRanges { 1 }, .nMaxPageRanges { 1 },
		.lpPageRanges { &ppr }, .nMinPage { 1 }, .nMaxPage { 0xFFFFUL }, .nStartPage { START_PAGE_GENERAL } };

	if (::PrintDlgExW(&m_pdex) != S_OK) {
		ut::DBG_REPORT(L"PrintDlgExW error.");
		return;
	}

	//User pressed "Cancel", or "Apply" then "Cancel".
	if (m_pdex.dwResultAction != PD_RESULT_PRINT) {
		return;
	}

	if (m_pdex.hDC == nullptr) {
		ut::DBG_REPORT(L"No printer found (m_pdex.hDC == nullptr).");
		return;
	}

	const auto fPrintSelection = m_pdex.Flags & PD_SELECTION;
	const auto fPrintRange = m_pdex.Flags & PD_PAGENUMS;
	const auto fPrintAll = !fPrintSelection && !fPrintRange;

	if (!fPrintAll && !fPrintRange && !fPrintSelection) {
		::DeleteDC(m_pdex.hDC);
		return;
	}

	GDIUT::CDC dcPrint(m_pdex.hDC);
	if (const DOCINFOW di { .cbSize { sizeof(DOCINFOW) }, .lpszDocName { L"HexCtrl" } }; dcPrint.StartDocW(&di) < 0) {
		dcPrint.AbortDoc();
		dcPrint.DeleteDC();
		return;
	}

	constexpr auto iMarginX = 150;
	constexpr auto iMarginY = 150;
	const GDIUT::CRect rcPrint(POINT(0, 0), SIZE(::GetDeviceCaps(dcPrint, HORZRES) - (iMarginX * 2),
		::GetDeviceCaps(dcPrint, VERTRES) - (iMarginY * 2)));
	const auto iPrintDpiY = ::GetDeviceCaps(dcPrint, LOGPIXELSY);
	const auto iWndDpi = static_cast<int>(::GetDpiForWindow(m_Wnd));
	const auto dwCapacity = GetCapacityImpl();

	//Setting scaled fonts and resetting horizontal scroll for printing, while temporarily disabling redraw.
	const ut::CSafeRedraw srguard(this);
	const auto u64ScrollHOrig = m_ScrollH.GetScrollPos();
	m_ScrollH.SetScrollPos(0);
	const auto lfOrigMain = GetFont(true);
	const auto lfOrigInfo = GetFont(false);
	LOGFONTW lfPrintMain { lfOrigMain };
	LOGFONTW lfPrintInfo { lfOrigInfo };
	lfPrintMain.lfHeight = ::MulDiv(lfOrigMain.lfHeight, iPrintDpiY, iWndDpi);
	lfPrintInfo.lfHeight = ::MulDiv(lfOrigInfo.lfHeight, iPrintDpiY, iWndDpi);
	SetFont(lfPrintMain, true);
	SetFont(lfPrintInfo, false);
	RecalcAll(true, dcPrint, &rcPrint); //Recalc for printer dc, to get correct printing sizes.
	const auto iLinesInPage = (std::max)(1L, m_iHeightWorkAreaPx / m_sizeFontMain.cy); //To prevent zero amount of lines.
	dcPrint.SetMapMode(MM_TEXT);

	if (fPrintSelection) {
		const auto u64SelStart = m_Selection.GetFirstOffset();
		const auto u64LinesToPrint = GetSelectedLines();
		const auto u32PagesToPrint = static_cast<std::uint32_t>(u64LinesToPrint / iLinesInPage
			+ ((u64LinesToPrint % iLinesInPage) > 0 ? 1 : 0));
		auto u64StartLine = u64SelStart / dwCapacity;
		const auto u64LastLine = u64StartLine + u64LinesToPrint;
		const auto hcsOrig = GetColors();
		auto hcsPrint { hcsOrig }; //To print with normal text/bk colors, not white text on black bk.
		hcsPrint.clrBkSel = hcsOrig.clrBkHex;
		hcsPrint.clrFontSel = hcsOrig.clrFontHex;
		SetColors(hcsPrint);

		for (auto itPage = 0U; itPage < u32PagesToPrint; ++itPage) {
			auto u64EndLine = u64StartLine + iLinesInPage;
			if (u64EndLine > u64LastLine) {
				u64EndLine = u64LastLine;
			}

			const auto iLines = static_cast<int>(u64EndLine - u64StartLine);
			const auto [wsvHex, wsvText] = BuildDataToDraw(u64StartLine, iLines);
			//Set viewport to have some indent from the edges.
			//Viewport must be set on every page, otherwise only first page is printed with the proper offset.
			dcPrint.SetViewportOrgEx(iMarginX, iMarginY);
			dcPrint.StartPage();
			DrawWindow(dcPrint);
			DrawInfoBar(dcPrint);
			DrawOffsets(dcPrint, u64StartLine, iLines);
			DrawSelection(dcPrint, u64StartLine, iLines, wsvHex, wsvText);
			DrawSelHighlight(dcPrint, u64StartLine, iLines, wsvHex, wsvText);
			DrawPageLines(dcPrint, u64StartLine, iLines);
			u64StartLine += iLinesInPage;
			dcPrint.EndPage();
		}

		SetColors(hcsOrig); //Restore original colors.
	}
	else {
		const auto u64TotalLines = GetDataSizeImpl() / dwCapacity + ((GetDataSizeImpl() % dwCapacity) ? 1 : 0);
		const auto u64TotalPages = u64TotalLines / iLinesInPage + ((u64TotalLines % iLinesInPage) ? 1 : 0);
		std::uint64_t u64StartLine { 0 };
		std::uint32_t u32PagesToPrint { 0 };

		if (fPrintAll) {
			u32PagesToPrint = static_cast<std::uint32_t>(u64TotalPages);
		}
		else if (fPrintRange) {
			if (ppr.nFromPage > 0 && ppr.nToPage >= ppr.nFromPage) {
				const auto dwFromPage = ppr.nFromPage - 1;
				const auto dwToPage = ppr.nToPage;
				if (dwFromPage < u64TotalPages) { //Checks for out-of-range pages user input.
					u32PagesToPrint = dwToPage - dwFromPage;
					if (u32PagesToPrint + dwFromPage > u64TotalPages) {
						u32PagesToPrint = static_cast<std::uint32_t>(u64TotalPages - dwFromPage);
					}
				}

				u64StartLine = static_cast<std::uint64_t>(dwFromPage) * iLinesInPage;
			}
		}

		for (auto itPage = 0U; itPage < u32PagesToPrint; ++itPage) {
			auto u64EndLine = u64StartLine + iLinesInPage;
			if (u64EndLine > u64TotalLines) {
				u64EndLine = u64TotalLines;
			}

			const auto iLines = static_cast<int>(u64EndLine - u64StartLine);
			const auto [wsvHex, wsvText] = BuildDataToDraw(u64StartLine, iLines);
			dcPrint.SetViewportOrgEx(iMarginX, iMarginY);
			dcPrint.StartPage();
			DrawWindow(dcPrint);
			DrawInfoBar(dcPrint);

			if (IsDataSetImpl()) {
				DrawOffsets(dcPrint, u64StartLine, iLines);
				DrawHexText(dcPrint, u64StartLine, iLines, wsvHex, wsvText);
				DrawTemplates(dcPrint, u64StartLine, iLines, wsvHex, wsvText);
				DrawBookmarks(dcPrint, u64StartLine, iLines, wsvHex, wsvText);
				DrawSelection(dcPrint, u64StartLine, iLines, wsvHex, wsvText);
				DrawSelHighlight(dcPrint, u64StartLine, iLines, wsvHex, wsvText);
				DrawCaret(dcPrint, u64StartLine, iLines, wsvHex, wsvText);
				DrawDataInterp(dcPrint, u64StartLine, iLines, wsvHex, wsvText);
				DrawPageLines(dcPrint, u64StartLine, iLines);
			}

			u64StartLine += iLinesInPage;
			dcPrint.EndPage();
		}
	}

	dcPrint.EndDoc();
	dcPrint.DeleteDC();

	//Restore original horizontal scroll and fonts.
	m_ScrollH.SetScrollPos(u64ScrollHOrig);
	SetFont(lfOrigMain, true);
	SetFont(lfOrigInfo, false);
	RecalcAll();
	RedrawImpl();
}

bool CHexCtrl::ReadDataChunked(HEXSPAN hs, SpanByte spnDst)const {
	assert(spnDst.size() >= hs.ullSize);
	const auto u64ChunkMax = IsVirtualImpl() ? static_cast<std::uint64_t>(GetCacheSize()) : hs.ullSize;
	std::uint64_t u64OffsetLocal { 0 };

	while (u64OffsetLocal < hs.ullSize) {
		const auto u64Size = (std::min)(u64ChunkMax, hs.ullSize - u64OffsetLocal);
		const auto spnData = GetData({ hs.ullOffset + u64OffsetLocal, u64Size });
		if (spnData.size() < u64Size) {
			return false;
		}

		std::copy_n(spnData.data(), static_cast<std::size_t>(u64Size),
			spnDst.data() + static_cast<std::size_t>(u64OffsetLocal));
		u64OffsetLocal += u64Size;
	}

	return true;
}

auto CHexCtrl::ReadSelectedBytes()const->std::vector<std::uint8_t> {
	const auto u64SelSize = m_Selection.GetTotalSize();
	std::vector<std::uint8_t> vecData(static_cast<std::size_t>(u64SelSize));

	std::size_t uzWritePos { 0 };
	for (const auto& hs : GetSelection()) {
		if (!ReadDataChunked(hs, { reinterpret_cast<std::byte*>(vecData.data() + uzWritePos),
			static_cast<std::size_t>(hs.ullSize) })) {
			return { };
		}
		uzWritePos += static_cast<std::size_t>(hs.ullSize);
	}

	return vecData;
}

void CHexCtrl::RecalcAll(bool fPrinter, HDC hDCPrinter, LPCRECT pRCPrinter) {
	const GDIUT::CDC dcCurr = fPrinter ? hDCPrinter : m_Wnd.GetDC();
	const auto u64CurLineV = GetTopLine();
	TEXTMETRICW tm;
	dcCurr.SelectObject(m_hFntMain);
	dcCurr.GetTextMetricsW(&tm);
	m_sizeFontMain.cx = tm.tmAveCharWidth;
	m_sizeFontMain.cy = tm.tmHeight + tm.tmExternalLeading;
	dcCurr.SelectObject(m_hFntInfoBar);
	dcCurr.GetTextMetricsW(&tm);
	m_sizeFontInfo.cx = tm.tmAveCharWidth;
	m_sizeFontInfo.cy = tm.tmHeight + tm.tmExternalLeading;
	m_iHeightInfoBarPx = m_fInfoBar ? m_sizeFontInfo.cy + (m_sizeFontInfo.cy / 3) : 0;
	constexpr auto iIndentBottomLine { 1 }; //Bottom line indent from window's bottom.
	m_iHeightBottomOffAreaPx = m_iHeightInfoBarPx + iIndentBottomLine;

	const auto iCharWidth = GetCharWidthNative();
	const auto iCharWidthExt = GetCharWidthExtras();
	const auto u32Capacity = GetCapacityImpl();

	//Approximately "u32Capacity * 3 + 1" size array of char's width, to be enough for the Hex area chars.
	m_vecCharsWidth.assign((u32Capacity * 3) + 1, iCharWidthExt);
	m_iSecondVertLinePx = s_iFirstVertLinePx + GetDigitsOffset() * iCharWidth + iCharWidth * 2;
	m_iSizeHexBytePx = iCharWidthExt * 2;
	m_iSpaceBetweenBlocksPx = (m_u32GroupSize == 1 && u32Capacity > 1) ? iCharWidthExt * 2 : 0;
	m_iDistanceGroupedHexChunkPx = m_iSizeHexBytePx * m_u32GroupSize + iCharWidthExt;
	m_iThirdVertLinePx = m_iSecondVertLinePx + m_iDistanceGroupedHexChunkPx * (u32Capacity / m_u32GroupSize)
		+ iCharWidth + m_iSpaceBetweenBlocksPx;
	m_iIndentTextXPx = m_iThirdVertLinePx + iCharWidth;
	m_iDistanceBetweenCharsPx = iCharWidthExt;
	m_iFourthVertLinePx = m_iIndentTextXPx + (m_iDistanceBetweenCharsPx * u32Capacity) + iCharWidth;
	m_iIndentFirstHexChunkXPx = m_iSecondVertLinePx + iCharWidth;
	m_iHeightTopRectPx = std::lround(m_sizeFontMain.cy * 1.5);
	m_iStartWorkAreaYPx = s_iFirstHorzLinePx + m_iHeightTopRectPx;
	m_iSecondHorzLinePx = m_iStartWorkAreaYPx - 1;
	m_iIndentCapTextYPx = m_iHeightTopRectPx / 2 - (m_sizeFontMain.cy / 2);

	const GDIUT::CRect rc { fPrinter ? *pRCPrinter : m_Wnd.GetClientRect() };
	RecalcClientArea(rc.Width(), rc.Height());

	//Scrolls and ReleaseDC only for window DC, not for printer DC.
	if (!fPrinter) {
		const auto u64DataSize = GetDataSizeImpl();
		const bool fExtraAppendLine = IsInsertModeImpl() && IsResizableImpl() && ((u64DataSize % u32Capacity) == 0);
		m_ScrollV.SetScrollSizes(m_sizeFontMain.cy, GetScrollPageSize(),
			static_cast<std::uint64_t>(m_iStartWorkAreaYPx) + m_iHeightBottomOffAreaPx
			+ (m_sizeFontMain.cy * (u64DataSize / u32Capacity + ((u64DataSize % u32Capacity == 0 && !fExtraAppendLine) ? 1 : 2))));
		m_ScrollH.SetScrollSizes(iCharWidthExt, rc.Width(), static_cast<std::uint64_t>(m_iFourthVertLinePx) + 1);
		m_ScrollV.SetScrollPos(u64CurLineV * m_sizeFontMain.cy);
		m_Wnd.ReleaseDC(dcCurr);
	}
}

void CHexCtrl::RecalcClientArea(int iWidth, int iHeight) {
	m_iHeightClientAreaPx = iHeight;
	m_iWidthClientAreaPx = iWidth;
	m_iThirdHorzLinePx = (std::max)(m_iStartWorkAreaYPx, s_iFirstHorzLinePx + m_iHeightClientAreaPx - m_iHeightBottomOffAreaPx);
	m_iFourthHorzLinePx = m_iThirdHorzLinePx + m_iHeightInfoBarPx;
	const auto iRawWorkHeight = (std::max)(0, m_iHeightClientAreaPx - m_iStartWorkAreaYPx - m_iHeightBottomOffAreaPx);
	m_iEndWorkAreaPx = m_iStartWorkAreaYPx + iRawWorkHeight - (iRawWorkHeight % m_sizeFontMain.cy);
	m_iHeightWorkAreaPx = m_iEndWorkAreaPx - m_iStartWorkAreaYPx;
}

void CHexCtrl::RecalcLayout() {
	if (IsAutoFitCapacityImpl()) {
		SetCapacityImpl(GetCapacityImpl(), false, true);
	}
	else {
		RecalcAll();
	}
}

void CHexCtrl::RecalcOffsetDigits() {
	if (!IsDataSetImpl() || m_stData.spnData.empty()) {
		m_u32DigitsOffsetDec = 10UL;
		m_u32DigitsOffsetHex = 8UL;
		return;
	}

	const auto u64LastFlat = m_stData.spnData.size() - 1;
	const auto u64MaxAddr = MapFlatToVirtual(u64LastFlat).value_or(u64LastFlat);

	if (u64MaxAddr <= 0xFFFFFFFFUL) {
		m_u32DigitsOffsetDec = 10UL;
		m_u32DigitsOffsetHex = 8UL;
	}
	else if (u64MaxAddr <= 0xFFFFFFFFFFUL) {
		m_u32DigitsOffsetDec = 13UL;
		m_u32DigitsOffsetHex = 10UL;
	}
	else if (u64MaxAddr <= 0xFFFFFFFFFFFFUL) {
		m_u32DigitsOffsetDec = 15UL;
		m_u32DigitsOffsetHex = 12UL;
	}
	else if (u64MaxAddr <= 0xFFFFFFFFFFFFFFUL) {
		m_u32DigitsOffsetDec = 17UL;
		m_u32DigitsOffsetHex = 14UL;
	}
	else {
		m_u32DigitsOffsetDec = 19UL;
		m_u32DigitsOffsetHex = 16UL;
	}
}

void CHexCtrl::Redo() {
	if (m_vecRedo.empty()) {
		return;
	}

	auto vecRedo = std::move(m_vecRedo.back());
	m_vecRedo.pop_back();
	const bool fWasOverwrite = (!vecRedo.empty() && vecRedo.front().eType == UNDO::EType::UNDO_OVERWRITE);

	if (fWasOverwrite) {
		VecHexSpan vecSpan;
		vecSpan.reserve(vecRedo.size());
		std::transform(vecRedo.begin(), vecRedo.end(), std::back_inserter(vecSpan), [](const UNDO& undo) {
			return HEXSPAN { undo.u64Offset, undo.vecData.size() }; });
		SnapshotDataForUndo(vecSpan);

		for (const auto& redo : vecRedo) {
			if (!WriteDataChunked({ redo.u64Offset, redo.vecData.size() }, redo.vecData)) {
				break;
			}
		}

		OnModifyData();
		RedrawImpl();
		return;
	}

	//Record compound UNDO entry without clearing m_vecRedo.
	if (m_vecUndo.size() >= 512U) {
		m_vecUndo.erase(m_vecUndo.begin(), m_vecUndo.begin() + 64U);
	}
	auto& vecUndoNew = m_vecUndo.emplace_back();

	const bool fReverse = (!vecRedo.empty() && vecRedo.front().eType == UNDO::EType::UNDO_INSERT);
	const auto lmbProcessRedo = [&](const UNDO& redo)->bool {
		if (redo.eType == UNDO::EType::UNDO_DELETE) {
			vecUndoNew.emplace_back(UNDO { .eType { UNDO::EType::UNDO_INSERT },
				.u64Offset { redo.u64Offset }, .u64Size { redo.vecData.size() } });
			return InsertDataImpl(redo.u64Offset, redo.vecData, false);
		}
		if (redo.eType == UNDO::EType::UNDO_INSERT) {
			const HEXSPAN hs { .ullOffset { redo.u64Offset }, .ullSize { redo.u64Size } };
			auto& undo = vecUndoNew.emplace_back(UNDO { .eType { UNDO::EType::UNDO_DELETE },
				.u64Offset { redo.u64Offset }, .u64Size { redo.u64Size } });
			undo.vecData.resize(static_cast<std::size_t>(redo.u64Size));
			if (!ReadDataChunked(hs, undo.vecData)) {
				m_vecUndo.pop_back();
				return false;
			}
			return DeleteDataImpl(hs, false);
		}
		return true;
		};

	if (fReverse) {
		for (const auto& redo : std::views::reverse(vecRedo)) {
			if (!lmbProcessRedo(redo)) { break; }
		}
	}
	else {
		for (const auto& redo : vecRedo) {
			if (!lmbProcessRedo(redo)) { break; }
		}
	}
}

void CHexCtrl::RedrawImpl() {
	if (!IsDrawable()) {
		return;
	}

	m_Wnd.RedrawWindow();
}

void CHexCtrl::ReplaceUnprintable(SpanWchar spnWstr, bool fASCII, bool fCRLF)const {
	//If fASCII is true, then only wchars in the 0x1F < ... < 0x7F range are considered printable.
	//If fCRLF is false, then CR(0x0D) and LF(0x0A) wchars remain untouched.
	if (fASCII) {
		std::ranges::replace_if(spnWstr, [fCRLF](wchar_t wch)noexcept {
			return (wch < 0x20 || wch > 0x7E) && (fCRLF || (wch != 0x0D && wch != 0x0A)); }, m_wchUnprintable);
	}
	else {
		for (std::size_t i = 0; i < spnWstr.size(); ++i) {
			const auto wch = spnWstr[i];
			if (wch >= 0x20 && wch <= 0x7E) { //Fast-path: printable ASCII (including L' ' spacer) is always printable.
				continue;
			}
			if (!fCRLF && (wch == 0x0D || wch == 0x0A)) {
				continue;
			}
			//Keep valid UTF-16 surrogate pairs intact.
			if (ut::IsUTF16HighSurrogate(wch) && (i + 1) < spnWstr.size() && ut::IsUTF16LowSurrogate(spnWstr[i + 1])) {
				++i;
				continue;
			}
			if (ut::IsUTF16Surrogate(wch) || !std::iswprint(wch)) {
				spnWstr[i] = m_wchUnprintable;
			}
		}
	}
}

void CHexCtrl::ScrollOffsetH(std::uint64_t u64Offset) {
	//Horizontally-only scrolls to a given offset.
	if (!m_ScrollH.IsVisible())
		return;

	const auto iCx = CalcHexAreaPosX(u64Offset);
	const auto rcClient = m_Wnd.GetClientRect();

	const auto ullCurrScrollH = m_ScrollH.GetScrollPos();
	auto ullNewScrollH { ullCurrScrollH };
	const auto iMaxClientX = rcClient.Width() - m_iSizeHexBytePx;
	const auto iAdditionalSpace { m_iSizeHexBytePx / 2 };
	if (iCx >= iMaxClientX) {
		ullNewScrollH += iCx - iMaxClientX + iAdditionalSpace;
	}
	else if (iCx < 0) {
		ullNewScrollH += iCx - iAdditionalSpace;
	}

	m_ScrollH.SetScrollPos(ullNewScrollH);
}

void CHexCtrl::SelAll() {
	if (!IsDataSetImpl())
		return;

	const HEXSPAN hs { .ullOffset { 0 }, .ullSize { GetDataSizeImpl() } };
	SetSelectionImpl({ &hs, 1 }); //Select all.
}

void CHexCtrl::SelAddDown() {
	const auto fHasSel = HasSelection();
	const auto ullSelStart = fHasSel ? m_Selection.GetFirstOffset() : m_u64CaretPos;
	const auto ullSelSize = fHasSel ? m_Selection.GetTotalSize() : 1;
	const auto dwCapacity = GetCapacityImpl();
	std::uint64_t u64Click { };
	std::uint64_t u64Start { };
	std::uint64_t u64Size { 0ULL };
	std::uint64_t u64NewPos { }; //Future pos of selection start.
	std::uint64_t u64OldPos { }; //Current pos of selection start.

	const auto lmbSelection = [&]() {
		if (ullSelStart == m_u64CursorPrev) {
			u64Click = u64Start = m_u64CursorPrev;
			u64Size = ullSelSize + dwCapacity;
			u64NewPos = u64Click + u64Size - 1;
			u64OldPos = u64NewPos - dwCapacity;
		}
		else if (ullSelStart < m_u64CursorPrev) {
			u64Click = m_u64CursorPrev;
			if (ullSelSize > dwCapacity) {
				u64Start = ullSelStart + dwCapacity;
				u64Size = ullSelSize - dwCapacity;
			}
			else {
				u64Start = u64Click;
				u64Size = 1;
			}
			u64OldPos = ullSelStart;
			u64NewPos = u64OldPos + dwCapacity;
		}
		};

	if (m_u64CaretPos == m_u64CursorPrev || m_u64CaretPos == ullSelStart || m_u64CaretPos == m_Selection.GetLastOffset()) {
		lmbSelection();
	}
	else {
		u64Click = u64Start = m_u64CaretPos;
		u64Size = 1;
	}

	if (u64Start + u64Size > GetDataSizeImpl()) { //To avoid overflow.
		u64Size = GetDataSizeImpl() - u64Start;
	}

	if (u64Size > 0) {
		m_u64CaretPos = u64Start;
		m_u64CursorPrev = u64Click;
		const HEXSPAN hs { .ullOffset { u64Start }, .ullSize { u64Size } };
		SetSelectionImpl({ &hs, 1 }, false);

		const auto stOld = IsOffsetVisible(u64OldPos);
		const auto stNew = IsOffsetVisible(u64NewPos);
		if (stNew.i8Vert != 0 && stOld.i8Vert == 0) {
			m_ScrollV.ScrollLineDown();
		}

		RedrawImpl();
		OnCaretPosChange(GetCaretPosImpl());
	}
}

void CHexCtrl::SelAddLeft() {
	const auto fHasSel = HasSelection();
	const auto ullSelStart = fHasSel ? m_Selection.GetFirstOffset() : m_u64CaretPos;
	const auto ullSelSize = fHasSel ? m_Selection.GetTotalSize() : 1;
	std::uint64_t ullClick { };
	std::uint64_t ullStart { };
	std::uint64_t ullSize { 0ULL };
	std::uint64_t ullNewPos { }; //Future pos of selection start.
	std::uint64_t ullOldPos { }; //Current pos of selection start.

	const auto lmbSelection = [&]() {
		if (ullSelStart == m_u64CursorPrev && ullSelSize > 1) {
			ullClick = ullStart = m_u64CursorPrev;
			ullSize = ullSelSize - 1;
			ullOldPos = ullStart + ullSize;
			ullNewPos = ullOldPos - 1;
		}
		else {
			ullClick = m_u64CursorPrev;
			ullStart = ullSelStart > 0 ? ullSelStart - 1 : 0;
			ullSize = ullSelStart > 0 ? ullSelSize + 1 : ullSelSize;
			ullNewPos = ullStart;
			ullOldPos = ullNewPos + 1;
		}
		};

	if (m_u64CaretPos == m_u64CursorPrev || m_u64CaretPos == ullSelStart || m_u64CaretPos == m_Selection.GetLastOffset()) {
		lmbSelection();
	}
	else {
		ullClick = ullStart = m_u64CaretPos;
		ullSize = 1;
	}

	if (ullSize > 0) {
		m_u64CaretPos = ullStart;
		m_u64CursorPrev = ullClick;
		const HEXSPAN hs { .ullOffset { ullStart }, .ullSize { ullSize } };
		SetSelectionImpl({ &hs, 1 }, false);

		const auto stOld = IsOffsetVisible(ullOldPos);
		const auto stNew = IsOffsetVisible(ullNewPos);
		if (stNew.i8Vert != 0 && stOld.i8Vert == 0) {
			m_ScrollV.ScrollLineUp();
		}
		else if (stNew.i8Horz != 0 && !IsCurTextArea()) { //Do not horz scroll when in text area.
			ScrollOffsetH(ullNewPos);
		}
		else {
			RedrawImpl();
		}
		OnCaretPosChange(GetCaretPosImpl());
	}
}

void CHexCtrl::SelAddRight() {
	const auto fHasSel = HasSelection();
	const auto ullSelStart = fHasSel ? m_Selection.GetFirstOffset() : m_u64CaretPos;
	const auto ullSelSize = fHasSel ? m_Selection.GetTotalSize() : 1;
	std::uint64_t ullClick { };
	std::uint64_t ullStart { };
	std::uint64_t ullSize { 0ULL };
	std::uint64_t ullNewPos { }; //Future pos of selection start.
	std::uint64_t ullOldPos { }; //Current pos of selection start.

	const auto lmbSelection = [&]() {
		if (ullSelStart == m_u64CursorPrev) {
			ullClick = ullStart = m_u64CursorPrev;
			ullSize = ullSelSize + 1;

			ullNewPos = ullClick + ullSize - 1;
			ullOldPos = ullNewPos - 1;
		}
		else {
			ullClick = m_u64CursorPrev;
			ullStart = ullSelStart + 1;
			ullSize = ullSelSize - 1;

			ullOldPos = ullSelStart;
			ullNewPos = ullOldPos + 1;
		}
		};

	if (m_u64CaretPos == m_u64CursorPrev || m_u64CaretPos == ullSelStart || m_u64CaretPos == m_Selection.GetLastOffset()) {
		lmbSelection();
	}
	else {
		ullClick = ullStart = m_u64CaretPos;
		ullSize = 1;
	}

	if (ullStart + ullSize > GetDataSizeImpl()) { //To avoid overflow.
		ullSize = GetDataSizeImpl() - ullStart;
	}

	if (ullSize > 0) {
		m_u64CaretPos = ullStart;
		m_u64CursorPrev = ullClick;
		const HEXSPAN hs { .ullOffset { ullStart }, .ullSize { ullSize } };
		SetSelectionImpl({ &hs, 1 }, false);

		const auto stOld = IsOffsetVisible(ullOldPos);
		const auto stNew = IsOffsetVisible(ullNewPos);
		if (stNew.i8Vert != 0 && stOld.i8Vert == 0) {
			m_ScrollV.ScrollLineDown();
		}
		else if (stNew.i8Horz != 0 && !IsCurTextArea()) { //Do not horz scroll when in text area.
			ScrollOffsetH(ullNewPos);
		}
		else {
			RedrawImpl();
		}
		OnCaretPosChange(GetCaretPosImpl());
	}
}

void CHexCtrl::SelAddUp() {
	const auto fHasSel = HasSelection();
	const auto ullSelStart = fHasSel ? m_Selection.GetFirstOffset() : m_u64CaretPos;
	const auto ullSelSize = fHasSel ? m_Selection.GetTotalSize() : 1;
	const auto dwCapacity = GetCapacityImpl();
	std::uint64_t ullClick { };
	std::uint64_t ullStart { };
	std::uint64_t ullSize { 0ULL };
	std::uint64_t ullNewPos { }; //Future pos of selection start.
	std::uint64_t ullOldPos { }; //Current pos of selection start.

	const auto lmbSelection = [&]() {
		if (ullSelStart < m_u64CursorPrev) {
			ullClick = m_u64CursorPrev;
			ullOldPos = ullSelStart;

			if (ullSelStart < dwCapacity) {
				ullSize = ullSelSize + ullSelStart;
				ullNewPos = ullOldPos;
			}
			else {
				ullStart = ullSelStart - dwCapacity;
				ullSize = ullSelSize + dwCapacity;
				ullNewPos = ullStart;
			}
		}
		else {
			ullClick = m_u64CursorPrev;
			if (ullSelSize > dwCapacity) {
				ullStart = ullClick;
				ullSize = ullSelSize - dwCapacity;
			}
			else if (ullSelSize > 1) {
				ullStart = ullClick;
				ullSize = 1;
			}
			else {
				ullStart = ullClick >= dwCapacity ? ullClick - dwCapacity : 0;
				ullSize = ullClick >= dwCapacity ? ullSelSize + dwCapacity : ullSelSize + ullSelStart;
			}

			ullOldPos = ullSelStart + ullSelSize - 1;
			ullNewPos = ullOldPos - dwCapacity;
		}
		};

	if (m_u64CaretPos == m_u64CursorPrev || m_u64CaretPos == ullSelStart || m_u64CaretPos == m_Selection.GetLastOffset()) {
		lmbSelection();
	}
	else {
		ullClick = ullStart = m_u64CaretPos;
		ullSize = 1;
	}

	if (ullSize > 0) {
		m_u64CaretPos = ullStart;
		m_u64CursorPrev = ullClick;
		const HEXSPAN hs { .ullOffset { ullStart }, .ullSize { ullSize } };
		SetSelectionImpl({ &hs, 1 }, false);

		const auto hvOld = IsOffsetVisible(ullOldPos);
		const auto hvNew = IsOffsetVisible(ullNewPos);
		if (hvNew.i8Vert != 0 && hvOld.i8Vert == 0) {
			m_ScrollV.ScrollLineUp();
		}

		RedrawImpl();
		OnCaretPosChange(GetCaretPosImpl());
	}
}

void CHexCtrl::SetCapacityImpl(std::uint32_t u32Capacity, bool fRedraw, bool fNotify) {
	if (IsAutoFitCapacityImpl()) {
		if (const auto rcClient = m_Wnd.GetClientRect(); !rcClient.IsRectEmpty()) {
			u32Capacity = CalcCapacityForWidth(rcClient.Width());
		}
	}

	if (u32Capacity < 1UL || u32Capacity > 100UL) { //Restrict capacity size in the [1-100] range.
		return;
	}

	const auto dwCurrCapacity = GetCapacityImpl();
	const auto dwMod = u32Capacity % m_u32GroupSize; //Setting the capacity according to the current data grouping size.

	if (u32Capacity < dwCurrCapacity) {
		u32Capacity -= dwMod;
	}
	else {
		u32Capacity += dwMod > 0 ? m_u32GroupSize - dwMod : 0; //Remaining part. Actual only if u32Mod > 0.
	}

	if (u32Capacity < m_u32GroupSize) {
		u32Capacity = m_u32GroupSize;
	}
	else if (u32Capacity > 100UL) { //100 is the maximum allowed capacity.
		u32Capacity -= m_u32GroupSize;
	}

	m_u32Capacity = u32Capacity;
	m_u32CapacityBlockSize = u32Capacity / 2;

	RecalcAll();

	if (fRedraw) {
		RedrawImpl();
	}

	if (fNotify && m_u32Capacity != dwCurrCapacity) {
		ParentNotify(HEXCTRL_MSG_SETCAPACITY);
	}
}

void CHexCtrl::SetCaretPosImpl(std::uint64_t u64Offset, bool fHighLow, bool fRedraw) {
	m_u64CaretPos = u64Offset;
	m_fCaretHigh = fHighLow;

	if (fRedraw) {
		RedrawImpl();
	}

	OnCaretPosChange(u64Offset);
}

void CHexCtrl::SetCodepageImpl(int iCodepage, bool fRedraw, bool fNotify) {
	if (iCodepage != -1 && iCodepage != 0) { //-1 - ASCII, 0 - UTF-16.
		CPINFOEXW cpi;
		if (::GetCPInfoExW(static_cast<UINT>(iCodepage), 0, &cpi) == FALSE) {
			ut::DBG_REPORT(L"Unsupported codepage.");
			iCodepage = -1;
			m_u32MaxChars = 1;
		}
		else {
			m_u32MaxChars = cpi.MaxCharSize;
		}
	}
	else {
		m_u32MaxChars = 1;
	}

	m_iCodePage = iCodepage;

	if (fRedraw) { RedrawImpl(); }
	if (fNotify) { ParentNotify(HEXCTRL_MSG_SETCODEPAGE); }
}

bool CHexCtrl::SetConfigImpl(std::wstring_view wsvPath) {
	using enum EHexCmd;
	//Mapping between stringified EHexCmd::* and its value-menuID pairs.
	const std::unordered_map<std::string_view, std::pair<EHexCmd, std::uint32_t>> umapCmdMenu {
		{ "CMD_SEARCH_DLG", { CMD_SEARCH_DLG, IDM_HEXCTRL_SEARCH_SEARCH } },
		{ "CMD_SEARCH_NEXT", { CMD_SEARCH_NEXT, IDM_HEXCTRL_SEARCH_NEXT } },
		{ "CMD_SEARCH_PREV", { CMD_SEARCH_PREV, IDM_HEXCTRL_SEARCH_PREV } },
		{ "CMD_NAV_GOTO_DLG", { CMD_NAV_GOTO_DLG, IDM_HEXCTRL_NAV_GOTO } },
		{ "CMD_NAV_REPFWD", { CMD_NAV_REPFWD, IDM_HEXCTRL_NAV_REPFWD } },
		{ "CMD_NAV_REPBKW", { CMD_NAV_REPBKW, IDM_HEXCTRL_NAV_REPBKW } },
		{ "CMD_NAV_DATABEG", { CMD_NAV_DATABEG, IDM_HEXCTRL_NAV_DATABEG } },
		{ "CMD_NAV_DATAEND", { CMD_NAV_DATAEND, IDM_HEXCTRL_NAV_DATAEND } },
		{ "CMD_NAV_PAGEBEG", { CMD_NAV_PAGEBEG, IDM_HEXCTRL_NAV_PAGEBEG } },
		{ "CMD_NAV_PAGEEND", { CMD_NAV_PAGEEND, IDM_HEXCTRL_NAV_PAGEEND } },
		{ "CMD_NAV_LINEBEG", { CMD_NAV_LINEBEG, IDM_HEXCTRL_NAV_LINEBEG } },
		{ "CMD_NAV_LINEEND", { CMD_NAV_LINEEND, IDM_HEXCTRL_NAV_LINEEND } },
		{ "CMD_GROUPDATA_BYTE", { CMD_GROUPDATA_BYTE, IDM_HEXCTRL_GROUPDATA_1BYTE } },
		{ "CMD_GROUPDATA_WORD", { CMD_GROUPDATA_WORD, IDM_HEXCTRL_GROUPDATA_2BYTE } },
		{ "CMD_GROUPDATA_DWORD", { CMD_GROUPDATA_DWORD, IDM_HEXCTRL_GROUPDATA_4BYTE } },
		{ "CMD_GROUPDATA_QWORD", { CMD_GROUPDATA_QWORD, IDM_HEXCTRL_GROUPDATA_8BYTE } },
		{ "CMD_GROUPDATA_INC", { CMD_GROUPDATA_INC, IDM_HEXCTRL_GROUPDATA_INC } },
		{ "CMD_GROUPDATA_DEC", { CMD_GROUPDATA_DEC, IDM_HEXCTRL_GROUPDATA_DEC } },
		{ "CMD_BKM_ADD", { CMD_BKM_ADD, IDM_HEXCTRL_BKM_ADD } },
		{ "CMD_BKM_REMOVE", { CMD_BKM_REMOVE, IDM_HEXCTRL_BKM_REMOVE } },
		{ "CMD_BKM_NEXT", { CMD_BKM_NEXT, IDM_HEXCTRL_BKM_GONEXT } },
		{ "CMD_BKM_PREV", { CMD_BKM_PREV, IDM_HEXCTRL_BKM_GOPREV } },
		{ "CMD_BKM_REMOVEALL", { CMD_BKM_REMOVEALL, IDM_HEXCTRL_BKM_REMOVEALL } },
		{ "CMD_BKM_DLG_MGR", { CMD_BKM_DLG_MGR, IDM_HEXCTRL_BKM_BKMMGR } },
		{ "CMD_CARET_INSERT", { CMD_CARET_INSERT, 0 } },
		{ "CMD_CARET_DELETE", { CMD_CARET_DELETE, 0 } },
		{ "CMD_CARET_BACKSPACE", { CMD_CARET_BACKSPACE, 0 } },
		{ "CMD_CLPBRD_COPY_HEX", { CMD_CLPBRD_COPY_HEX, IDM_HEXCTRL_CLPBRD_COPYHEX } },
		{ "CMD_CLPBRD_COPY_HEXLE", { CMD_CLPBRD_COPY_HEXLE, IDM_HEXCTRL_CLPBRD_COPYHEXLE } },
		{ "CMD_CLPBRD_COPY_HEXFMT", { CMD_CLPBRD_COPY_HEXFMT, IDM_HEXCTRL_CLPBRD_COPYHEXFMT } },
		{ "CMD_CLPBRD_COPY_TEXTCP", { CMD_CLPBRD_COPY_TEXTCP, IDM_HEXCTRL_CLPBRD_COPYTEXTCP } },
		{ "CMD_CLPBRD_COPY_BASE64", { CMD_CLPBRD_COPY_BASE64, IDM_HEXCTRL_CLPBRD_COPYBASE64 } },
		{ "CMD_CLPBRD_COPY_CARR", { CMD_CLPBRD_COPY_CARR, IDM_HEXCTRL_CLPBRD_COPYCARR } },
		{ "CMD_CLPBRD_COPY_GREPHEX", { CMD_CLPBRD_COPY_GREPHEX, IDM_HEXCTRL_CLPBRD_COPYGREPHEX } },
		{ "CMD_CLPBRD_COPY_PRNTSCRN", { CMD_CLPBRD_COPY_PRNTSCRN, IDM_HEXCTRL_CLPBRD_COPYPRNTSCRN } },
		{ "CMD_CLPBRD_COPY_OFFSET", { CMD_CLPBRD_COPY_OFFSET, IDM_HEXCTRL_CLPBRD_COPYCAROFF } },
		{ "CMD_CLPBRD_PASTE_HEX", { CMD_CLPBRD_PASTE_HEX, IDM_HEXCTRL_CLPBRD_PASTEHEX } },
		{ "CMD_CLPBRD_PASTE_TEXTUTF16", { CMD_CLPBRD_PASTE_TEXTUTF16, IDM_HEXCTRL_CLPBRD_PASTEUTF16 } },
		{ "CMD_CLPBRD_PASTE_TEXTCP", { CMD_CLPBRD_PASTE_TEXTCP, IDM_HEXCTRL_CLPBRD_PASTETEXTCP } },
		{ "CMD_MODIFY_OPERS_DLG", { CMD_MODIFY_OPERS_DLG, IDM_HEXCTRL_MODIFY_OPERS } },
		{ "CMD_MODIFY_FILLZEROS", { CMD_MODIFY_FILLZEROS, IDM_HEXCTRL_MODIFY_FILLZEROS } },
		{ "CMD_MODIFY_FILLDATA_DLG", { CMD_MODIFY_FILLDATA_DLG, IDM_HEXCTRL_MODIFY_FILLDATA } },
		{ "CMD_MODIFY_UNDO", { CMD_MODIFY_UNDO, IDM_HEXCTRL_MODIFY_UNDO } },
		{ "CMD_MODIFY_REDO", { CMD_MODIFY_REDO, IDM_HEXCTRL_MODIFY_REDO } },
		{ "CMD_SEL_MARKSTARTEND", { CMD_SEL_MARKSTARTEND, IDM_HEXCTRL_SEL_MARKSTARTEND } },
		{ "CMD_SEL_ALL", { CMD_SEL_ALL, IDM_HEXCTRL_SEL_ALL } },
		{ "CMD_SEL_ADDLEFT", { CMD_SEL_ADDLEFT, 0 } },
		{ "CMD_SEL_ADDRIGHT", { CMD_SEL_ADDRIGHT, 0 } },
		{ "CMD_SEL_ADDUP", { CMD_SEL_ADDUP, 0 } },
		{ "CMD_SEL_ADDDOWN", { CMD_SEL_ADDDOWN, 0 } },
		{ "CMD_DATAINTERP_DLG", { CMD_DATAINTERP_DLG, IDM_HEXCTRL_DATAINTERP } },
		{ "CMD_CODEPAGE_DLG", { CMD_CODEPAGE_DLG, IDM_HEXCTRL_TEXTCODEPAGE } },
		{ "CMD_APPEAR_FONT_DLG", { CMD_APPEAR_FONT_DLG, IDM_HEXCTRL_APPEAR_CHOOSEFONT } },
		{ "CMD_APPEAR_FONTINC", { CMD_APPEAR_FONTINC, IDM_HEXCTRL_APPEAR_INCFONT } },
		{ "CMD_APPEAR_FONTDEC", { CMD_APPEAR_FONTDEC, IDM_HEXCTRL_APPEAR_DECFONT } },
		{ "CMD_APPEAR_CAPACINC", { CMD_APPEAR_CAPACINC, IDM_HEXCTRL_APPEAR_INCCAPAC } },
		{ "CMD_APPEAR_CAPACDEC", { CMD_APPEAR_CAPACDEC, IDM_HEXCTRL_APPEAR_DECCAPAC } },
		{ "CMD_PRINT_DLG", { CMD_PRINT_DLG, IDM_HEXCTRL_OTHER_PRINT } },
		{ "CMD_ABOUT_DLG", { CMD_ABOUT_DLG, IDM_HEXCTRL_OTHER_ABOUT } },
		{ "CMD_CARET_LEFT", { CMD_CARET_LEFT, 0 } },
		{ "CMD_CARET_RIGHT", { CMD_CARET_RIGHT, 0 } },
		{ "CMD_CARET_UP", { CMD_CARET_UP, 0 } },
		{ "CMD_CARET_DOWN", { CMD_CARET_DOWN, 0 } },
		{ "CMD_SCROLL_CURSOR", { CMD_SCROLL_CURSOR, 0 } },
		{ "CMD_SCROLL_PAGEUP", { CMD_SCROLL_PAGEUP, 0 } },
		{ "CMD_SCROLL_PAGEDOWN", { CMD_SCROLL_PAGEDOWN, 0 } },
		{ "CMD_TEMPL_APPLYCURR", { CMD_TEMPL_APPLYCURR, IDM_HEXCTRL_TEMPL_APPLYCURR } },
		{ "CMD_TEMPL_DISAPPLY", { CMD_TEMPL_DISAPPLY, IDM_HEXCTRL_TEMPL_DISAPPLY } },
		{ "CMD_TEMPL_DISAPPALL", { CMD_TEMPL_DISAPPALL, IDM_HEXCTRL_TEMPL_DISAPPLYALL } },
		{ "CMD_TEMPL_DLG_MGR", { CMD_TEMPL_DLG_MGR, IDM_HEXCTRL_TEMPL_TEMPLMGR } }
	};

	//Mapping between JSON-data commands and actual keyboard codes, with names that appear in the menu.
	const std::unordered_map<std::string_view, std::pair<UINT, std::wstring_view>> umapKeys {
		{ { "ctrl" }, { VK_CONTROL, L"Ctrl" } },
		{ { "shift" }, { VK_SHIFT, L"Shift" } },
		{ { "alt" }, { VK_MENU, L"Alt" } },
		{ { "tab" }, { VK_TAB, L"Tab" } },
		{ { "enter" }, { VK_RETURN, L"Enter" } },
		{ { "esc" }, { VK_ESCAPE, L"Esc" } },
		{ { "space" }, { VK_SPACE, L"Space" } },
		{ { "backspace" }, { VK_BACK, L"Backspace" } },
		{ { "delete" }, { VK_DELETE, L"Delete" } },
		{ { "insert" }, { VK_INSERT, L"Insert" } },
		{ { "f1" }, { VK_F1, L"F1" } },
		{ { "f2" }, { VK_F2, L"F2" } },
		{ { "f3" }, { VK_F3, L"F3" } },
		{ { "f4" }, { VK_F4, L"F4" } },
		{ { "f5" }, { VK_F5, L"F5" } },
		{ { "f6" }, { VK_F6, L"F6" } },
		{ { "f7" }, { VK_F7, L"F7" } },
		{ { "f8" }, { VK_F8, L"F8" } },
		{ { "f9" }, { VK_F9, L"F9" } },
		{ { "f10" }, { VK_F10, L"F10" } },
		{ { "right" }, { VK_RIGHT, L"Right Arrow" } },
		{ { "left" }, { VK_LEFT, L"Left Arrow" } },
		{ { "up" }, { VK_UP, L"Up Arrow" } },
		{ { "down" }, { VK_DOWN, L"Down Arrow" } },
		{ { "pageup" }, { VK_PRIOR, L"PageUp" } },
		{ { "pagedown" }, { VK_NEXT, L"PageDown" } },
		{ { "home" }, { VK_HOME, L"Home" } },
		{ { "end" }, { VK_END, L"End" } },
		{ { "plus" }, { VK_OEM_PLUS, L"Plus" } },
		{ { "minus" }, { VK_OEM_MINUS, L"Minus" } },
		{ { "num_plus" }, { VK_ADD, L"Num Plus" } },
		{ { "num_minus" }, { VK_SUBTRACT, L"Num Minus" } },
		{ { "mouse_wheel_up" }, { s_u32VKMouseWheelUp, L"Mouse-Wheel Up" } },
		{ { "mouse_wheel_down" }, { s_u32VKMouseWheelDown, L"Mouse-Wheel Down" } },
		{ { "middle_button_down" }, { s_u32VKMiddleButtonDown, L"Middle Button Down" } }
	};

	//Filling m_vecKeyBind with ALL available commands/menus.
	//This is vital for ExecuteCmd to work properly.
	m_vecKeyBind.clear();
	m_vecKeyBind.reserve(umapCmdMenu.size());
	for (const auto& map : umapCmdMenu) {
		m_vecKeyBind.emplace_back(KEYBIND { .eCmd { map.second.first }, .wMenuID { static_cast<WORD>(map.second.second) } });
	}

	rapidjson::Document docJSON;
	if (wsvPath.empty()) { //Default IDR_HEXCTRL_JSON_KEYBIND.json, from resources.
		const auto hRes = ::FindResourceW(m_hInstRes, MAKEINTRESOURCEW(IDJ_HEXCTRL_KEYBIND), L"JSON");
		if (hRes == nullptr) {
			ut::DBG_REPORT(L"FindResourceW failed.");
			return false;
		}

		const auto hResData = ::LoadResource(m_hInstRes, hRes);
		if (hResData == nullptr) {
			ut::DBG_REPORT(L"LoadResource failed.");
			return false;
		}

		const auto uzSize = static_cast<std::size_t>(::SizeofResource(m_hInstRes, hRes));
		const auto pData = static_cast<const char*>(::LockResource(hResData));
		docJSON.Parse(pData, uzSize); //Parse all default keybindings.
		if (docJSON.HasParseError() || !docJSON.IsObject()) {
			ut::DBG_REPORT(L"docJSON.HasParseError().");
			return false;
		}

	}
	else if (std::ifstream ifs(std::wstring { wsvPath }); ifs.is_open()) {
		rapidjson::IStreamWrapper isw { ifs };
		if (docJSON.ParseStream(isw); docJSON.HasParseError() || !docJSON.IsObject()) {
			ut::DBG_REPORT(L"docJSON.HasParseError().");
			return false;
		}
	}
	else {
		ut::DBG_REPORT(L"Failed to open config file.");
		return false;
	}

	const auto lmbParseStr = [&](std::string_view sv)->std::optional<KEYBIND> {
		if (sv.empty())
			return { };

		KEYBIND kb;
		const auto uzSize = sv.size();
		std::size_t uzPosStart { 0 }; //Next position to start search for '+' sign.
		const auto zSubWords = std::count(sv.begin(), sv.end(), '+') + 1; //How many sub-words (divided by '+')?
		for (auto itSubWords = 0; itSubWords < zSubWords; ++itSubWords) {
			const auto uzPosNext = sv.find('+', uzPosStart);
			const auto uzSizeSubWord = uzPosNext == std::string_view::npos ? uzSize - uzPosStart : uzPosNext - uzPosStart;
			const auto svSubWord = sv.substr(uzPosStart, uzSizeSubWord);
			uzPosStart = uzPosNext + 1;

			if (svSubWord.size() == 1) {
				kb.uKey = static_cast<UCHAR>(std::toupper(svSubWord[0])); //Binding keys are in uppercase.
			}
			else if (const auto itKey = umapKeys.find(svSubWord); itKey != umapKeys.end()) {
				switch (const auto uChar = itKey->second.first; uChar) {
				case VK_CONTROL:
					kb.fCtrl = true;
					break;
				case VK_SHIFT:
					kb.fShift = true;
					break;
				case VK_MENU:
					kb.fAlt = true;
					break;
				default:
					kb.uKey = uChar;
				}
			}
		}

		return kb;
		};

	for (auto itMembers = docJSON.MemberBegin(); itMembers != docJSON.MemberEnd(); ++itMembers) { //JSON data iterating.
		if (const auto itCmd = umapCmdMenu.find(itMembers->name.GetString()); itCmd != umapCmdMenu.end()) {
			if (!itMembers->value.IsArray()) {
				continue;
			}

			for (auto itArrCurr = itMembers->value.Begin(); itArrCurr != itMembers->value.End(); ++itArrCurr) { //Array iterating.
				if (!itArrCurr->IsString()) {
					continue;
				}

				if (auto optKB = lmbParseStr(itArrCurr->GetString()); optKB) {
					optKB->eCmd = itCmd->second.first;
					optKB->wMenuID = static_cast<WORD>(itCmd->second.second);
					if (const auto itKB = std::find_if(m_vecKeyBind.begin(), m_vecKeyBind.end(),
						[&optKB](const KEYBIND& kb) { return kb.eCmd == optKB->eCmd; }); itKB != m_vecKeyBind.end()) {
						if (itKB->uKey == 0) {
							*itKB = *optKB; //Adding keybindings from JSON to m_vecKeyBind.
						}
						else {
							//If such command with some key from JSON already exist, we adding another one
							//same command but with a different key, like Ctrl+F/Ctrl+H for Search.
							m_vecKeyBind.emplace_back(*optKB);
						}
					}
				}
			}
		}
	}

	std::size_t i { 0 };
	for (const auto& vecKB : m_vecKeyBind) {
		//Check for previous same menu ID. To assign only one, first, keybinding for menu name.
		//With `"ctrl+f", "ctrl+h"` in JSON, only the "Ctrl+F" will be assigned as the menu name.
		const auto itEnd = m_vecKeyBind.begin() + i++;
		if (const auto itTmp = std::find_if(m_vecKeyBind.begin(), itEnd, [&](const KEYBIND& kb) {
			return kb.wMenuID == vecKB.wMenuID; });
			itTmp == itEnd && vecKB.wMenuID != 0 && vecKB.uKey != 0) {
			auto wstr = m_MenuMain.GetItemWstr(vecKB.wMenuID);
			if (const auto uzPos = wstr.find('\t'); uzPos != std::wstring::npos) {
				wstr.erase(uzPos);
			}

			wstr += L'\t';
			if (vecKB.fCtrl) {
				wstr += L"Ctrl+";
			}
			if (vecKB.fShift) {
				wstr += L"Shift+";
			}
			if (vecKB.fAlt) {
				wstr += L"Alt+";
			}

			//Search for any special key names: 'Tab', 'Enter', etc... If not found then it's just a char.
			if (const auto itUmap = std::find_if(umapKeys.begin(), umapKeys.end(), [&](const auto& map) {
				return map.second.first == vecKB.uKey; }); itUmap != umapKeys.end()) {
				wstr += itUmap->second.second;
			}
			else {
				wstr += static_cast<unsigned char>(vecKB.uKey);
			}

			m_MenuMain.SetItemWstr(vecKB.wMenuID, wstr); //Modify the menu with the new name, with shortcut appended.
		}
	}

	return true;
}

void CHexCtrl::SetDateInfoImpl(std::uint32_t u32Format, wchar_t wchSepar) {
	//u32Format: 0xFFFFFFFFUL = User default, 0 = MMddYYYY, 1 = ddMMYYYY, 2 = YYYYMMdd
	if (u32Format > 2 && u32Format != 0xFFFFFFFFUL) { ut::DBG_REPORT(L"Wrong format."); return; }

	if (u32Format == 0xFFFFFFFFUL) {
		//Determine current user locale-specific date format.
		if (::GetLocaleInfoEx(LOCALE_NAME_USER_DEFAULT, LOCALE_IDATE | LOCALE_RETURN_NUMBER,
			reinterpret_cast<LPWSTR>(&m_u32DateFormat), sizeof(m_u32DateFormat)) == 0) {
			ut::DBG_REPORT(L"GetLocaleInfoEx failed.");
		}
	}
	else {
		m_u32DateFormat = u32Format;
	}

	m_wchDateSepar = wchSepar == L'\0' ? L'/' : wchSepar;
}

void CHexCtrl::SetFontImpl(const LOGFONTW& lf, bool fMain, bool fRedraw, bool fNotify) {
	if (fMain) {
		::DeleteObject(m_hFntMain);
		m_hFntMain = ::CreateFontIndirectW(&lf);
	}
	else {
		::DeleteObject(m_hFntInfoBar);
		m_hFntInfoBar = ::CreateFontIndirectW(&lf);
	}

	RecalcAll();
	if (IsAutoFitCapacityImpl()) {
		SetCapacityImpl(GetCapacityImpl(), false, fNotify);
	}

	if (fRedraw) {
		RedrawImpl();
	}

	if (fNotify) { ParentNotify(HEXCTRL_MSG_SETFONT); }
}

void CHexCtrl::SetFontSizeInPoints(float flSizePoints, bool fMain) {
	if (flSizePoints < 4.F || flSizePoints > 64.F) //Prevent font size from being too small or too big.
		return;

	auto lf = GetFont(fMain);
	lf.lfHeight = -FontScaledPixelsFromPoints(flSizePoints);
	SetFont(lf, fMain);
}

void CHexCtrl::SetGroupSizeImpl(std::uint32_t u32Size, bool fRedraw, bool fNotify) {
	if (u32Size < 1U || u32Size > 64U) { //Restrict group size in the [1-64] range.
		return;
	}

	m_u32GroupSize = u32Size;

	//Getting the "Group Data" menu pointer independent of position.
	const auto menuMain = m_MenuMain.GetSubMenu(0);
	HMENU hMenuGroupData { };
	for (auto i = 0; i < menuMain.GetItemsCount(); ++i) {
		//Searching through all submenus whose first menuID is IDM_HEXCTRL_GROUPDATA_1BYTE.
		if (auto menuSub = menuMain.GetSubMenu(i); menuSub.IsMenu()) {
			if (menuSub.GetItemID(0) == IDM_HEXCTRL_GROUPDATA_1BYTE) {
				hMenuGroupData = menuSub.GetHMENU();
				break;
			}
		}
	}

	if (hMenuGroupData != nullptr) {
		//Unchecking all menus and checking only the currently selected.
		GDIUT::CMenu menuGroup(hMenuGroupData);
		for (auto iIDGroupData = 0; iIDGroupData < menuGroup.GetItemsCount(); ++iIDGroupData) {
			menuGroup.SetItemCheck(iIDGroupData, false, false);
		}

		UINT uIDToCheck { 0 };
		switch (u32Size) {
		case 1:
			uIDToCheck = IDM_HEXCTRL_GROUPDATA_1BYTE;
			break;
		case 2:
			uIDToCheck = IDM_HEXCTRL_GROUPDATA_2BYTE;
			break;
		case 4:
			uIDToCheck = IDM_HEXCTRL_GROUPDATA_4BYTE;
			break;
		case 8:
			uIDToCheck = IDM_HEXCTRL_GROUPDATA_8BYTE;
			break;
		default:
			break;
		}

		if (uIDToCheck != 0) {
			menuGroup.SetItemCheck(uIDToCheck, true);
		}
	}

	if (fNotify) {
		ParentNotify(HEXCTRL_MSG_SETGROUPSIZE);
	}

	SetCapacityImpl(m_u32Capacity, fRedraw, fNotify); //To recalc current representation.
}

void CHexCtrl::SetSelectionImpl(SpanCHexSpan spnSel, bool fRedraw, bool fHighlight) {
	m_Selection.SetSelection(spnSel, fHighlight);

	if (fRedraw) {
		RedrawImpl();
	}

	ParentNotify(HEXCTRL_MSG_SETSELECTION);
}

void CHexCtrl::SetScrollCursor(bool fSet) {
	m_fScrollCursor = fSet;

	if (fSet) {
		::GetCursorPos(m_ptScrollCursorClick);
		m_Wnd.SetTimer(s_uIDTScrollCursor, 20, nullptr);
	}
	else {
		m_Wnd.KillTimer(s_uIDTScrollCursor);
	}
}

void CHexCtrl::SetUnprintableCharImpl(wchar_t wch, bool fRedraw) {
	m_wchUnprintable = wch;
	if (fRedraw) { RedrawImpl(); }
}

void CHexCtrl::SnapshotDataForUndo(SpanCHexSpan spnHexSpan) {
	constexpr auto dwUndoMax { 512U }; //Undo's max limit.
	const auto u64TotalSize = std::accumulate(spnHexSpan.begin(), spnHexSpan.end(), std::uint64_t { 0 },
		[](std::uint64_t u64Summ, const HEXSPAN& hs) { return u64Summ + hs.ullSize; });

	//If modification exceeds max undo size (10MB), clear undo stack to keep history consistent.
	if (u64TotalSize > 1024ULL * 1024ULL * 10ULL) {
		m_vecUndo.clear();
		return;
	}

	//If Undo vec's size is exceeding Undo's max limit, remove first 64 snapshots (the oldest ones).
	if (m_vecUndo.size() >= static_cast<std::size_t>(dwUndoMax)) {
		const auto itFirst = m_vecUndo.begin();
		const auto itLast = itFirst + 64U;
		m_vecUndo.erase(itFirst, itLast);
	}

	//Making new Undo data snapshot.
	auto& vecUndo = m_vecUndo.emplace_back();

	try {
		vecUndo.reserve(spnHexSpan.size());
		for (const auto& hs : spnHexSpan) {
			auto& undo = vecUndo.emplace_back(UNDO { .u64Offset { hs.ullOffset } });
			undo.vecData.resize(static_cast<std::size_t>(hs.ullSize));
			if (!ReadDataChunked(hs, undo.vecData)) {
				m_vecUndo.clear();
				return;
			}
		}
	}
	catch (const std::bad_alloc&) {
		m_vecUndo.clear();
		m_vecRedo.clear();
		return;
	}
}

void CHexCtrl::TTTrackShow(bool fShow, bool fTimer, const wchar_t* pwszText) {
	//When fShow==true, the fTimer==true means to set a new timer for tooltip.
	//When fShow==false, the fTimer==true means that this call is from the WMTimer, and tooltip showing time has run out.

	const TTTOOLINFOW ti { .cbSize { sizeof(TTTOOLINFOW) }, .uFlags { TTF_TRACK }, .lpszText { const_cast<LPWSTR>(pwszText) } };
	if (fShow) {
		POINT ptCur;
		::GetCursorPos(&ptCur);
		m_WndTT.SendMsg(TTM_UPDATETIPTEXTW, 0, reinterpret_cast<LPARAM>(&ti));
		m_WndTT.SendMsg(TTM_TRACKPOSITION, 0, MAKELPARAM(ptCur.x - 5, ptCur.y - 25));

		if (fTimer) { //To track tooltip showing time.
			m_tmTT = std::chrono::steady_clock::now();
			m_Wnd.SetTimer(s_uIDTTooltip, 300, nullptr);
		}
	}
	else {
		//When hiding a tooltip by the timer event, we not nullify the pointer, because otherwise the tooltip
		//will be shown again after mouse movement, even if the cursor doesn't leave current tooltip's area.
		if (!fTimer) {
			m_pwszTTText = nullptr;
		}
		m_Wnd.KillTimer(s_uIDTTooltip);
	}
	m_WndTT.SendMsg(TTM_TRACKACTIVATE, fShow, reinterpret_cast<LPARAM>(&ti));
}

void CHexCtrl::Undo() {
	if (m_vecUndo.empty()) {
		return;
	}

	try {
		auto& vecRedo = m_vecRedo.emplace_back();
		vecRedo.reserve(m_vecUndo.back().size());

		const auto& vecUndoLast = m_vecUndo.back();
		const bool fReverse = (!vecUndoLast.empty() && vecUndoLast.front().eType == UNDO::EType::UNDO_DELETE);
		const auto lmbProcessUndo = [&](const UNDO& undo)->bool {
			switch (undo.eType) {
			case UNDO::EType::UNDO_OVERWRITE: {
				auto& redo = vecRedo.emplace_back(UNDO { .eType { UNDO::EType::UNDO_OVERWRITE },
					.u64Offset { undo.u64Offset }, .u64Size { undo.vecData.size() } });
				redo.vecData.resize(undo.vecData.size());

				const HEXSPAN hs { .ullOffset { undo.u64Offset }, .ullSize { undo.vecData.size() } };
				if (!ReadDataChunked(hs, redo.vecData) || !WriteDataChunked(hs, undo.vecData)) {
					return false;
				}
				break;
			}
			case UNDO::EType::UNDO_INSERT: {
				auto& redo = vecRedo.emplace_back(UNDO { .eType { UNDO::EType::UNDO_DELETE },
					.u64Offset { undo.u64Offset }, .u64Size { undo.u64Size } });
				redo.vecData.resize(static_cast<std::size_t>(undo.u64Size));

				const HEXSPAN hs { .ullOffset { undo.u64Offset }, .ullSize { undo.u64Size } };
				if (!ReadDataChunked(hs, redo.vecData) || !DeleteDataImpl(hs, false)) {
					return false;
				}
				break;
			}
			case UNDO::EType::UNDO_DELETE: {
				vecRedo.emplace_back(UNDO { .eType { UNDO::EType::UNDO_INSERT },
					.u64Offset { undo.u64Offset }, .u64Size { undo.vecData.size() } });

				if (!InsertDataImpl(undo.u64Offset, undo.vecData, false)) {
					return false;
				}
				break;
			}
			}
			return true;
			};

		if (fReverse) {
			for (const auto& undo : std::views::reverse(vecUndoLast)) {
				if (!lmbProcessUndo(undo)) { m_vecRedo.clear(); return; }
			}
		}
		else {
			for (const auto& undo : vecUndoLast) {
				if (!lmbProcessUndo(undo)) { m_vecRedo.clear(); return; }
			}
		}
	}
	catch (const std::bad_alloc&) {
		m_vecRedo.clear();
		return;
	}

	const bool fWasOverwrite = (m_vecUndo.back().front().eType == UNDO::EType::UNDO_OVERWRITE);
	m_vecUndo.pop_back();
	if (fWasOverwrite) {
		OnModifyData();
		RedrawImpl();
	}
}

void CHexCtrl::UpdateDPIScale() {
	m_flDPIScale = GDIUT::GetDPIScaleForHWND(m_Wnd);
}

auto CHexCtrl::WMChar(const MSG& msg)->LRESULT {
	const auto wChar = LOWORD(msg.wParam); //LOWORD holds wchar_t symbol.
	if (!IsDataSetImpl() || !IsMutableImpl() || !IsCurTextArea() || (::GetKeyState(VK_CONTROL) < 0)
		|| !std::iswprint(wChar))
		return 0;

	std::string strASCII; //ASCII char to set.
	//Keyboard Layout ID (locale identifier) for the current thread.
	const auto lcid = static_cast<LCID>(reinterpret_cast<DWORD_PTR>(::GetKeyboardLayout(0UL)) & 0xFFFFUL);
	UINT uANSICP { }; //ANSI CodePage ID.
	if (constexpr int iSize = sizeof(uANSICP) / sizeof(wchar_t);
		::GetLocaleInfoW(lcid, LOCALE_IDEFAULTANSICODEPAGE | LOCALE_RETURN_NUMBER,
			reinterpret_cast<LPWSTR>(&uANSICP), iSize) == iSize) { //ANSI code page for the current KLID (if any).
		//Convert input wchar symbol to ASCII char according to the current Keyboard ANSI code page.
		const std::wstring_view wsv(reinterpret_cast<const wchar_t*>(&wChar), 1);
		strASCII = ut::WstrToStr(wsv, uANSICP);
	}

	//Set converted char if conversion (wchar_t->ASCII_char) was made, or zero otherwise. 
	const std::byte bByteToSet = static_cast<std::byte>(!strASCII.empty() ? strASCII[0] : 0);
	if (IsInsertModeImpl() && IsResizableImpl()) {
		InsertDataImpl(GetCaretPosImpl(), { &bByteToSet, sizeof(bByteToSet) }, true);
		return 0;
	}

	ModifyData({ .spnOperData { &bByteToSet, sizeof(bByteToSet) }, .vecSpan { { GetCaretPosImpl(), 1 } } });
	CaretMoveRight();

	return 0;
}

auto CHexCtrl::WMCommand(const MSG& msg)->LRESULT {
	const auto wMenuID = LOWORD(msg.wParam);
	if (const auto opt = GetCommandFromMenu(wMenuID); opt) {
		ExecuteCmd(*opt);
		return 0;
	}

	//For a user defined custom menu we notify the parent window.
	ParentNotify(HEXMENUINFO { .hdr { m_Wnd, static_cast<UINT>(m_Wnd.GetDlgCtrlID()), HEXCTRL_MSG_MENUCLICK },
		.pt { m_stMenuClickedPt }, .wMenuID { wMenuID } });

	return 0;
}

auto CHexCtrl::WMContextMenu(const MSG& msg)->LRESULT {
	const POINT pt { .x { ut::GetXLPARAM(msg.lParam) }, .y { ut::GetYLPARAM(msg.lParam) } };

	//Notify parent that we are about to display a context menu.
	const HEXMENUINFO hmi { .hdr { m_Wnd, static_cast<UINT>(m_Wnd.GetDlgCtrlID()), HEXCTRL_MSG_CONTEXTMENU },
		.pt { m_stMenuClickedPt = pt }, .fShow { true } };
	ParentNotify(hmi);
	if (hmi.fShow) { //Parent window can disable context menu showing up.
		m_MenuMain.GetSubMenu(0).TrackPopupMenu(pt.x, pt.y, m_Wnd);
	}

	return 0;
}

auto CHexCtrl::WMDestroy()->LRESULT {
	//All these cleanups below are important when HexCtrl window is destroyed but IHexCtrl object
	//itself is still alive. The IHexCtrl object is alive until the IHexCtrl::Delete() method is called.
	//Child windows of the IHexCtrl (e.g. tooltips) will be destroyed automatically by Windows.

	//Note: The MSDN for the DestroyWindow clearly states that:
	//"If the specified window is a parent or owner window, DestroyWindow automatically destroys the associated 
	//child or owned windows when it destroys the parent or owner window. The function first destroys child or
	//owned windows, and then it destroys the parent or owner window."
	//But this doesn't seem to always be the case for owned dialog windows in some environments (mainly when 
	//IHexCtrl is a child of MFC's CView class).
	//These DestroyDlg calls is to make sure the dialogs are always properly destroyed.

	ClearData();
	m_DlgBkmMgr.DestroyDlg();
	m_DlgCodepage.DestroyDlg();
	m_DlgDataInterp.DestroyDlg();
	m_DlgModify.DestroyDlg();
	m_DlgGoTo.DestroyDlg();
	m_DlgSearch.DestroyDlg();
	m_DlgTemplMgr.DestroyDlg();
	m_DlgTemplMgr.RemoveAllTemplates(); //Templates could be loaded without creating the dialog itself.
	m_vecKeyBind.clear();
	m_vecUndo.clear();
	m_vecRedo.clear();
	m_vecCharsWidth.clear();
	m_umapMenuItems.clear();
	m_MenuMain.DestroyMenu();
	DeleteGDIObjects();
	m_ScrollV.DestroyWindow(); //Not a child of the IHexCtrl.
	m_ScrollH.DestroyWindow(); //Not a child of the IHexCtrl.
	ParentNotify(HEXCTRL_MSG_DESTROY);

	//If Delete() is called while the parent dialog is still alive (destroying the CHexCtrl C++ object 
	//before the control HWND receives WM_NCDESTROY), SubclassProc later will fire on WM_NCDESTROY
	//with a dangling 'this' pointer (uIDSubclass). 
	//Calling RemoveWindowSubclass here in WMDestroy prevents a use-after-free.
	if (m_fCustom) {
		::RemoveWindowSubclass(m_Wnd, SubclassProc, reinterpret_cast<UINT_PTR>(this));
	}

	m_fCreated = false;

	return 0;
}

auto CHexCtrl::WMDPIChangedAfterParent()->LRESULT {
	//Take the current font size, in points, with the old DPI.
	const auto flFontPointsMain = FontPointsFromScaledPixels(GetFontSizeInPixels(true));
	const auto flFontPointsInfo = FontPointsFromScaledPixels(GetFontSizeInPixels(false));

	UpdateDPIScale(); //Set new DPI scale.

	//Invoke all DPI dependent routines, with the new DPI.
	SetFontSizeInPoints(flFontPointsMain, true);
	SetFontSizeInPoints(flFontPointsInfo, false);
	CreateMenu();
	m_ScrollV.WMDPIChangedAfterParent();
	m_ScrollH.WMDPIChangedAfterParent();

	return 0;
}

auto CHexCtrl::WMEraseBkgnd([[maybe_unused]] const MSG& msg)->LRESULT {
	return 1; //An application should return nonzero if it erases the background, or zero otherwise.
}

auto CHexCtrl::WMGetDlgCode([[maybe_unused]] const MSG& msg)->LRESULT {
	return DLGC_WANTALLKEYS;
}

auto CHexCtrl::WMHelp([[maybe_unused]] const MSG& msg)->LRESULT {
	return TRUE;
}

auto CHexCtrl::WMHScroll([[maybe_unused]] const MSG& msg)->LRESULT {
	RedrawImpl();
	return 0;
}

auto CHexCtrl::WMInitMenuPopup(const MSG& msg)->LRESULT {
	using enum EHexCmd;
	//The LOWORD(lParam) specifies zero-based relative position of the menu, that opens drop-down menu or submenu.
	switch (LOWORD(msg.lParam)) {
	case 0:	//Search.
		m_MenuMain.EnableItem(IDM_HEXCTRL_SEARCH_SEARCH, IsCmdAvail(CMD_SEARCH_DLG));
		m_MenuMain.EnableItem(IDM_HEXCTRL_SEARCH_NEXT, IsCmdAvail(CMD_SEARCH_NEXT));
		m_MenuMain.EnableItem(IDM_HEXCTRL_SEARCH_PREV, IsCmdAvail(CMD_SEARCH_PREV));
		break;
	case 3:	//Navigation.
		m_MenuMain.EnableItem(IDM_HEXCTRL_NAV_GOTO, IsCmdAvail(CMD_NAV_GOTO_DLG));
		m_MenuMain.EnableItem(IDM_HEXCTRL_NAV_REPFWD, IsCmdAvail(CMD_NAV_REPFWD));
		m_MenuMain.EnableItem(IDM_HEXCTRL_NAV_REPBKW, IsCmdAvail(CMD_NAV_REPBKW));
		m_MenuMain.EnableItem(IDM_HEXCTRL_NAV_DATABEG, IsCmdAvail(CMD_NAV_DATABEG));
		m_MenuMain.EnableItem(IDM_HEXCTRL_NAV_DATAEND, IsCmdAvail(CMD_NAV_DATAEND));
		m_MenuMain.EnableItem(IDM_HEXCTRL_NAV_PAGEBEG, IsCmdAvail(CMD_NAV_PAGEBEG));
		m_MenuMain.EnableItem(IDM_HEXCTRL_NAV_PAGEEND, IsCmdAvail(CMD_NAV_PAGEEND));
		m_MenuMain.EnableItem(IDM_HEXCTRL_NAV_LINEBEG, IsCmdAvail(CMD_NAV_LINEBEG));
		m_MenuMain.EnableItem(IDM_HEXCTRL_NAV_LINEEND, IsCmdAvail(CMD_NAV_LINEEND));
		break;
	case 4:	//Bookmarks.
		m_MenuMain.EnableItem(IDM_HEXCTRL_BKM_ADD, IsCmdAvail(CMD_BKM_ADD));
		m_MenuMain.EnableItem(IDM_HEXCTRL_BKM_REMOVE, IsCmdAvail(CMD_BKM_REMOVE));
		m_MenuMain.EnableItem(IDM_HEXCTRL_BKM_GONEXT, IsCmdAvail(CMD_BKM_NEXT));
		m_MenuMain.EnableItem(IDM_HEXCTRL_BKM_GOPREV, IsCmdAvail(CMD_BKM_PREV));
		m_MenuMain.EnableItem(IDM_HEXCTRL_BKM_REMOVEALL, IsCmdAvail(CMD_BKM_REMOVEALL));
		m_MenuMain.EnableItem(IDM_HEXCTRL_BKM_BKMMGR, IsCmdAvail(CMD_BKM_DLG_MGR));
		break;
	case 5:	//Clipboard.
		m_MenuMain.EnableItem(IDM_HEXCTRL_CLPBRD_COPYHEX, IsCmdAvail(CMD_CLPBRD_COPY_HEX));
		m_MenuMain.EnableItem(IDM_HEXCTRL_CLPBRD_COPYHEXLE, IsCmdAvail(CMD_CLPBRD_COPY_HEXLE));
		m_MenuMain.EnableItem(IDM_HEXCTRL_CLPBRD_COPYHEXFMT, IsCmdAvail(CMD_CLPBRD_COPY_HEXFMT));
		m_MenuMain.EnableItem(IDM_HEXCTRL_CLPBRD_COPYTEXTCP, IsCmdAvail(CMD_CLPBRD_COPY_TEXTCP));
		m_MenuMain.EnableItem(IDM_HEXCTRL_CLPBRD_COPYBASE64, IsCmdAvail(CMD_CLPBRD_COPY_BASE64));
		m_MenuMain.EnableItem(IDM_HEXCTRL_CLPBRD_COPYCARR, IsCmdAvail(CMD_CLPBRD_COPY_CARR));
		m_MenuMain.EnableItem(IDM_HEXCTRL_CLPBRD_COPYGREPHEX, IsCmdAvail(CMD_CLPBRD_COPY_GREPHEX));
		m_MenuMain.EnableItem(IDM_HEXCTRL_CLPBRD_COPYPRNTSCRN, IsCmdAvail(CMD_CLPBRD_COPY_PRNTSCRN));
		m_MenuMain.EnableItem(IDM_HEXCTRL_CLPBRD_COPYCAROFF, IsCmdAvail(CMD_CLPBRD_COPY_OFFSET));
		m_MenuMain.EnableItem(IDM_HEXCTRL_CLPBRD_PASTEHEX, IsCmdAvail(CMD_CLPBRD_PASTE_HEX));
		m_MenuMain.EnableItem(IDM_HEXCTRL_CLPBRD_PASTEUTF16, IsCmdAvail(CMD_CLPBRD_PASTE_TEXTUTF16));
		m_MenuMain.EnableItem(IDM_HEXCTRL_CLPBRD_PASTETEXTCP, IsCmdAvail(CMD_CLPBRD_PASTE_TEXTCP));
		break;
	case 6: //Modify.
		m_MenuMain.EnableItem(IDM_HEXCTRL_MODIFY_FILLZEROS, IsCmdAvail(CMD_MODIFY_FILLZEROS));
		m_MenuMain.EnableItem(IDM_HEXCTRL_MODIFY_FILLDATA, IsCmdAvail(CMD_MODIFY_FILLDATA_DLG));
		m_MenuMain.EnableItem(IDM_HEXCTRL_MODIFY_OPERS, IsCmdAvail(CMD_MODIFY_OPERS_DLG));
		m_MenuMain.EnableItem(IDM_HEXCTRL_MODIFY_UNDO, IsCmdAvail(CMD_MODIFY_UNDO));
		m_MenuMain.EnableItem(IDM_HEXCTRL_MODIFY_REDO, IsCmdAvail(CMD_MODIFY_REDO));
		break;
	case 7: //Selection.
		m_MenuMain.EnableItem(IDM_HEXCTRL_SEL_MARKSTARTEND, IsCmdAvail(CMD_SEL_MARKSTARTEND));
		m_MenuMain.EnableItem(IDM_HEXCTRL_SEL_ALL, IsCmdAvail(CMD_SEL_ALL));
		break;
	case 8: //Templates.
		m_MenuMain.EnableItem(IDM_HEXCTRL_TEMPL_APPLYCURR, IsCmdAvail(CMD_TEMPL_APPLYCURR));
		m_MenuMain.EnableItem(IDM_HEXCTRL_TEMPL_DISAPPLY, IsCmdAvail(CMD_TEMPL_DISAPPLY));
		m_MenuMain.EnableItem(IDM_HEXCTRL_TEMPL_DISAPPLYALL, IsCmdAvail(CMD_TEMPL_DISAPPALL));
		m_MenuMain.EnableItem(IDM_HEXCTRL_TEMPL_TEMPLMGR, IsCmdAvail(CMD_TEMPL_DLG_MGR));
		break;
	case 9: //Data Presentation.
		m_MenuMain.EnableItem(IDM_HEXCTRL_DATAINTERP, IsCmdAvail(CMD_DATAINTERP_DLG));
		m_MenuMain.EnableItem(IDM_HEXCTRL_TEXTCODEPAGE, IsCmdAvail(CMD_CODEPAGE_DLG));
		break;
	default:
		break;
	}

	return 0;
}

auto CHexCtrl::WMKeyDown(const MSG& msg)->LRESULT {
	const auto wVKey = LOWORD(msg.wParam); //Virtual-key code (both: WM_KEYDOWN/WM_SYSKEYDOWN).

	//LORE: If some key combinations (e.g. Ctrl+Alt+Num Plus) do not work for seemingly no reason,
	//it might be due to global hotkeys hooks from some running app.
	if (const auto optCmd = GetCommandFromKey(wVKey, ::GetAsyncKeyState(VK_CONTROL) < 0,
		::GetAsyncKeyState(VK_SHIFT) < 0, ::GetAsyncKeyState(VK_MENU) < 0); optCmd) {
		ExecuteCmd(*optCmd);
		return 0;
	}

	//In case of unhandled WM_SYSKEYDOWN message we forward it to DefWindowProc.
	if (msg.message == WM_SYSKEYDOWN) {
		return GDIUT::DefWndProc(msg);
	}

	if (!IsDataSetImpl() || !IsMutableImpl() || IsCurTextArea())
		return 0;

	//If caret is in the Hex area then just one part (High/Low) of the byte must be changed.
	//Normalizing all input in the Hex area to only [0x0-0xF] range, allowing only [0-9], [A-F], [NUM0-NUM9].
	int iByteInput;
	if (wVKey >= '0' && wVKey <= '9') {
		iByteInput = wVKey - '0'; //'1' - '0' = 0x01.
	}
	else if (wVKey >= 'A' && wVKey <= 'F') {
		iByteInput = wVKey - 0x37; //'A' - 0x37 = 0x0A.
	}
	else if (wVKey >= VK_NUMPAD0 && wVKey <= VK_NUMPAD9) {
		iByteInput = wVKey - VK_NUMPAD0;
	}
	else {
		return 0;
	}

	const auto u64Caret = GetCaretPosImpl();
	if (IsInsertModeImpl() && IsResizableImpl() && m_fCaretHigh) {
		const auto bByteToInsert = static_cast<std::byte>(iByteInput << 4U);
		if (InsertDataImpl(u64Caret, { &bByteToInsert, sizeof(bByteToInsert) }, true)) {
			//AdjustMetadataOnInsert shifted m_u64CaretPos to u64Caret + 1; place caret on low nibble of inserted byte.
			SetCaretPosImpl(u64Caret, false, true);
		}
		return 0;
	}

	const auto u8ByteCurr = ut::GetIHexTData<std::uint8_t>(*this, GetCaretPosImpl());
	const auto bByteToSet = static_cast<std::byte>(m_fCaretHigh ? ((iByteInput << 4U) | (u8ByteCurr & 0x0FU))
		: ((iByteInput & 0x0FU) | (u8ByteCurr & 0xF0U)));
	ModifyData({ .eModifyMode { EHexModifyMode::MODIFY_ONCE }, .spnOperData { &bByteToSet, sizeof(bByteToSet) },
		.vecSpan { { GetCaretPosImpl(), 1 } } });
	CaretMoveRight();

	return 0;
}

auto CHexCtrl::WMKeyUp([[maybe_unused]] const MSG& msg)->LRESULT {
	if (!IsDataSetImpl())
		return 0;

	m_DlgDataInterp.UpdateData();

	return 0;
}

auto CHexCtrl::WMLButtonDblClk(const MSG& msg)->LRESULT {
	const POINT pt { .x { ut::GetXLPARAM(msg.lParam) }, .y { ut::GetYLPARAM(msg.lParam) } };

	if ((pt.x + static_cast<long>(m_ScrollH.GetScrollPos())) < m_iSecondVertLinePx) { //DblClick on "Offset" area.
		SetOffsetAsHex(!IsOffsetAsHexImpl());
	}
	else if (GetRectTextCaption().PtInRect(pt) != FALSE) { //DblClick on codepage caption area.
		ExecuteCmd(EHexCmd::CMD_CODEPAGE_DLG);
	}
	else if (const auto optHit = HitTest(pt); optHit && optHit->ullOffset < GetDataSizeImpl()) { //DblClick on hex/text area.
		m_fLMousePressed = true;
		m_u64CaretPos = optHit->ullOffset;
		m_fCursorTextArea = optHit->fIsText;
		if (!optHit->fIsText) {
			m_fCaretHigh = optHit->fIsHigh;
		}

		HEXSPAN hs;
		if (msg.wParam & MK_SHIFT) {
			const auto dwCapacity = GetCapacityImpl();
			hs.ullOffset = m_u64CursorPrev = m_u64CursorNow = m_u64CaretPos - (m_u64CaretPos % dwCapacity);
			hs.ullSize = dwCapacity;
		}
		else {
			m_fClickWithAlt = ::GetAsyncKeyState(VK_MENU) < 0;
			m_u64CursorPrev = m_u64CursorNow = m_u64CaretPos;
			hs.ullOffset = m_u64CaretPos;
			hs.ullSize = 1ULL;
		}

		SetSelectionImpl({ &hs, 1 });
		m_Wnd.SetCapture();
		OnCaretPosChange(GetCaretPosImpl());
	}

	return 0;
}

auto CHexCtrl::WMLButtonDown(const MSG& msg)->LRESULT {
	const POINT pt { .x { ut::GetXLPARAM(msg.lParam) }, .y { ut::GetYLPARAM(msg.lParam) } };

	m_Wnd.SetFocus(); //SetFocus is vital to give proper keyboard input to the main HexCtrl window.

	if (IsScrollCursor()) {
		SetScrollCursor(false);
		return 0;
	}

	const bool fHitActualByte = HitTest(pt).has_value();
	const auto optHit = HitTestOrEnd(pt, true, false);
	if (!optHit) {
		return 0;
	}

	m_fLMousePressed = true;
	m_fClickBelowEnd = !fHitActualByte;
	m_u64CursorNow = m_u64CaretPos = optHit->ullOffset;
	m_fCursorTextArea = optHit->fIsText;
	if (!optHit->fIsText) {
		m_fCaretHigh = optHit->fIsHigh;
	}

	m_fClickWithAlt = ::GetAsyncKeyState(VK_MENU) < 0;
	m_Wnd.SetCapture();

	VecHexSpan vecSel;
	if (msg.wParam & MK_SHIFT) {
		if (const auto u64DataSize = GetDataSizeImpl(); u64DataSize > 0) {
			const auto u64ClickClamped = (std::min)(m_u64CursorNow, u64DataSize - 1);
			const auto u64PrevClamped = (std::min)(m_u64CursorPrev, u64DataSize - 1);
			const auto u64SelStart = (std::min)(u64ClickClamped, u64PrevClamped);
			const auto u64SelEnd = (std::max)(u64ClickClamped, u64PrevClamped) + 1;
			vecSel.emplace_back(u64SelStart, u64SelEnd - u64SelStart);
		}
	}
	else {
		m_u64CursorPrev = m_u64CursorNow;
	}

	if (HasSelection() || !vecSel.empty()) { //To avoid set empty selection when it's already empty.
		SetSelectionImpl(vecSel);
	}
	else {
		RedrawImpl();
	}

	OnCaretPosChange(GetCaretPosImpl());

	return 0;
}

auto CHexCtrl::WMLButtonUp()->LRESULT {
	m_fLMousePressed = false;
	m_fClickBelowEnd = false;
	m_ScrollV.WMLButtonUp();
	m_ScrollH.WMLButtonUp();

	if (::GetCapture() == m_Wnd) {
		::ReleaseCapture();
	}

	return 0;
}

auto CHexCtrl::WMMButtonDown(const MSG& msg)->LRESULT {
	m_Wnd.SetFocus();
	const auto wFlags = GET_KEYSTATE_WPARAM(msg.wParam);

	if (const auto opt = GetCommandFromKey(s_u32VKMiddleButtonDown,
		wFlags & MK_CONTROL, wFlags & MK_SHIFT, false); opt) {
		ExecuteCmd(*opt);
	}

	return 0;
}

auto CHexCtrl::WMMouseMove(const MSG& msg)->LRESULT {
	const POINT pt { .x { ut::GetXLPARAM(msg.lParam) }, .y { ut::GetYLPARAM(msg.lParam) } };

	if (m_fLMousePressed) {
		if (m_fClickBelowEnd) {
			if (!HitTest(pt)) {
				return 0; //Still wiggling in empty space below the last line; do not select anything.
			}
			m_fClickBelowEnd = false; //Mouse entered actual data cells; allow normal drag-selection.
		}

		//If LMouse is pressed but cursor is outside of the client area (SetCapture() behavior).
		const auto rcClient = m_Wnd.GetClientRect();
		if (m_ScrollH.IsVisible()) { //Checking for scrollbars existence first.
			if (pt.x < rcClient.left) {
				m_ScrollH.ScrollLineLeft();
			}
			else if (pt.x >= rcClient.right) {
				m_ScrollH.ScrollLineRight();
			}
		}

		if (m_ScrollV.IsVisible()) {
			if (pt.y < m_iStartWorkAreaYPx) {
				m_ScrollV.ScrollLineUp();
			}
			else if (pt.y >= m_iEndWorkAreaPx) {
				m_ScrollV.ScrollLineDown();
			}
		}

		const auto optHit = HitTestOrEnd(pt, false, true);
		const auto u64DataSize = GetDataSizeImpl();
		//Checking if the current cursor pos is at the same byte's half
		//that it was at the previous WM_MOUSEMOVE event.
		//Making selection of the byte only if the cursor has crossed byte's halves.
		//Doesn't apply when moving in the Text area.
		if (!optHit || u64DataSize == 0 || optHit->ullOffset >= u64DataSize
			|| (optHit->ullOffset == m_u64CursorNow && m_fCaretHigh == optHit->fIsHigh && !optHit->fIsText)) {
			return 0;
		}

		m_u64CursorNow = optHit->ullOffset;
		const auto ullOffsetHit = optHit->ullOffset;
		const auto dwCapacity = GetCapacityImpl();
		const auto u64LastByte = u64DataSize - 1;
		const auto u64PrevClamped = (std::min)(m_u64CursorPrev, u64LastByte);
		std::uint64_t u64Click;
		std::uint64_t u64Start;
		std::uint64_t u64Size;
		std::uint64_t u64Lines;
		if (m_fClickWithAlt) { //Select block (with Alt).
			u64Click = u64PrevClamped;
			const std::uint32_t u32ModOffset = ullOffsetHit % dwCapacity;
			const std::uint32_t u32ModClick = u64Click % dwCapacity;
			if (ullOffsetHit >= u64Click) {
				if (u32ModOffset <= u32ModClick) {
					const auto dwModStart = u32ModClick - u32ModOffset;
					u64Start = u64Click - dwModStart;
					u64Size = dwModStart + 1;
				}
				else {
					u64Start = u64Click;
					u64Size = u32ModOffset - u32ModClick + 1;
				}
				u64Lines = (ullOffsetHit - u64Start) / dwCapacity + 1;
			}
			else {
				if (u32ModOffset <= u32ModClick) {
					u64Start = ullOffsetHit;
					u64Size = u32ModClick - u64Start % dwCapacity + 1;
				}
				else {
					const auto dwModStart = u32ModOffset - u32ModClick;
					u64Start = ullOffsetHit - dwModStart;
					u64Size = dwModStart + 1;
				}
				u64Lines = (u64Click - u64Start) / dwCapacity + 1;
			}
		}
		else {
			if (ullOffsetHit <= u64PrevClamped) {
				u64Click = u64PrevClamped;
				u64Start = ullOffsetHit;
				u64Size = u64Click - u64Start + 1;
			}
			else {
				u64Click = u64PrevClamped;
				u64Start = u64PrevClamped;
				u64Size = ullOffsetHit - u64Click + 1;
			}
			u64Lines = 1;
		}

		m_u64CursorPrev = u64Click;
		m_u64CaretPos = u64Start;
		VecHexSpan vecSel;
		vecSel.reserve(static_cast<std::size_t>(u64Lines));
		for (auto itLine = 0ULL; itLine < u64Lines; ++itLine) {
			vecSel.emplace_back(u64Start + (dwCapacity * itLine), u64Size);
		}
		SetSelectionImpl(vecSel);
	}
	else {
		const auto optHit = HitTest(pt);
		if (optHit && optHit->ullOffset < GetDataSizeImpl()) {
			if (const auto pBkm = m_DlgBkmMgr.HitTest(optHit->ullOffset);
				pBkm != nullptr && m_DlgBkmMgr.IsShowTooltips()) {
				const auto pwszBkmDesc = pBkm->wstrDesc.data();
				if (m_pwszTTText != pwszBkmDesc) {
					m_pwszTTText = pwszBkmDesc;
					TTTrackShow(true, true, m_pwszTTText);
				}
			}
			else if (const auto pField = m_DlgTemplMgr.HitTest(optHit->ullOffset);
				pField != nullptr && m_DlgTemplMgr.IsShowTooltips()) {
				const auto pwszFieldName = pField->wstrName.data();
				if (m_pwszTTText != pwszFieldName) {
					m_pwszTTText = pwszFieldName;
					TTTrackShow(true, true, m_pwszTTText);
				}
			}
			else if (m_pwszTTText != nullptr) {
				TTTrackShow(false, false);
			}
		}
		else {
			//If there is tooltip already shown, but cursor is outside of data chunks.
			if (m_pwszTTText != nullptr) {
				TTTrackShow(false, false);
			}
		}

		m_ScrollV.WMMouseMove(pt);
		m_ScrollH.WMMouseMove(pt);
	}

	return 0;
}

auto CHexCtrl::WMMouseWheel(const MSG& msg)->LRESULT {
	const auto uwDelta = GET_WHEEL_DELTA_WPARAM(msg.wParam);
	const auto wFlags = GET_KEYSTATE_WPARAM(msg.wParam);

	if (const auto opt = GetCommandFromKey(uwDelta > 0 ? s_u32VKMouseWheelUp : s_u32VKMouseWheelDown,
		wFlags & MK_CONTROL, wFlags & MK_SHIFT, false); opt) {
		ExecuteCmd(*opt);
	}

	return 0;
}

auto CHexCtrl::WMNCActivate([[maybe_unused]] const MSG& msg)->LRESULT {
	m_ScrollV.WMNCActivate();
	m_ScrollH.WMNCActivate();

	return TRUE;
}

auto CHexCtrl::WMNCCalcSize(const MSG& msg)->LRESULT {
	GDIUT::DefWndProc(msg);
	const auto pNCSP = reinterpret_cast<LPNCCALCSIZE_PARAMS>(msg.lParam);
	m_ScrollV.WMNCCalcSize(pNCSP);
	m_ScrollH.WMNCCalcSize(pNCSP);

	return 0;
}

auto CHexCtrl::WMNCPaint(const MSG& msg)->LRESULT {
	GDIUT::DefWndProc(msg);
	m_ScrollV.WMNCPaint();
	m_ScrollH.WMNCPaint();

	return 0;
}

auto CHexCtrl::WMPaint()->LRESULT {
	GDIUT::CPaintDC dcPaint(m_Wnd);

	if (!IsDrawable()) { //Control should not be rendered atm.
		return 0;
	}

	const auto rcClient = m_Wnd.GetClientRect();

	if (!IsCreated()) {
		dcPaint.FillSolidRect(rcClient, m_stColors.clrBk);
		dcPaint.SetTextColor(m_stColors.clrFontHex);
		dcPaint.SetBkColor(m_stColors.clrBkHex);
		dcPaint.TextOutW(1, 1, L"Call IHexCtrl::Create first.");
		return 0;
	}

	//To prevent drawing in too small window (can cause hangs).
	if (rcClient.IsRectEmpty() || rcClient.Height() <= m_iHeightTopRectPx + m_iHeightBottomOffAreaPx) {
		return 0;
	}

	//Drawing through CMemDC to avoid flickering.
	GDIUT::CMemDC dcMem(dcPaint, rcClient, m_BackBufferDC);
	DrawWindow(dcMem);
	DrawInfoBar(dcMem);

	if (!IsDataSetImpl()) {
		return 0;
	}

	const auto u64LineTop = GetTopLine();
	const auto u64LineBottom = GetBottomLine();
	if (u64LineBottom < u64LineTop) { //May happen at low window height, which is fine.
		return 0;
	}

	//Actual amount of lines, "u64LineBottom - u64LineTop" always shows one line less.
	auto iLines = static_cast<int>(u64LineBottom - u64LineTop) + 1;

	DrawOffsets(dcMem, u64LineTop, iLines);
	const auto [wsvHex, wsvText] = BuildDataToDraw(u64LineTop, iLines);
	assert(wsvHex.size() >= wsvText.size() * 2);
	DrawHexText(dcMem, u64LineTop, iLines, wsvHex, wsvText);
	DrawTemplates(dcMem, u64LineTop, iLines, wsvHex, wsvText);
	DrawBookmarks(dcMem, u64LineTop, iLines, wsvHex, wsvText);
	DrawSelection(dcMem, u64LineTop, iLines, wsvHex, wsvText);
	DrawSelHighlight(dcMem, u64LineTop, iLines, wsvHex, wsvText);
	DrawCaret(dcMem, u64LineTop, iLines, wsvHex, wsvText);
	DrawDataInterp(dcMem, u64LineTop, iLines, wsvHex, wsvText);
	DrawPageLines(dcMem, u64LineTop, iLines);

	return 0;
}

auto CHexCtrl::WMRButtonDown([[maybe_unused]] const MSG& msg)->LRESULT {
	if (IsScrollCursor()) {
		SetScrollCursor(false);
		return 0;
	}

	return 0;
}

auto CHexCtrl::WMSetCursor(const MSG& msg)->LRESULT {
	if (IsScrollCursor()) {
		static const auto hCurScroll = static_cast<HCURSOR>(::LoadImageW(nullptr, MAKEINTRESOURCEW(32654),
			IMAGE_CURSOR, 0, 0, LR_DEFAULTSIZE | LR_SHARED)); //Standard Windows scrolling cursor.
		::SetCursor(hCurScroll);
		return TRUE;
	}

	const auto wHitTest = LOWORD(msg.lParam);
	const auto wMessage = HIWORD(msg.lParam);
	m_ScrollV.WMSetCursor(wHitTest, wMessage);
	m_ScrollH.WMSetCursor(wHitTest, wMessage);

	return GDIUT::DefWndProc(msg); //To set the default cursor.
}

auto CHexCtrl::WMSetFocus([[maybe_unused]] const MSG& msg)->LRESULT {
	m_DlgDataInterp.DisableHighlight();

	return 0;
}

auto CHexCtrl::WMSize(const MSG& msg)->LRESULT {
	if (!IsCreated()) {
		return 0;
	}

	const auto wWidth = LOWORD(msg.lParam);
	const auto wHeight = HIWORD(msg.lParam);
	RecalcClientArea(wWidth, wHeight);
	m_ScrollV.SetScrollPageSize(GetScrollPageSize());

	if (IsAutoFitCapacityImpl()) {
		SetCapacityImpl(GetCapacityImpl());
	}

	return 0;
}

auto CHexCtrl::WMTimer(const MSG& msg)->LRESULT {
	const auto uIDTimer = msg.wParam;

	if (uIDTimer == s_uIDTTooltip) {
		constexpr auto dMSToShow { 5000.0 }; //How many ms to show tooltips.
		auto rcClient = m_Wnd.GetClientRect();
		m_Wnd.ClientToScreen(rcClient);
		GDIUT::CPoint ptCur;
		::GetCursorPos(ptCur);

		if (!rcClient.PtInRect(ptCur)) { //Check if cursor has left the client rect.
			TTTrackShow(false, false);
		}
		else if (const auto msElapsed = std::chrono::duration<double, std::milli>
			(std::chrono::steady_clock::now() - m_tmTT).count();
			msElapsed >= dMSToShow) { //Check if more than dMSToShow ms have passed since toolip is shown.
			TTTrackShow(false, true);
		}

		return 0;
	}

	if (uIDTimer == s_uIDTScrollCursor) {
		GDIUT::CPoint ptCur;
		::GetCursorPos(ptCur);
		constexpr auto flSlowFactor = 4.F; //For scrolling slowly, for every segment.

		//Segment size in pixels for cursor to move, to accelerate against.
		const auto iSegmentPx = static_cast<int>(20 * GetDPIScale());
		const auto iSegmentsY = (ptCur.y - m_ptScrollCursorClick.y) / iSegmentPx; //How many vertical segments away from click.
		const auto i64NewScrollY = static_cast<std::int64_t>(m_ScrollV.GetScrollPos()
			+ m_ScrollV.GetScrollLineSize() / flSlowFactor * iSegmentsY);
		m_ScrollV.SetScrollPos(i64NewScrollY);
		const auto iSegmentsX = (ptCur.x - m_ptScrollCursorClick.x) / iSegmentPx; //How many horizontal segments away from click.
		const auto i64NewScrollX = static_cast<std::int64_t>(m_ScrollH.GetScrollPos()
			+ m_ScrollH.GetScrollLineSize() / flSlowFactor * iSegmentsX);
		m_ScrollH.SetScrollPos(i64NewScrollX);

		return 0;
	}

	return GDIUT::DefWndProc(msg);
}

auto CHexCtrl::WMVScroll([[maybe_unused]] const MSG& msg)->LRESULT {
	bool fRedraw { true };
	if (m_stData.fHighLatency) {
		fRedraw = m_ScrollV.IsThumbReleased();
		if (!fRedraw) {
			const auto wstrOffset = (IsOffsetAsHexImpl() ? L"Offset: 0x" : L"Offset: ") + OffsetToWstr(GetTopLine() * GetCapacityImpl());
			TTTrackShow(true, false, wstrOffset.data());
		}
		else {
			TTTrackShow(false, false);
		}
	}

	if (fRedraw) {
		RedrawImpl();
	}

	return 0;
}

bool CHexCtrl::WriteDataChunked(HEXSPAN hs, SpanCByte spnSrc)const {
	assert(spnSrc.size() >= hs.ullSize);
	return ModifyDataChunked(hs, [&](SpanByte spnData, std::uint64_t u64OffsetLocal) {
		std::copy_n(spnSrc.data() + static_cast<std::size_t>(u64OffsetLocal), spnData.size(), spnData.data());
	}, 1);
}

bool CHexCtrl::IsOperationSafe(const HEXMODIFY& hm) {
	const auto u32TypeSize = OperDataTypeToSize(hm.eDataType);
	if (u32TypeSize == 0) {
		return false;
	}

	if (!ut::IsUnaryOper(hm.eOperMode) && hm.spnOperData.size() < u32TypeSize) {
		ut::DBG_REPORT(L"Operation data size is smaller than data type size.");
		return false;
	}

	return true;
}

auto CHexCtrl::OperDataTypeToSize(EHexDataType eDataType)->std::uint32_t {
	using enum EHexDataType;
	switch (eDataType) {
	case DATA_INT8:
	case DATA_UINT8:
		return sizeof(std::uint8_t);
	case DATA_INT16:
	case DATA_UINT16:
		return sizeof(std::uint16_t);
	case DATA_INT32:
	case DATA_UINT32:
	case DATA_FLOAT:
		return sizeof(std::uint32_t);
	case DATA_INT64:
	case DATA_UINT64:
	case DATA_DOUBLE:
		return sizeof(std::uint64_t);
	default:
		ut::DBG_REPORT(L"Unknown data type.");
		return 0;
	}
}

void CHexCtrl::ModifyOperScalar(std::byte* pData, const HEXMODIFY& hm, [[maybe_unused]] SpanCByte) {
	assert(pData != nullptr);
	assert(IsOperationSafe(hm));

	using enum EHexDataType;
	using enum EHexOperMode;
	constexpr auto lmbOperScalarT = []<typename T>(T * pData, const HEXMODIFY & hm) {
		using UIntT = std::conditional_t<sizeof(T) == 1, std::uint8_t,
			std::conditional_t<sizeof(T) == 2, std::uint16_t,
			std::conditional_t<sizeof(T) == 4, std::uint32_t, std::uint64_t>>>;

		UIntT uRaw { };
		std::memcpy(&uRaw, pData, sizeof(T));
		const T tOperData = ut::IsUnaryOper(hm.eOperMode) ? T { } : ut::LoadUnaligned<T>(hm.spnOperData.data());

		if (hm.fBigEndian) {
			uRaw = ut::ByteSwap(uRaw);
		}
		auto tData = std::bit_cast<T>(uRaw);

		if constexpr (std::is_integral_v<T>) { //Operations only for integral types.
			switch (hm.eOperMode) {
			case OPER_OR:
				tData |= tOperData;
				break;
			case OPER_XOR:
				tData ^= tOperData;
				break;
			case OPER_AND:
				tData &= tOperData;
				break;
			case OPER_NOT:
				tData = ~tData;
				break;
			case OPER_SHL:
				if (tOperData < 1) { return; }
				tData <<= tOperData;
				break;
			case OPER_SHR:
				if (tOperData < 1) { return; }
				tData >>= tOperData;
				break;
			case OPER_ROTL:
				tData = std::rotl(static_cast<std::make_unsigned_t<T>>(tData), static_cast<const int>(tOperData));
				break;
			case OPER_ROTR:
				tData = std::rotr(static_cast<std::make_unsigned_t<T>>(tData), static_cast<const int>(tOperData));
				break;
			case OPER_BITREV:
				tData = ut::BitReverse(tData);
				break;
			default:
				break;
			}
		}

		switch (hm.eOperMode) { //Operations for integral and floating types.
		case OPER_ASSIGN: //Implemented as MODIFY_REPEAT.
			return;
		case OPER_ADD:
			tData += tOperData;
			break;
		case OPER_SUB:
			tData -= tOperData;
			break;
		case OPER_MUL:
			tData *= tOperData;
			break;
		case OPER_DIV:
			if (tOperData == 0) { return; }
			tData /= tOperData;
			break;
		case OPER_CLAMP_MIN:
			if constexpr (std::is_floating_point_v<T>) {
				tData = std::fmax(tData, tOperData);
			}
			else {
				tData = (std::max)(tData, tOperData);
			}
			break;
		case OPER_CLAMP_MAX:
			if constexpr (std::is_floating_point_v<T>) {
				tData = std::fmin(tData, tOperData);
			}
			else {
				tData = (std::min)(tData, tOperData);
			}
			break;
		case OPER_SWAP:
			tData = std::bit_cast<T>(ut::ByteSwap(std::bit_cast<UIntT>(tData)));
			break;
		default:
			break;
		}

		auto uOut = std::bit_cast<UIntT>(tData);
		if (hm.fBigEndian) { //Swap bytes back.
			uOut = ut::ByteSwap(uOut);
		}

		std::memcpy(pData, &uOut, sizeof(T));
	};

	switch (hm.eDataType) {
	case DATA_INT8:   lmbOperScalarT(reinterpret_cast<std::int8_t*>(pData), hm); break;
	case DATA_UINT8:  lmbOperScalarT(reinterpret_cast<std::uint8_t*>(pData), hm); break;
	case DATA_INT16:  lmbOperScalarT(reinterpret_cast<std::int16_t*>(pData), hm); break;
	case DATA_UINT16: lmbOperScalarT(reinterpret_cast<std::uint16_t*>(pData), hm); break;
	case DATA_INT32:  lmbOperScalarT(reinterpret_cast<std::int32_t*>(pData), hm); break;
	case DATA_UINT32: lmbOperScalarT(reinterpret_cast<std::uint32_t*>(pData), hm); break;
	case DATA_INT64:  lmbOperScalarT(reinterpret_cast<std::int64_t*>(pData), hm); break;
	case DATA_UINT64: lmbOperScalarT(reinterpret_cast<std::uint64_t*>(pData), hm); break;
	case DATA_FLOAT:  lmbOperScalarT(reinterpret_cast<float*>(pData), hm); break;
	case DATA_DOUBLE: lmbOperScalarT(reinterpret_cast<double*>(pData), hm); break;
	default: break;
	}
}

auto CHexCtrl::SubclassProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam,
	UINT_PTR uIDSubclass, [[maybe_unused]] DWORD_PTR dwRefData) -> LRESULT {
	if (uMsg == WM_NCDESTROY) {
		::RemoveWindowSubclass(hWnd, SubclassProc, uIDSubclass);
	}

	const auto pHexCtrl = reinterpret_cast<CHexCtrl*>(uIDSubclass);
	return pHexCtrl->ProcessMsg({ .hwnd { hWnd }, .message { uMsg }, .wParam { wParam }, .lParam { lParam } });
}