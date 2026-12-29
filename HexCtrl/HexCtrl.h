/****************************************************************************************
* Copyright © 2018-present Jovibor https://github.com/jovibor/                          *
* Hex Control for Windows applications.                                                 *
* Official git repository: https://github.com/jovibor/HexCtrl/                          *
* This software is available under "The HexCtrl License", see the LICENSE file.         *
****************************************************************************************/
#pragma once
#include <Windows.h>
#include <compare>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <tuple>
#include <vector>

#if !defined(__cpp_lib_format) || !defined(__cpp_lib_span) || !defined(__cpp_lib_bit_cast)
#error "C++20 compliant compiler is required for HexCtrl."
#endif

#ifndef HEXCTRLAPI
#define	HEXCTRLAPI
#endif

namespace HEXCTRL {
	constexpr auto HEXCTRL_VERSION_MAJOR = 3;
	constexpr auto HEXCTRL_VERSION_MINOR = 11;
	constexpr auto HEXCTRL_VERSION_PATCH = 0;

	using SpanByte = std::span<std::byte>;
	using SpanCByte = std::span<const std::byte>;

	/********************************************************************************************
	* EHexCmd: Enum of the commands that can be executed within HexCtrl via the ExecuteCmd.     *
	********************************************************************************************/
	enum class EHexCmd : std::uint8_t {
		CMD_SEARCH_DLG = 0x01, CMD_SEARCH_NEXT, CMD_SEARCH_PREV, CMD_GROUPDATA_BYTE,
		CMD_GROUPDATA_WORD, CMD_GROUPDATA_DWORD, CMD_GROUPDATA_QWORD, CMD_GROUPDATA_INC,
		CMD_GROUPDATA_DEC, CMD_NAV_GOTO_DLG, CMD_NAV_REPFWD, CMD_NAV_REPBKW, CMD_NAV_DATABEG,
		CMD_NAV_DATAEND, CMD_NAV_PAGEBEG, CMD_NAV_PAGEEND, CMD_NAV_LINEBEG, CMD_NAV_LINEEND,
		CMD_BKM_ADD, CMD_BKM_REMOVE, CMD_BKM_NEXT, CMD_BKM_PREV, CMD_BKM_REMOVEALL, CMD_BKM_DLG_MGR,
		CMD_CLPBRD_COPY_HEX, CMD_CLPBRD_COPY_HEXLE, CMD_CLPBRD_COPY_HEXFMT, CMD_CLPBRD_COPY_TEXT,
		CMD_CLPBRD_COPY_BASE64, CMD_CLPBRD_COPY_CARR, CMD_CLPBRD_COPY_GREPHEX, CMD_CLPBRD_COPY_PRNTSCRN,
		CMD_CLPBRD_COPY_CAROFFSET, CMD_CLPBRD_PASTE_HEX, CMD_CLPBRD_PASTE_TEXT, CMD_CLPBRD_PASTE_TEXTUTF16,
		CMD_MODIFY_OPERS_DLG, CMD_MODIFY_FILLZEROS, CMD_MODIFY_FILLDATA_DLG, CMD_MODIFY_UNDO,
		CMD_MODIFY_REDO, CMD_SEL_MARKSTARTEND, CMD_SEL_ALL, CMD_SEL_ADDLEFT, CMD_SEL_ADDRIGHT,
		CMD_SEL_ADDUP, CMD_SEL_ADDDOWN, CMD_DATAINTERP_DLG, CMD_CODEPAGE_DLG, CMD_APPEAR_FONT_DLG,
		CMD_APPEAR_FONTINC, CMD_APPEAR_FONTDEC, CMD_APPEAR_CAPACINC, CMD_APPEAR_CAPACDEC,
		CMD_APPEAR_AUTOFITCAPAC, CMD_APPEAR_HGLMODIFIED, CMD_APPEAR_DARKTHEME, CMD_PRINT_DLG, CMD_ABOUT_DLG,
		CMD_CARET_LEFT, CMD_CARET_RIGHT, CMD_CARET_UP, CMD_CARET_DOWN, CMD_SCROLL_CURSOR, CMD_SCROLL_PAGEUP,
		CMD_SCROLL_PAGEDOWN, CMD_CARET_INSERT, CMD_CARET_DELETE, CMD_CARET_BACKSPACE, CMD_TEMPL_APPLYCURR,
		CMD_TEMPL_DISAPPLY, CMD_TEMPL_DISAPPALL, CMD_TEMPL_DLG_MGR
	};

	/********************************************************************************************
	* EHexWnd: HexCtrl's internal windows.                                                      *
	********************************************************************************************/
	enum class EHexWnd : std::uint8_t {
		WND_MAIN, DLG_BKMMGR, DLG_DATAINTERP, DLG_MODIFY,
		DLG_SEARCH, DLG_CODEPAGE, DLG_GOTO, DLG_TEMPLMGR
	};

	/********************************************************************************************
	* EHexDlgItem: HexCtrl's internal dialogs' items.                                           *
	********************************************************************************************/
	enum class EHexDlgItem : std::uint8_t {
		BKMMGR_CHK_HEX, BKMMGR_CHK_TT, DATAINTERP_CHK_HEX, DATAINTERP_CHK_BE, TEMPLMGR_CHK_MIN,
		TEMPLMGR_CHK_TT, TEMPLMGR_CHK_HGL, TEMPLMGR_CHK_HEX, TEMPLMGR_CHK_SWAP, SEARCH_COMBO_FIND,
		SEARCH_COMBO_REPLACE, SEARCH_EDIT_START, SEARCH_EDIT_STEP, SEARCH_EDIT_RNGBEG,
		SEARCH_EDIT_RNGEND, SEARCH_EDIT_LIMIT, SEARCH_EDIT_WILDCARD, FILLDATA_COMBO_DATA
	};

	/********************************************************************************************
	* EHexMenuItem: HexCtrl's menu items.                                                       *
	********************************************************************************************/
	enum class EHexMenuItem : std::uint8_t {
		IDM_SEARCH_POPUP = 0x01, IDM_SEARCH_SEARCH, IDM_SEARCH_NEXT, IDM_SEARCH_PREV,
		IDM_GROUPDATA_POPUP, IDM_GROUPDATA_1BYTE, IDM_GROUPDATA_2BYTE, IDM_GROUPDATA_4BYTE,
		IDM_GROUPDATA_8BYTE, IDM_GROUPDATA_INC, IDM_GROUPDATA_DEC, IDM_NAV_POPUP,
		IDM_NAV_GOTO, IDM_NAV_REPFWD, IDM_NAV_REPBKW, IDM_NAV_DATABEG, IDM_NAV_DATAEND,
		IDM_NAV_PAGEBEG, IDM_NAV_PAGEEND, IDM_NAV_LINEBEG, IDM_NAV_LINEEND, IDM_BKM_POPUP,
		IDM_BKM_ADD, IDM_BKM_REMOVE, IDM_BKM_GONEXT, IDM_BKM_GOPREV, IDM_BKM_REMOVEALL,
		IDM_BKM_BKMMGR, IDM_CLPBRD_POPUP, IDM_CLPBRD_COPYHEX, IDM_CLPBRD_COPYHEXLE,
		IDM_CLPBRD_COPYHEXFMT, IDM_CLPBRD_COPYTEXT, IDM_CLPBRD_COPYBASE64, IDM_CLPBRD_COPYCARR,
		IDM_CLPBRD_COPYGREPHEX, IDM_CLPBRD_COPYPRNTSCRN, IDM_CLPBRD_COPYCAROFFSET, IDM_CLPBRD_PASTEHEX,
		IDM_CLPBRD_PASTETEXT, IDM_CLPBRD_PASTETEXTUTF16, IDM_MODIFY_POPUP, IDM_MODIFY_OPERS,
		IDM_MODIFY_FILLZEROS, IDM_MODIFY_FILLDATA, IDM_MODIFY_UNDO, IDM_MODIFY_REDO, IDM_SEL_POPUP,
		IDM_SEL_MARKSTARTEND, IDM_SEL_SELALL, IDM_TEMPL_POPUP, IDM_TEMPL_APPLYCURR,
		IDM_TEMPL_DISAPPLY, IDM_TEMPL_DISAPPLYALL, IDM_TEMPL_TEMPLMGR, IDM_DATAVIEW_POPUP,
		IDM_DATAVIEW_DATAINTERP, IDM_DATAVIEW_TEXTCP, IDM_APPEAR_POPUP, IDM_APPEAR_CHOOSEFONT,
		IDM_APPEAR_INCFONT, IDM_APPEAR_DECFONT, IDM_APPEAR_INCCAPAC, IDM_APPEAR_DECCAPAC,
		IDM_APPEAR_AUTOFITCAPAC, IDM_APPEAR_HGLMODIFIED, IDM_APPEAR_DARKTHEME, IDM_OTHER_POPUP,
		IDM_OTHER_PRINT, IDM_OTHER_ABOUT
	};

	/********************************************************************************************
	* HEXSPAN: Data offset and size, used in some data/size related routines.                   *
	********************************************************************************************/
	struct HEXSPAN {
		std::uint64_t ullOffset { };
		std::uint64_t ullSize { };
	};
	using VecHexSpan = std::vector<HEXSPAN>;
	using SpanCHexSpan = std::span<const HEXSPAN>;

	/********************************************************************************************
	* HEXCOLOR: Background and Text color struct.                                               *
	********************************************************************************************/
	struct HEXCOLOR {
		COLORREF clrBk { CLR_INVALID };   //Bk color.
		COLORREF clrText { CLR_INVALID }; //Text color.
		auto operator<=>(const HEXCOLOR&)const = default;
	};
	using PHEXCOLOR = HEXCOLOR*;

	/********************************************************************************************
	* IHexVirtData: Pure abstract data handler class, that can be implemented by a client,      *
	* to set its own data handler routines. Pointer to this class is set in the SetData method. *
	********************************************************************************************/
	class IHexVirtData {
	public:
		virtual ~IHexVirtData() = default;
		[[nodiscard]] virtual auto OnHexDeleteData([[maybe_unused]] HWND hWnd, [[maybe_unused]] HEXSPAN hs)
			-> std::optional<std::uint64_t> {
			return std::nullopt;
		}
		[[nodiscard]] virtual auto OnHexGetData(HWND hWnd, HEXSPAN hs) -> SpanByte = 0;
		[[nodiscard]] virtual auto OnHexInsertData([[maybe_unused]] HWND hWnd, [[maybe_unused]] std::uint64_t u64Offset,
			[[maybe_unused]] SpanCByte spnData) -> std::optional<std::uint64_t> {
			return std::nullopt;
		}
		[[nodiscard]] virtual auto OnHexMapFlatToVirtual([[maybe_unused]] HWND hWnd, std::uint64_t u64OffsetFlat)
			-> std::optional<std::uint64_t> {
			return u64OffsetFlat;
		}
		[[nodiscard]] virtual auto OnHexMapVirtualToFlat([[maybe_unused]] HWND hWnd, std::uint64_t u64OffsetVirt)
			-> std::optional<std::uint64_t> {
			return u64OffsetVirt;
		}
		virtual void OnHexSetData([[maybe_unused]] HWND hWnd, [[maybe_unused]] HEXSPAN hs, [[maybe_unused]] SpanCByte spnData) { };
	};

	/********************************************************************************************
	* HEXBKM: Bookmarks main struct.                                                            *
	********************************************************************************************/
	struct HEXBKM {
		VecHexSpan    vecSpan;     //Vector of offsets and sizes.
		std::wstring  wstrDesc;    //Bookmark description.
		std::uint64_t ullID { };   //Bookmark ID, assigned internally on creation by framework.
		std::uint64_t ullData { }; //User defined custom data.
		HEXCOLOR      stClr;       //Bookmark bk/text color.
	};
	using PCHEXBKM = const HEXBKM*;
	using SpanCHexBkm = std::span<const HEXBKM>;

	/********************************************************************************************
	* IHexVirtBookmarks: HexCtrl Virtual Bookmarks interface                                    *
	********************************************************************************************/
	class IHexVirtBookmarks {
	public:
		virtual ~IHexVirtBookmarks() = default;
		virtual auto OnHexBkmAdd(HWND hWnd, const HEXBKM& bkm) -> std::uint64_t = 0;
		[[nodiscard]] virtual auto OnHexBkmGetByID(HWND hWnd, std::uint64_t u64ID) -> PCHEXBKM = 0;
		[[nodiscard]] virtual auto OnHexBkmGetByIndex(HWND hWnd, std::uint64_t u64Index) -> PCHEXBKM = 0;
		[[nodiscard]] virtual auto OnHexBkmGetCount(HWND hWnd) -> std::uint64_t = 0;
		[[nodiscard]] virtual auto OnHexBkmHitTest(HWND hWnd, std::uint64_t u64Offset) -> PCHEXBKM = 0;
		virtual void OnHexBkmRemoveAll(HWND hWnd) = 0;
		virtual void OnHexBkmRemoveByID(HWND hWnd, std::uint64_t u64ID) = 0;
		virtual void OnHexBkmUpdate(HWND hWnd, const HEXBKM& bkm) = 0;
	};

	/********************************************************************************************
	* IHexBookmarks: HexCtrl bookmarks interface, used in the IHexCtrl::GetBookmarks.           *
	********************************************************************************************/
	class IHexBookmarks {
	public:
		virtual ~IHexBookmarks() = default;
		virtual auto AddBkm(const HEXBKM& bkm) -> std::uint64_t = 0;              //Creates new bookmark and returns its ID.
		[[nodiscard]] virtual auto GetAllBkms()const -> SpanCHexBkm = 0;          //Returns array of all bookmarks.
		[[nodiscard]] virtual auto GetByID(std::uint64_t u64ID)const -> PCHEXBKM = 0; //Get bookmark by ID.
		[[nodiscard]] virtual auto GetByIndex(std::uint64_t u64Index)const -> PCHEXBKM = 0; //Get bookmark by index.
		[[nodiscard]] virtual auto GetCount()const -> std::uint64_t = 0;          //Get bookmarks count.
		[[nodiscard]] virtual auto HitTest(std::uint64_t u64Offset)const -> PCHEXBKM = 0; //HitTest for the given offset.
		virtual void RemoveAll() = 0;                                             //Remove all bookmarks.
		virtual void RemoveByID(std::uint64_t u64ID) = 0;                         //Remove by the given ID.
		virtual void SetVirtualBkm(IHexVirtBookmarks* pVirtBkm) = 0;              //Sets the Virtual Bookmarks pointer.
		virtual void UpdateBkm(const HEXBKM& bkm) = 0;
	};

	/********************************************************************************************
	* HEXBKMINFO: Bookmarks info.                                                               *
	********************************************************************************************/
	struct HEXBKMINFO {
		NMHDR    hdr { };  //Standard Windows header.
		PCHEXBKM pBkm { }; //Bookmark pointer.
	};
	using PHEXBKMINFO = HEXBKMINFO*;

	/********************************************************************************************
	* HEXMENUINFO: Menu info.                                                                   *
	********************************************************************************************/
	struct HEXMENUINFO {
		NMHDR hdr { };        //Standard Windows header.
		POINT pt { };         //Mouse position when clicked.
		WORD  wMenuID { };    //Menu identifier.
		bool  fShow { true }; //Whether to show menu or not, in case of HEXCTRL_MSG_CONTEXTMENU.
	};
	using PHEXMENUINFO = HEXMENUINFO*;

	/********************************************************************************************
	* IHexVirtColors: Pure abstract class for HexCtrl custom colors.                            *
	* Return std::nullopt to use default control colors for the given offset.                   *
	* Return HEXCOLOR with either clrBk or clrText set to CLR_INVALID to keep the default       *
	* background or text color respectively while overriding the other.                         *
	********************************************************************************************/
	class IHexVirtColors {
	public:
		virtual ~IHexVirtColors() = default;
		[[nodiscard]] virtual auto OnHexGetColor(HWND hWnd, std::uint64_t u64Offset) -> std::optional<HEXCOLOR> = 0;
	};

	/********************************************************************************************
	* HEXTEMPLATELIMIT: Struct is used in conjunction with the HEXCTRL_MSG_TEMPLATELIMIT message. *
	********************************************************************************************/
	struct HEXTEMPLATELIMIT {
		NMHDR         hdr { };           //Standard Windows header.
		std::wstring  wstrTemplateName;  //Template name.
		std::wstring  wstrSizeFieldName; //The `sizefield` value from template.
		std::uint64_t u64LimitMin { };   //The 'limit' field 'min' value.
		std::uint64_t u64LimitMax { };   //The 'limit' field 'max' value.
		std::uint64_t u64ActualData { }; //Actual data from the HexCtrl.
		bool          fCancel { };       //If set, cancel any further template processing.
	};
	using PHEXTEMPLATELIMIT = HEXTEMPLATELIMIT*;

	/********************************************************************************************
	* HEXTEMPLATEAPPLIED: Template file path and applied offset.                                *
	********************************************************************************************/
	struct HEXTEMPLATEAPPLIED {
		std::wstring  wstrFilePath;
		std::uint64_t u64Offset { };
	};
	using VecHexTemplateApplied = std::vector<HEXTEMPLATEAPPLIED>;

	/********************************************************************************************
	* IHexTemplates: Pure abstract base interface for HexCtrl templates.                        *
	********************************************************************************************/
	class IHexTemplates {
	public:
		virtual ~IHexTemplates() = default;
		virtual bool AddTemplateFile(const wchar_t* pwszFilePath) = 0; //Adds template file to internal list.
		virtual auto ApplyTemplate(const wchar_t* pwszFilePath, std::uint64_t u64Offset) -> std::optional<std::uint64_t> = 0;
		virtual void DisapplyAll() = 0;
		virtual void DisapplyByID(std::uint64_t u64TemplateID) = 0; //u64TemplateID is returned by the ApplyTemplate.
		virtual void DisapplyByOffset(std::uint64_t u64Offset) = 0;
		[[nodiscard]] virtual auto GetAllApplied()const -> VecHexTemplateApplied = 0; //All currently applied templates.
		[[nodiscard]] virtual auto GetTemplateFilesList()const -> std::vector<std::wstring> = 0; //Returns list of template files paths.
		virtual void RemoveAllTemplates() = 0; //Removes all templates from applied and from the internal list.
		virtual void RemoveTemplateFile(const wchar_t* pwszFilePath) = 0; //Removes template file from internal list.
		virtual void ShowTooltips(bool fShow) = 0;
	};

	/********************************************************************************************
	* HEXCOLORS: HexCtrl internal colors.                                                       *
	********************************************************************************************/
	struct HEXCOLORS {
		COLORREF clrFontCaption { RGB(0, 0, 180) };                    //Caption font color
		COLORREF clrFontHex { ::GetSysColor(COLOR_WINDOWTEXT) };       //Hex-chunks font color.
		COLORREF clrFontText { ::GetSysColor(COLOR_WINDOWTEXT) };      //Text font color.
		COLORREF clrFontOffset { RGB(0, 0, 180) };                     //Offset font color.
		COLORREF clrFontSel { ::GetSysColor(COLOR_HIGHLIGHTTEXT) };    //Selected hex/text font color.
		COLORREF clrFontBkm { ::GetSysColor(COLOR_WINDOWTEXT) };       //Bookmarks font color.
		COLORREF clrFontDataInterp { ::GetSysColor(COLOR_HIGHLIGHTTEXT) }; //Data Interpreter text/hex font color.
		COLORREF clrFontInfoParam { ::GetSysColor(COLOR_WINDOWTEXT) }; //Font color of the Info bar parameters.
		COLORREF clrFontInfoData { RGB(0, 0, 180) };                   //Font color of the Info bar data.
		COLORREF clrFontCaret { ::GetSysColor(COLOR_HIGHLIGHTTEXT) };  //Caret font color.
		COLORREF clrFontModified { RGB(230, 0, 0) };                   //Modified bytes font color (CLR_INVALID for default).
		COLORREF clrBk { ::GetSysColor(COLOR_WINDOW) };                //Whole client area background color.
		COLORREF clrBkHex { ::GetSysColor(COLOR_WINDOW) };             //Hex area background color.
		COLORREF clrBkText { ::GetSysColor(COLOR_WINDOW) };            //Text area background color.
		COLORREF clrBkOffset { ::GetSysColor(COLOR_WINDOW) };          //Offset area background color.
		COLORREF clrBkSel { ::GetSysColor(COLOR_HIGHLIGHT) };          //Background color of the selected Hex/Text.
		COLORREF clrBkBkm { RGB(240, 240, 0) };                        //Bookmarks background color.
		COLORREF clrBkDataInterp { RGB(147, 58, 22) };                 //Data Interpreter Bk color.
		COLORREF clrBkInfoBar { ::GetSysColor(COLOR_3DFACE) };         //Background color of the bottom Info bar.
		COLORREF clrBkCaret { RGB(0, 0, 255) };                        //Caret background color.
		COLORREF clrBkCaretSel { RGB(0, 0, 200) };                     //Caret background color in selection.
		COLORREF clrBkModified { RGB(240, 240, 240) };                 //Modified bytes background color (CLR_INVALID for default).
		COLORREF clrLinesMain { ::GetSysColor(COLOR_SCROLLBAR) };      //Main window and pages lines color.
		COLORREF clrLinesTempl { ::GetSysColor(COLOR_WINDOWTEXT) };    //Templates data confining lines color.
		COLORREF clrScrollBar { ::GetSysColor(COLOR_3DFACE) };         //Scrollbar color.
		COLORREF clrScrollThumb { ::GetSysColor(COLOR_SCROLLBAR) };    //Scrollbar thumb color.
		COLORREF clrScrollArrow { ::GetSysColor(COLOR_GRAYTEXT) };     //Scrollbar arrow color.
	};
	using PCHEXCOLORS = const HEXCOLORS*;

	/********************************************************************************************
	* HEXTHEMECOLORS: colors for custom theming: dialogs, lists, buttons, bars, etc...          *
	********************************************************************************************/
	struct HEXTHEMECOLORS {
		HEXCOLORS HexColors;                                                //HexCtrl colors for this theme.
		COLORREF  clrDlgBk { ::GetSysColor(COLOR_3DFACE) };                 //Dialog background, DWM title bar caption (bk), GroupBox background.
		COLORREF  clrDlgCtrlBk { ::GetSysColor(COLOR_WINDOW) };             //Edit, ComboBox, ListBox, active Tab item, and normal Pushbutton background.
		COLORREF  clrDlgCtrlHot { ::GetSysColor(COLOR_3DLIGHT) };           //Pushbutton hover background.
		COLORREF  clrDlgCtrlPressed { ::GetSysColor(COLOR_3DSHADOW) };      //Pushbutton pressed or checked background.
		COLORREF  clrDlgText { ::GetSysColor(COLOR_WINDOWTEXT) };           //Dialog title bar, Static, Checkbox, Radio, GroupBox, inactive Tab, and Pushbutton text.
		COLORREF  clrDlgTextDisabled { ::GetSysColor(COLOR_GRAYTEXT) };     //Disabled Pushbutton, Checkbox, and Radio text.
		COLORREF  clrDlgEditText { ::GetSysColor(COLOR_WINDOWTEXT) };       //Edit, ComboBox, ListBox, and active Tab item text.
		COLORREF  clrDlgBorder { ::GetSysColor(COLOR_ACTIVEBORDER) };       //DWM window border and Tab control pane/item border.
		COLORREF  clrDlgBtnBorder { ::GetSysColor(COLOR_BTNSHADOW) };       //Pushbutton normal border.
		COLORREF  clrDlgAccent { RGB(0, 50, 250) };                         //Focused/default button border, hyperlinks, progress bar, and accent static labels.
		COLORREF  clrDlgStatusOK { RGB(0, 200, 0) };                        //Positive status text (Search occurrence found, Progress item counter).
		COLORREF  clrDlgStatusErr { RGB(200, 0, 0) };                       //Negative status text (Search occurrence not found).
		COLORREF  clrDlgListBkOdd { ::GetSysColor(COLOR_WINDOW) };          //List control odd row background.
		COLORREF  clrDlgListBkEven { ::GetSysColor(COLOR_WINDOW) };         //List control even row background.
		COLORREF  clrDlgListBkSel { ::GetSysColor(COLOR_HIGHLIGHT) };       //List control selected row background.
		COLORREF  clrDlgListGrid { RGB(220, 220, 220) };                    //List control grid lines and header divider color.
		COLORREF  clrDlgListHdrBk { ::GetSysColor(COLOR_WINDOW) };          //List control header background.
		COLORREF  clrDlgListHdrHglInact { RGB(230, 230, 230) };             //List control header inactive highlight (hover) background.
		COLORREF  clrDlgListHdrHglAct { RGB(210, 210, 210) };               //List control header active highlight (pressed) background.
		COLORREF  clrCPListPinnedBk { RGB(245, 245, 245) };                 //Codepage dialog pinned rows (ASCII / UTF-16) background.
		COLORREF  clrCPListPinnedText { RGB(0, 0, 0) };                     //Codepage dialog pinned rows (ASCII / UTF-16) text.
		COLORREF  clrDIListSpecialBk { RGB(240, 255, 255) };                //Data Interpreter dialog special row (Binary) background.
		COLORREF  clrDIListSpecialText { ::GetSysColor(COLOR_WINDOWTEXT) }; //Data Interpreter dialog special row (Binary) text.
		COLORREF  clrDIListDisabledBk { RGB(245, 245, 245) };               //Data Interpreter dialog read-only rows background.
		COLORREF  clrDIListDisabledText { ::GetSysColor(COLOR_GRAYTEXT) };  //Data Interpreter dialog read-only rows text.
		COLORREF  clrTMListNestedBk { RGB(235, 235, 235) };                 //Template Manager dialog nested struct rows background.
		COLORREF  clrTMListTypeText { RGB(16, 42, 255) };                   //Template Manager dialog built-in data type column text.
		COLORREF  clrTMListCustomTypeText { RGB(0, 110, 0) };               //Template Manager dialog custom data type column text.
		const wchar_t* pwszThemeExplorer { };                               //Win32 uxtheme subapp name for Checkboxes, Radios, TreeView, and ListView scrollbars.
		const wchar_t* pwszThemeCFD { };                                    //Win32 uxtheme subapp name for ComboBox controls.
	};

	/********************************************************************************************
	* HEXCREATE: Main struct for the HexCtrl creation.                                          *
	********************************************************************************************/
	struct HEXCREATE {
		HINSTANCE       hInstRes { };           //Hinstance of the HexCtrl resources, nullptr for current module.
		HWND            hWndParent { };         //Parent window handle.
		PCHEXCOLORS     pColors { };            //HexCtrl colors, nullptr for default.
		const LOGFONTW* pLogFont { };           //Monospaced font for HexCtrl, nullptr for default.
		RECT            rect { };               //Initial window rect.
		UINT            uID { };                //Control ID if it's a child window.
		DWORD           dwStyle { };            //Window styles.
		DWORD           dwExStyle { };          //Extended window styles.
		std::uint32_t   dwCapacity { 16UL };    //Initial capacity size.
		std::uint32_t   dwGroupSize { 1UL };    //Initial data grouping size.
		float           flScrollRatio { 1.0F }; //Either a screen-ratio or lines amount to scroll with Page-scroll (mouse-wheel).
		bool            fScrollLines { false }; //Treat flScrollRatio as screen-ratio (false) or as amount of lines (true).
		bool            fInfoBar { true };      //Show bottom Info bar or not.
		bool            fOffsetHex { true };    //Show offset digits as Hex or Decimal.
		bool            fAutoFitCapacity { false };  //Auto fit capacity on window resize.
		bool            fHighlightModified { true }; //Highlight modified ("dirty") bytes or not.
		bool            fCustom { false };      //If it's a custom control in a dialog.
	};

	/********************************************************************************************
	* HEXDATA: Main struct for the HexCtrl SetData method.                                      *
	********************************************************************************************/
	struct HEXDATA {
		SpanByte        spnData;                   //Data span to display.
		IHexVirtData*   pHexVirtData { };          //Pointer for VirtualData mode.
		IHexVirtColors* pHexVirtColors { };        //Pointer for Custom Colors class.
		std::uint64_t   u64BaseAddress { 0 };      //Base address offset for non-virtual mode.
		std::uint32_t   dwCacheSize { 0x800000U }; //Data cache size for VirtualData mode.
		bool            fMutable { false };        //Is data mutable or read-only.
		bool            fResizable { false };      //Is data resizable in virtual mode (insert/delete bytes).
		bool            fHighLatency { false };    //Do not redraw until scroll thumb is released.
	};

	/********************************************************************************************
	* HEXHITTEST: Struct for the HitTest method.                                                *
	********************************************************************************************/
	struct HEXHITTEST {
		std::uint64_t ullOffset { };     //Offset.
		bool          fIsText { false }; //Is cursor at Text or Hex area.
		bool          fIsHigh { false }; //Is it High or Low part of the byte.
	};

	/********************************************************************************************
	* HEXVISION - Offset visibility struct, used in IsOffsetVisible method.                     *
	* -1 - Offset is higher, or at the left, of the visible area.                               *
	*  1 - lower, or at the right.                                                              *
	*  0 - visible.                                                                             *
	********************************************************************************************/
	struct HEXVISION {
		std::int8_t i8Vert { }; //Vertical offset.
		std::int8_t i8Horz { }; //Horizontal offset.
		explicit operator bool()const { return i8Vert == 0 && i8Horz == 0; }; //For test simplicity.
	};

	/********************************************************************************************
	* EHexModifyMode: Enum of the data modification mode, used in the HEXMODIFY.                *
	********************************************************************************************/
	enum class EHexModifyMode : std::uint8_t {
		MODIFY_ONCE, MODIFY_REPEAT, MODIFY_OPERATION, MODIFY_RAND_MT19937, MODIFY_RAND_FAST
	};

	/********************************************************************************************
	* EHexOperMode: Data Operation mode, used in the EHexModifyMode::MODIFY_OPERATION mode.     *
	********************************************************************************************/
	enum class EHexOperMode : std::uint8_t {
		OPER_ASSIGN, OPER_ADD, OPER_SUB, OPER_MUL, OPER_DIV, OPER_CLAMP_MIN, OPER_CLAMP_MAX,
		OPER_OR, OPER_XOR, OPER_AND, OPER_NOT, OPER_SHL, OPER_SHR, OPER_ROTL, OPER_ROTR,
		OPER_SWAP, OPER_BITREV
	};

	/********************************************************************************************
	* EHexDataType: Data type, used in the EHexModifyMode::MODIFY_OPERATION mode.               *
	********************************************************************************************/
	enum class EHexDataType : std::uint8_t {
		DATA_INT8, DATA_UINT8, DATA_INT16, DATA_UINT16, DATA_INT32,
		DATA_UINT32, DATA_INT64, DATA_UINT64, DATA_FLOAT, DATA_DOUBLE
	};

	/********************************************************************************************
	* HEXMODIFY: Main struct to represent data modification parameters.                         *
	* When eModifyMode equals to MODIFY_ONCE bytes from spnOperData just replace                *
	* corresponding data bytes as is.                                                           *
	* If eModifyMode equals to MODIFY_REPEAT then block by block replacement takes place        *
	* within each span in vecSpan.                                                              *
	*  For example: if a span in the vecSpan has ullSize == 7, spnOperData is `030405`, and the *
	*  original bytes are all zeros, then after the modification the bytes in that span         *
	*  will be `03040503040500`.                                                                *
	* If eModifyMode equals to MODIFY_OPERATION then eOperMode shows what operation is          *
	* performed on the data.                                                                    *
	********************************************************************************************/
	struct HEXMODIFY {
		EHexModifyMode eModifyMode { };      //Modify mode.
		EHexOperMode   eOperMode { };        //Operation mode, used if eModifyMode == MODIFY_OPERATION.
		EHexDataType   eDataType { };        //Data type of the underlying data, used if eModifyMode == MODIFY_OPERATION.
		SpanCByte      spnOperData;          //Span of the data to modify with, operation data.
		VecHexSpan     vecSpan;              //Vector of data offsets and sizes to modify.
		bool           fBigEndian { false }; //Treat data as the big endian, used if eModifyMode == MODIFY_OPERATION.
	};

	/********************************************************************************************
	* HEXINFOBAR - Data to show in the Info Bar.                                                *
	********************************************************************************************/
	struct HEXINFOBAR {
		bool fCaret : 1 {true};
		bool fPage : 1 {true};
		bool fSelection : 1 {true};
		bool fMutable : 1 {true};
		bool fInsertMode : 1 {true};
		bool fDataSize : 1 {true};
	};

	/********************************************************************************************
	* IHexCtrl: Pure abstract HexCtrl base class.                                               *
	********************************************************************************************/
	class IHexCtrl {
	public:
		IHexCtrl() = default;
		IHexCtrl(const IHexCtrl&) = delete;
		IHexCtrl(IHexCtrl&&) = delete;
		IHexCtrl& operator=(const IHexCtrl&) = delete;
		IHexCtrl& operator=(IHexCtrl&&) = delete;
		virtual ~IHexCtrl() = default;
		virtual void ClearData() = 0;                                          //Clears data from the HexCtrl view, not touching the data itself.
		virtual void ClearModified() = 0;                                      //Marks current data as clean (resets modified bytes tracking).
		virtual bool Create(const HEXCREATE& hc) = 0;                          //Main initialization method.
		virtual bool CreateDialogCtrl(UINT uCtrlID, HWND hWndParent) = 0;      //Creates custom dialog control.
		virtual void Delete() = 0;                                             //IHexCtrl object deleter.
		virtual bool DeleteData(HEXSPAN hs) = 0;                               //Delete bytes in virtual resizable mode.
		virtual void ExecuteCmd(EHexCmd eCmd) = 0;                             //Execute a command within HexCtrl.
		[[nodiscard]] virtual auto GetActualWidth()const -> int = 0;           //Working area actual width.
		[[nodiscard]] virtual auto GetBaseAddress()const -> std::uint64_t = 0;
		[[nodiscard]] virtual auto GetBookmarks() -> IHexBookmarks* = 0;       //Get Bookmarks interface.
		[[nodiscard]] virtual auto GetCacheSize()const -> std::uint32_t = 0;   //Returns VirtualData mode cache size.
		[[nodiscard]] virtual auto GetCapacity()const -> std::uint32_t = 0;    //Current capacity.
		[[nodiscard]] virtual auto GetCaretPos()const -> std::uint64_t = 0;    //Caret position.
		[[nodiscard]] virtual auto GetCharsExtraSpace()const -> std::uint32_t = 0; //Get extra space between chars, in pixels.
		[[nodiscard]] virtual auto GetCodepage()const -> int = 0;              //Get current codepage ID.
		[[nodiscard]] virtual auto GetColors()const -> const HEXCOLORS & = 0;  //All current colors.
		[[nodiscard]] virtual auto GetData(HEXSPAN hss)const -> SpanByte = 0;  //Get pointer to data offset, no matter what mode HexCtrl works in.
		[[nodiscard]] virtual auto GetDataSize()const -> std::uint64_t = 0;    //Get currently set data size.
		[[nodiscard]] virtual auto GetDateInfo()const -> std::tuple<std::uint32_t, wchar_t> = 0; //Get date format and separator info.
		[[nodiscard]] virtual auto GetDlgItemHandle(EHexDlgItem eItem)const -> HWND = 0; //Dialogs' items.
		[[nodiscard]] virtual auto GetFont(bool fMain = true)const -> LOGFONTW = 0; //Get current main/infobar font.
		[[nodiscard]] virtual auto GetGroupSize()const -> std::uint32_t = 0;   //Retrieves current data grouping size.
		[[nodiscard]] virtual auto GetHWND()const -> HWND = 0;                 //Returns HWND of the HexCtrl main window.
		[[nodiscard]] virtual auto GetMenuHandle()const -> HMENU = 0;          //Context menu handle.
		[[nodiscard]] virtual auto GetPagesCount()const -> std::uint64_t = 0;  //Get count of pages.
		[[nodiscard]] virtual auto GetPagePos()const -> std::uint64_t = 0;     //Get a page number that the cursor stays at.
		[[nodiscard]] virtual auto GetPageSize()const -> std::uint32_t = 0;    //Current page size.
		[[nodiscard]] virtual auto GetScrollRatio()const -> std::tuple<float, bool> = 0; //Get current scroll ratio.
		[[nodiscard]] virtual auto GetSelection()const -> SpanCHexSpan = 0;    //Get current selection.
		[[nodiscard]] virtual auto GetTemplates() -> IHexTemplates* = 0;       //Get Templates interface.
		[[nodiscard]] virtual auto GetUnprintableChar()const -> wchar_t = 0;   //Get unprintable replacement character.
		[[nodiscard]] virtual auto GetWndHandle(EHexWnd eWnd, bool fCreate = true)const -> HWND = 0; //Get HWND of internal window/dialogs.
		virtual void GoToOffset(std::uint64_t u64Offset, int iPosAt = 0) = 0;  //Go to the given offset.
		[[nodiscard]] virtual bool HasSelection()const = 0;    //Does currently have any selection or not.
		[[nodiscard]] virtual auto HitTest(POINT pt, bool fScreen = true)const -> std::optional<HEXHITTEST> = 0; //HitTest given point.
		virtual bool InsertData(std::uint64_t u64Offset, SpanCByte spnData) = 0; //Insert bytes in virtual resizable mode.
		[[nodiscard]] virtual bool IsAutoFitCapacity()const = 0;
		[[nodiscard]] virtual bool IsCmdAvail(EHexCmd eCmd)const = 0; //Is given Cmd currently available (can be executed)?
		[[nodiscard]] virtual bool IsCreated()const = 0;           //Shows whether HexCtrl is created or not.
		[[nodiscard]] virtual bool IsDarkTheme()const = 0;         //Is dark or light theme currently used.
		[[nodiscard]] virtual bool IsDataSet()const = 0;           //Shows whether a data was set to HexCtrl or not.
		[[nodiscard]] virtual bool IsHexCharsUpper()const = 0;     //Are hex chars printed in UPPER or lower case?
		[[nodiscard]] virtual bool IsHighlightModified()const = 0; //Is modified bytes highlighting enabled?
		[[nodiscard]] virtual bool IsInfoBarShown()const = 0;      //Whether the bottom info bar is currently shown or not.
		[[nodiscard]] virtual bool IsInsertMode()const = 0;        //Is caret in Insert (INS) or Overwrite (OVR) mode?
		[[nodiscard]] virtual bool IsModified()const = 0;          //Has data been modified since SetData or ClearModified?
		[[nodiscard]] virtual bool IsMutable()const = 0;           //Shows whether HexCtrl is currently in edit mode or not.
		[[nodiscard]] virtual bool IsOffsetAsHex()const = 0;       //Are offsets shown as Hex or as Decimal.
		[[nodiscard]] virtual auto IsOffsetVisible(std::uint64_t u64Offset)const -> HEXVISION = 0; //Ensures that the given offset is visible.
		[[nodiscard]] virtual bool IsResizable()const = 0;         //Is data resizable in virtual mode.
		[[nodiscard]] virtual bool IsVirtual()const = 0;           //Is working in virtual or default mode.		
		[[nodiscard]] virtual auto MapFlatToVirtual(std::uint64_t u64OffsetFlat)const -> std::optional<std::uint64_t> = 0;
		[[nodiscard]] virtual auto MapVirtualToFlat(std::uint64_t u64OffsetVirt)const -> std::optional<std::uint64_t> = 0;
		virtual void ModifyData(const HEXMODIFY& hm) = 0;      //Main routine to modify data in IsMutable()==true mode.
		[[nodiscard]] virtual bool PreTranslateMsg(MSG* pMsg) = 0;
		virtual void Redraw() = 0;                             //Redraw HexCtrl's window.
		virtual void SetAutoFitCapacity(bool fAutoFit) = 0;
		virtual void SetBaseAddress(std::uint64_t u64BaseAddr) = 0;
		virtual void SetCacheSize(std::uint32_t u32Size) = 0; //Set cache size for virtual data mode.
		virtual void SetCapacity(std::uint32_t u32Capacity) = 0; //Set current capacity.
		virtual void SetCaretPos(std::uint64_t u64Offset, bool fHighLow = true) = 0; //Set the caret position.
		virtual void SetCharsExtraSpace(std::uint32_t u32Space) = 0; //Extra space to add between chars, in pixels.
		virtual void SetCodepage(int iCodepage) = 0;           //Codepage for text area.
		virtual void SetColors(const HEXCOLORS& hc) = 0;       //Set HexCtrl's colors.
		virtual void SetColorTheme(const HEXTHEMECOLORS* pColors) = 0; //Sets a custom color theme for the HexCtrl.
		virtual bool SetConfig(std::wstring_view wsvPath) = 0; //Set configuration file, or "" for defaults.
		virtual void SetDarkTheme(bool fDark) = 0;             //Enables or disables dark theme.
		virtual void SetData(const HEXDATA& hd) = 0;           //Main method to set data for HexCtrl.
		virtual void SetDateInfo(std::uint32_t u32Format, wchar_t wchSepar) = 0; //Set date format and date separator.
		virtual void SetDlgProperties(EHexWnd eWnd, std::uint64_t u64Flags) = 0; //Properties for the internal dialogs.
		virtual void SetFont(const LOGFONTW& lf, bool fMain = true) = 0; //Set main/infobar font.
		virtual void SetGroupSize(std::uint32_t u32Size) = 0;   //Set data grouping size.
		virtual void SetHexCharsUpper(bool fUpper) = 0;        //Sets printed hex chars to UPPER or lower case.
		virtual void SetHighlightModified(bool fHighlight) = 0; //Enable or disable modified bytes highlighting.
		virtual void SetInsertMode(bool fInsert) = 0;          //Set Insert (true) or Overwrite (false) mode.
		virtual void SetMemoryData(SpanByte spnData) = 0;
		virtual void SetMenuItem(EHexMenuItem eItem, const MENUITEMINFOW& mii) = 0; //Set MENUITEMINFOW to internal menu item.
		virtual void SetMutable(bool fMutable) = 0;            //Enable or disable mutable/editable mode.
		virtual void SetOffsetAsHex(bool fAsHex) = 0;          //Set offset being shown as Hex or as Decimal.
		virtual void SetPageSize(std::uint32_t u32Size, std::wstring_view wsvName = L"Page") = 0; //Set page size and name to draw the lines in-between.
		virtual void SetRedraw(bool fRedraw) = 0;              //Handle WM_PAINT message or not.
		virtual void SetResizable(bool fResizable) = 0;        //Enable or disable resizable mode.
		virtual void SetScrollRatio(float flRatio, bool fLines) = 0; //Set mouse-wheel scroll ratio in screens or in lines.
		virtual void SetSelection(SpanCHexSpan spnSel, bool fHighlight = false) = 0; //Set current selection.
		virtual void SetUnprintableChar(wchar_t wch) = 0;      //Set unprintable replacement character.
		virtual void SetVirtualColors(IHexVirtColors* pHexVirtColors) = 0; //Set virtual colors pointer, or nullptr to disable.
		virtual void SetVirtualData(IHexVirtData* pHexVirtData) = 0; //Set virtual data pointer, or nullptr to disable.	
		virtual void ShowInfoBar(bool fShow, HEXINFOBAR hib = { }) = 0; //Show/hide InfoBar, and set what data to show.
	};

	struct IHexCtrlDeleter { void operator()(IHexCtrl* p)const { p->Delete(); } };
	using IHexCtrlPtr = std::unique_ptr<IHexCtrl, IHexCtrlDeleter>;
	[[nodiscard]] HEXCTRLAPI IHexCtrlPtr CreateHexCtrl();

	/**************************************************************************
	* WM_NOTIFY message codes (NMHDR.code values).                            *
	* These codes are used to notify parent window about HexCtrl's states.    *
	**************************************************************************/

	constexpr std::uint32_t HEXCTRL_MSG_BKMCLICK { 0x0100U };             //Bookmark is clicked.
	constexpr std::uint32_t HEXCTRL_MSG_CONTEXTMENU { 0x0101U };          //Context menu has been invoked.
	constexpr std::uint32_t HEXCTRL_MSG_DESTROY { 0x0102U };              //Indicates that the HexCtrl is being destroyed.
	constexpr std::uint32_t HEXCTRL_MSG_DLGBKMMGR { 0x0103U };            //"Bookmark manager" dialog is about to be displayed.
	constexpr std::uint32_t HEXCTRL_MSG_DLGCODEPAGE { 0x0104U };          //"Codepage" dialog is about to be displayed.
	constexpr std::uint32_t HEXCTRL_MSG_DLGDATAINTERP { 0x0105U };        //"Data Interpreter" dialog is about to be displayed.
	constexpr std::uint32_t HEXCTRL_MSG_DLGGOTO { 0x0106U };              //"GoTo" dialog is about to be displayed.
	constexpr std::uint32_t HEXCTRL_MSG_DLGMODIFY { 0x0107U };            //"Modify Data" dialog is about to be displayed.
	constexpr std::uint32_t HEXCTRL_MSG_DLGSEARCH { 0x0108U };            //"Search" dialog is about to be displayed.
	constexpr std::uint32_t HEXCTRL_MSG_DLGTEMPLMGR { 0x0109U };          //"Template manager" dialog is about to be displayed.
	constexpr std::uint32_t HEXCTRL_MSG_MENUCLICK { 0x010AU };            //User defined custom menu has clicked.
	constexpr std::uint32_t HEXCTRL_MSG_SETAUTOFITCAPACITY { 0x010BU };   //Auto fit capacity toggled.
	constexpr std::uint32_t HEXCTRL_MSG_SETCAPACITY { 0x010CU };          //Capacity has changed.
	constexpr std::uint32_t HEXCTRL_MSG_SETCARET { 0x010DU };             //Caret position has changed.
	constexpr std::uint32_t HEXCTRL_MSG_SETCODEPAGE { 0x010EU };          //Codepage has changed.
	constexpr std::uint32_t HEXCTRL_MSG_SETCOLORTHEME { 0x010FU };        //Color theme has changed.
	constexpr std::uint32_t HEXCTRL_MSG_SETDATA { 0x0110U };              //Indicates that the data has changed.
	constexpr std::uint32_t HEXCTRL_MSG_SETDATASIZE { 0x0111U };          //Data size has changed (virtual insert/delete).
	constexpr std::uint32_t HEXCTRL_MSG_SETFONT { 0x0112U };              //Font has changed.
	constexpr std::uint32_t HEXCTRL_MSG_SETGROUPSIZE { 0x0113U };         //Data grouping size has changed.
	constexpr std::uint32_t HEXCTRL_MSG_SETHIGHLIGHTMODIFIED { 0x0114U }; //Highlight modified toggled.
	constexpr std::uint32_t HEXCTRL_MSG_SETOFFSETMODE { 0x0115U };        //Offset display mode (Hex/Decimal) has changed.
	constexpr std::uint32_t HEXCTRL_MSG_SETSELECTION { 0x0116U };         //Selection has been made.
	constexpr std::uint32_t HEXCTRL_MSG_TEMPLATELIMIT { 0x0117U };        //Actual data is beyond limit, when applying a template.

	/**************************************************************************
	* Flags for the internal dialogs, used with the SetDlgProperties method.  *
	**************************************************************************/

	constexpr auto HEXCTRL_FLAG_DLG_NOESC { 0x01ULL };

//Manifest for the Comctl32.dll v6. Must be here, in header, to pick up v6 for the .dll as well.
#pragma comment(linker,"/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' \
version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
}