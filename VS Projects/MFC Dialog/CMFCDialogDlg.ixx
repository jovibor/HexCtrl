/****************************************************************************************
* Copyright © 2018-present Jovibor https://github.com/jovibor/                          *
* Hex Control for Windows applications.                                                 *
* Official git repository: https://github.com/jovibor/HexCtrl/                          *
* This software is available under "The HexCtrl License", see the LICENSE file.         *
****************************************************************************************/
module;
#include <SDKDDKVer.h>
#include "Resource.h"
#include <afxcontrolbars.h>
#include <vssym32.h>
#include "../../HexCtrl/HexCtrl.h"
#include <filesystem>
#include <memory>
#include <optional>
#include <random>
#include <vector>
export module CMFCDialogDlg;

import HexCtrl_StrToNum;
import GDIUtility;
#pragma comment(lib, "Dwmapi")
namespace stn = HEXCTRL::stn;

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

using namespace HEXCTRL;

class CHexVirtHandler : public HEXCTRL::IHexVirtColors, public HEXCTRL::IHexVirtData {
public:
	void ClearData();
	[[nodiscard]] auto GetDataSize()const -> std::size_t;
private:
	[[nodiscard]] auto OnHexDeleteData([[maybe_unused]] HWND hWnd, HEXSPAN hs) -> std::optional<std::uint64_t> override;
	[[nodiscard]] auto OnHexGetColor([[maybe_unused]] HWND hWnd, std::uint64_t u64Offset) -> std::optional<HEXCOLOR>override;
	[[nodiscard]] auto OnHexGetData([[maybe_unused]] HWND hWnd, HEXSPAN hs) -> SpanByte override;
	[[nodiscard]] auto OnHexInsertData([[maybe_unused]] HWND hWnd, std::uint64_t u64Offset, SpanCByte spnData) -> std::optional<std::uint64_t> override;
private:
	std::vector<std::byte> m_vecVirtData; //Data container for virtual resizable mode.
};

void CHexVirtHandler::ClearData() {
	//Initialize with mocking bytes.
	m_vecVirtData = { static_cast<std::byte>(0x00), static_cast<std::byte>(0x01), static_cast<std::byte>(0x02) };
}

auto CHexVirtHandler::GetDataSize()const->std::size_t {
	return m_vecVirtData.size();
}

auto CHexVirtHandler::OnHexGetColor([[maybe_unused]] HWND hWnd, std::uint64_t u64Offset)->std::optional<HEXCOLOR> {
	static const std::vector<HEXCOLOR> vec {
		{ RGB(50, 0, 0), RGB(255, 255, 255) }, { RGB(0, 150, 0), RGB(255, 255, 255) },
		{ RGB(0, 150, 0), RGB(255, 255, 255) }, { RGB(0, 150, 0), RGB(255, 255, 255) },
		{ RGB(255, 255, 0), RGB(0, 0, 0) }, { RGB(0, 0, 50), RGB(255, 255, 255) },
		{ RGB(50, 50, 110), RGB(255, 255, 255) }, { RGB(50, 250, 50), RGB(255, 255, 255) },
		{ RGB(110, 0, 0), RGB(255, 255, 255) }, { RGB(0, 110, 0), RGB(255, 255, 255) },
		{ RGB(0, 0, 110), RGB(255, 255, 255) }, { RGB(110, 110, 0), RGB(255, 255, 255) },
		{ RGB(0, 110, 110), RGB(255, 255, 255) }, { RGB(110, 110, 110), RGB(255, 255, 255) },
		{ RGB(220, 0, 0), RGB(255, 255, 255) }, { RGB(0, 220, 0), RGB(255, 255, 255) },
		{ RGB(0, 0, 220), RGB(255, 255, 255) }, { RGB(220, 220, 0), RGB(255, 255, 255) },
		{ RGB(0, 220, 220), RGB(255, 255, 255) }, { RGB(0, 250, 0), RGB(255, 255, 255) },
		{ RGB(0, 250, 0), RGB(255, 255, 255) }, { RGB(0, 250, 0), RGB(255, 255, 255) } };

	//Sample code for custom colors:
	if (u64Offset < vec.size()) {
		return vec[static_cast<std::size_t>(u64Offset)];
	}

	return std::nullopt;
}

auto CHexVirtHandler::OnHexGetData([[maybe_unused]] HWND hWnd, HEXSPAN hs)->SpanByte {
	if (hs.ullOffset >= m_vecVirtData.size()) {
		return { };
	}

	const auto uzSize = static_cast<std::size_t>((std::min)(hs.ullSize,
		static_cast<std::uint64_t>(m_vecVirtData.size()) - hs.ullOffset));
	return { m_vecVirtData.data() + static_cast<std::size_t>(hs.ullOffset), uzSize };
}

auto CHexVirtHandler::OnHexInsertData([[maybe_unused]] HWND hWnd, std::uint64_t u64Offset, SpanCByte spnData)
->std::optional<std::uint64_t> {
	if (u64Offset > m_vecVirtData.size()) {
		return std::nullopt;
	}

	m_vecVirtData.insert(m_vecVirtData.begin() + static_cast<std::ptrdiff_t>(u64Offset), spnData.begin(), spnData.end());
	return m_vecVirtData.size();
}

auto CHexVirtHandler::OnHexDeleteData([[maybe_unused]] HWND hWnd, HEXSPAN hs)->std::optional<std::uint64_t> {
	if (hs.ullOffset >= m_vecVirtData.size() || hs.ullSize > (m_vecVirtData.size() - hs.ullOffset)) {
		return std::nullopt;
	}

	const auto itBeg = m_vecVirtData.begin() + static_cast<std::ptrdiff_t>(hs.ullOffset);
	m_vecVirtData.erase(itBeg, itBeg + static_cast<std::ptrdiff_t>(hs.ullSize));
	return m_vecVirtData.size();
}


export class CMFCDialogDlg : public CDialogEx {
public:
	explicit CMFCDialogDlg(CWnd* pParent = nullptr);
	void SetStartupFile(LPCWSTR pwszFile);
private:
	void CreateHexPopup();
	void CreateIconsForHexCtrl();
	void DoDataExchange(CDataExchange* pDX)override;
	void FileOpen(std::wstring_view wsvPath, bool fResolveLnk = true);
	void FileClose();
	[[nodiscard]] bool IsAutoFitCapacity()const;
	[[nodiscard]] bool IsDarkTheme()const;
	[[nodiscard]] bool IsHglModified()const;
	[[nodiscard]] bool IsResolveLNK()const;
	[[nodiscard]] bool IsRW()const;
	afx_msg void OnBnClearData();
	afx_msg void OnBnFileOpen();
	afx_msg void OnBnPopup();
	afx_msg void OnBnVirtualResize();
	afx_msg void OnBnSetRndData();
	afx_msg void OnChkRW();
	afx_msg void OnChkAutoFitCapacity();
	afx_msg void OnChkDarkTheme();
	afx_msg void OnChkHglModified();
	afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
	afx_msg void OnClose();
	auto OnDPIChanged(WPARAM wParam, LPARAM lParam) -> LRESULT;
	afx_msg void OnDropFiles(HDROP hDropInfo);
	auto OnGetDPIScaledSize(WPARAM wParam, LPARAM lParam) -> LRESULT;
	BOOL OnInitDialog()override;
	BOOL OnNotify(WPARAM wParam, LPARAM lParam, LRESULT* pResult)override;
	afx_msg void OnNotifyCustomDraw(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnNotifyHexAutoFitCapacity(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnNotifyHexContextMenu(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnNotifyHexDarkTheme(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnNotifyHexHglModified(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnNotifyHexTemplLimit(NMHDR* pNMHDR, LRESULT* pResult);
	[[nodiscard]] bool IsFileOpen()const;
	BOOL PreTranslateMessage(MSG* pMsg)override;
	void SetIconsForHexCtrl(IHexCtrl& HexCtrl); //Creates and sets icons for the HexCtrl's menu.
	[[nodiscard]] static auto GetLastErrorWstr() -> std::wstring;
	static void LoadTemplates(IHexCtrl* pHexCtrl);
	[[nodiscard]] static auto ResolveLNK(const wchar_t* pwszPath) -> std::wstring;
	DECLARE_MESSAGE_MAP();
private:
	struct HEXMENUICON {
		EHexMenuItem eItem;
		HBITMAP hBitmap { };
		HEXMENUICON(EHexMenuItem eItem, HBITMAP hBitmap) : eItem(eItem), hBitmap(hBitmap) { }
		HEXMENUICON(HEXMENUICON&& other) {
			eItem = other.eItem;
			hBitmap = other.hBitmap;
			other.hBitmap = nullptr;
		}
		~HEXMENUICON() { if (hBitmap) { ::DeleteObject(hBitmap); } }
	};
	IHexCtrlPtr m_pHexDlg { CreateHexCtrl() };
	IHexCtrlPtr m_pHexPopup { CreateHexCtrl() };
	HEXDATA m_hds;
	std::unique_ptr<std::byte[]> m_pData;
	CHexVirtHandler m_HexVirtHandler;
	HANDLE m_hFile { };
	HANDLE m_hMapObject { };
	LPVOID m_lpBase { };
	std::wstring m_wstrStartupFile;
	CButton m_chkRW;
	CButton m_chkDRLNK; //"Don't resolve lnk" check-box.
	CButton m_chkAutoFitCapacity;
	CButton m_chkDarkTheme;
	CButton m_chkHglModified; //Highlight modified.
	CEdit m_editDataSize;
	CToolTipCtrl m_ttRW;
	CBrush m_brDarkBk { RGB(30, 30, 30) };
	CBrush m_brDarkEdit { RGB(45, 45, 48) };
	std::vector<HEXMENUICON> m_vecHexIcons; //Icons for the HexCtrl's menu.
	bool m_fFileOpen { false };
};

constexpr const auto WstrTextRO { L"Random data: RO" };
constexpr const auto WstrTextRW { L"Random data: RW" };

BEGIN_MESSAGE_MAP(CMFCDialogDlg, CDialogEx)
	ON_MESSAGE(WM_DPICHANGED, &CMFCDialogDlg::OnDPIChanged)
	ON_MESSAGE(WM_GETDPISCALEDSIZE, &CMFCDialogDlg::OnGetDPIScaledSize)
	ON_WM_CTLCOLOR()
	ON_WM_CLOSE()
	ON_BN_CLICKED(IDC_SETDATARND, &CMFCDialogDlg::OnBnSetRndData)
	ON_BN_CLICKED(IDC_CLEARDATA, &CMFCDialogDlg::OnBnClearData)
	ON_BN_CLICKED(IDC_FILEOPEN, &CMFCDialogDlg::OnBnFileOpen)
	ON_BN_CLICKED(IDC_VIRTUALRESIZE, &CMFCDialogDlg::OnBnVirtualResize)
	ON_BN_CLICKED(IDC_HEXPOPUP, &CMFCDialogDlg::OnBnPopup)
	ON_BN_CLICKED(IDC_CHK_RW, &CMFCDialogDlg::OnChkRW)
	ON_BN_CLICKED(IDC_CHK_AUTOFITCAPACITY, &CMFCDialogDlg::OnChkAutoFitCapacity)
	ON_BN_CLICKED(IDC_CHK_DARKTHEME, &CMFCDialogDlg::OnChkDarkTheme)
	ON_BN_CLICKED(IDC_CHK_HIGHLIGHTMODIFIED, &CMFCDialogDlg::OnChkHglModified)
	ON_NOTIFY(HEXCTRL::HEXCTRL_MSG_SETAUTOFITCAPACITY, IDC_MY_HEX, &CMFCDialogDlg::OnNotifyHexAutoFitCapacity)
	ON_NOTIFY(HEXCTRL::HEXCTRL_MSG_CONTEXTMENU, IDC_MY_HEX, &CMFCDialogDlg::OnNotifyHexContextMenu)
	ON_NOTIFY(HEXCTRL::HEXCTRL_MSG_SETCOLORTHEME, IDC_MY_HEX, &CMFCDialogDlg::OnNotifyHexDarkTheme)
	ON_NOTIFY(HEXCTRL::HEXCTRL_MSG_SETHIGHLIGHTMODIFIED, IDC_MY_HEX, &CMFCDialogDlg::OnNotifyHexHglModified)
	ON_NOTIFY(HEXCTRL::HEXCTRL_MSG_TEMPLATELIMIT, IDC_MY_HEX, &CMFCDialogDlg::OnNotifyHexTemplLimit)
	ON_WM_DROPFILES()
END_MESSAGE_MAP()

void CMFCDialogDlg::SetStartupFile(LPCWSTR pwszFile) {
	m_wstrStartupFile = pwszFile;
}


//Private methods.

CMFCDialogDlg::CMFCDialogDlg(CWnd* pParent) : CDialogEx(IDD_HEXCTRL_SAMPLE, pParent) { }

void CMFCDialogDlg::CreateHexPopup() {
	if (m_pHexPopup->IsCreated())
		return;

	constexpr auto dwStyle = WS_POPUP | WS_OVERLAPPEDWINDOW;
	constexpr auto dwExStyle = WS_EX_APPWINDOW; //To force entry to the taskbar.

	m_pHexPopup->Create({ .hWndParent { m_hWnd }, .dwStyle { dwStyle }, .dwExStyle { dwExStyle } });
	m_hds.fMutable = IsRW();
	if (m_pHexDlg->IsDataSet()) {
		m_hds.spnData = { m_hds.spnData.data(), static_cast<std::size_t>(m_pHexDlg->GetDataSize()) };
		m_pHexPopup->SetData(m_hds);
	}

	SetIconsForHexCtrl(*m_pHexPopup);

	const auto hWndHex = m_pHexPopup->GetHWND();
	const auto iWidthActual = m_pHexPopup->GetActualWidth() + ::GetSystemMetrics(SM_CXVSCROLL);
	CRect rcHex(0, 0, iWidthActual, iWidthActual); //Square window.
	::AdjustWindowRectEx(rcHex, dwStyle, FALSE, dwExStyle);
	const auto iWidth = rcHex.Width();
	const auto iHeight = rcHex.Height() - rcHex.Height() / 3;
	const auto iPosX = (::GetSystemMetrics(SM_CXSCREEN) / 2 - iWidth / 2) + 300; //+300 to the right from center.
	const auto iPosY = ::GetSystemMetrics(SM_CYSCREEN) / 2 - iHeight / 2;
	::SetWindowPos(hWndHex, m_hWnd, iPosX, iPosY, iWidth, iHeight, SWP_NOACTIVATE);

	const auto hIconSmall = static_cast<HICON>(::LoadImageW(AfxGetInstanceHandle(),
		MAKEINTRESOURCEW(IDR_MAINFRAME), IMAGE_ICON, 0, 0, 0));
	const auto hIconBig = static_cast<HICON>(::LoadImageW(AfxGetInstanceHandle(),
		MAKEINTRESOURCEW(IDR_MAINFRAME), IMAGE_ICON, 96, 96, 0));
	if (hIconSmall != nullptr) {
		::SendMessageW(hWndHex, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(hIconSmall));
		::SendMessageW(hWndHex, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(hIconBig));
	}
}

void CMFCDialogDlg::CreateIconsForHexCtrl() {
	using enum HEXCTRL::EHexMenuItem;
	m_vecHexIcons.clear();
	const auto flDPIScale = GDIUT::GetDPIScaleForHWND(m_hWnd);
	const auto iSizeIcon = static_cast<int>(16 * flDPIScale);

	auto hBitmap = GDIUT::SVGToHBITMAP(IDSVG_SEARCH, iSizeIcon, iSizeIcon);
	m_vecHexIcons.emplace_back(IDM_SEARCH_POPUP, hBitmap);
	m_vecHexIcons.emplace_back(IDM_SEARCH_SEARCH, hBitmap);
	hBitmap = GDIUT::SVGToHBITMAP(IDSVG_GROUP, iSizeIcon, iSizeIcon);
	m_vecHexIcons.emplace_back(IDM_GROUPDATA_POPUP, hBitmap);
	hBitmap = GDIUT::SVGToHBITMAP(IDSVG_BKM, iSizeIcon, iSizeIcon);
	m_vecHexIcons.emplace_back(IDM_BKM_POPUP, hBitmap);
	m_vecHexIcons.emplace_back(IDM_BKM_ADD, hBitmap);
	hBitmap = GDIUT::SVGToHBITMAP(IDSVG_CLPBRD_COPYHEX, iSizeIcon, iSizeIcon);
	m_vecHexIcons.emplace_back(IDM_CLPBRD_POPUP, hBitmap);
	m_vecHexIcons.emplace_back(IDM_CLPBRD_COPYHEX, hBitmap);
	hBitmap = GDIUT::SVGToHBITMAP(IDSVG_CLPBRD_PASTEHEX, iSizeIcon, iSizeIcon);
	m_vecHexIcons.emplace_back(IDM_CLPBRD_PASTEHEX, hBitmap);
	hBitmap = GDIUT::SVGToHBITMAP(IDSVG_MODIFY, iSizeIcon, iSizeIcon);
	m_vecHexIcons.emplace_back(IDM_MODIFY_POPUP, hBitmap);
	hBitmap = GDIUT::SVGToHBITMAP(IDSVG_FONTCHOOSE, iSizeIcon, iSizeIcon);
	m_vecHexIcons.emplace_back(IDM_APPEAR_CHOOSEFONT, hBitmap);
}

void CMFCDialogDlg::DoDataExchange(CDataExchange* pDX) {
	CDialogEx::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_CHK_RW, m_chkRW);
	DDX_Control(pDX, IDC_CHK_LNK, m_chkDRLNK);
	DDX_Control(pDX, IDC_CHK_AUTOFITCAPACITY, m_chkAutoFitCapacity);
	DDX_Control(pDX, IDC_CHK_DARKTHEME, m_chkDarkTheme);
	DDX_Control(pDX, IDC_CHK_HIGHLIGHTMODIFIED, m_chkHglModified);
	DDX_Control(pDX, IDC_EDIT_DATASIZE, m_editDataSize);
}

void CMFCDialogDlg::FileOpen(std::wstring_view wsvPath, bool fResolveLnk) {
	FileClose();

	std::wstring wstrPath(wsvPath);
	if (fResolveLnk && wstrPath.ends_with(L".lnk")) {
		wstrPath = ResolveLNK(wstrPath.data());
	}

	if (m_hFile = ::CreateFileW(wstrPath.data(), GENERIC_READ | GENERIC_WRITE,
		FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr); m_hFile == INVALID_HANDLE_VALUE) {
		const std::wstring wstr = L"CreateFileW failed.\r\n" + GetLastErrorWstr();
		MessageBoxW(wstr.data(), L"Error", MB_ICONERROR);
		return;
	}

	if (m_hMapObject = ::CreateFileMappingW(m_hFile, nullptr, PAGE_READWRITE, 0, 0, nullptr); !m_hMapObject) {
		::CloseHandle(m_hFile);
		const std::wstring wstr = L"CreateFileMappingW failed.\r\n" + GetLastErrorWstr();
		MessageBoxW(wstr.data(), L"Error", MB_ICONERROR);
		return;
	}

	if (m_lpBase = ::MapViewOfFile(m_hMapObject, FILE_MAP_WRITE, 0, 0, 0); !m_lpBase) {
		const std::wstring wstr = L"MapViewOfFileW failed.\r\n" + GetLastErrorWstr();
		MessageBoxW(wstr.data(), L"Error", MB_ICONERROR);
		::CloseHandle(m_hMapObject);
		::CloseHandle(m_hFile);
		return;
	}

	m_fFileOpen = true;
	LARGE_INTEGER fs;
	::GetFileSizeEx(m_hFile, &fs);
	m_hds.spnData = { static_cast<std::byte*>(m_lpBase), static_cast<std::size_t>(fs.QuadPart) };
	m_hds.pHexVirtData = nullptr;
	m_hds.fMutable = IsRW();
	m_hds.fResizable = false;
	m_pHexDlg->SetData(m_hds);

	if (m_pHexPopup->IsCreated()) {
		m_pHexPopup->SetData(m_hds);
		::SetWindowTextW(m_pHexPopup->GetHWND(), wstrPath.data());
	}

	m_pData.reset();
	SetWindowTextW(wstrPath.data());
}

void CMFCDialogDlg::FileClose() {
	if (!IsFileOpen())
		return;

	m_pHexDlg->ClearData();
	if (m_pHexPopup->IsCreated()) {
		m_pHexPopup->ClearData();
	}

	if (m_lpBase)
		::UnmapViewOfFile(m_lpBase);
	if (m_hMapObject)
		::CloseHandle(m_hMapObject);
	if (m_hFile)
		::CloseHandle(m_hFile);

	m_fFileOpen = false;
}

bool CMFCDialogDlg::IsFileOpen()const {
	return m_fFileOpen;
}

bool CMFCDialogDlg::IsAutoFitCapacity() const {
	return m_chkAutoFitCapacity.GetCheck() == BST_CHECKED;
}

bool CMFCDialogDlg::IsDarkTheme()const {
	return m_chkDarkTheme.GetCheck() == BST_CHECKED;
}

bool CMFCDialogDlg::IsHglModified()const {
	return m_chkHglModified.GetCheck() == BST_CHECKED;
}

bool CMFCDialogDlg::IsResolveLNK()const {
	return m_chkDRLNK.GetCheck() == BST_UNCHECKED;
}

bool CMFCDialogDlg::IsRW()const {
	return m_chkRW.GetCheck() == BST_CHECKED;
}

void CMFCDialogDlg::OnBnClearData() {
	FileClose();
	m_pHexDlg->ClearData();
	if (m_pHexPopup->IsCreated()) {
		m_pHexPopup->ClearData();
		::SetWindowTextW(m_pHexPopup->GetHWND(), L"");
	}

	m_HexVirtHandler.ClearData();
	SetWindowTextW(L"HexCtrl Sample Dialog");
}

void CMFCDialogDlg::OnBnSetRndData() {
	if (IsFileOpen()) {
		FileClose();
	}

	CStringW wstr;
	m_editDataSize.GetWindowTextW(wstr);
	if (wstr.IsEmpty()) {
		m_editDataSize.SetFocus();
		MessageBoxW(L"Set the data size", 0, MB_ICONERROR);
		return;
	}

	const auto optSize = stn::StrToUInt32(wstr.GetString());
	if (!optSize) {
		m_editDataSize.SetFocus();
		MessageBoxW(L"Data size is incorrect.", 0, MB_ICONERROR);
		return;
	}

	m_pData.reset(new std::byte[*optSize]);
	std::mt19937 gen(std::random_device { }());
	std::uniform_int_distribution<std::uint64_t> distInt(0, (std::numeric_limits<std::uint64_t>::max)());
	for (auto i = 0U; i < *optSize / sizeof(std::uint64_t); ++i) {
		reinterpret_cast<std::uint64_t*>(m_pData.get())[i] = distInt(gen);
	}

	m_hds.spnData = { m_pData.get(), *optSize };
	m_hds.pHexVirtData = nullptr;
	m_hds.fMutable = IsRW();
	m_hds.fResizable = false;

	m_pHexDlg->SetData(m_hds);
	::SetFocus(m_pHexDlg->GetHWND());
	SetWindowTextW(IsRW() ? WstrTextRW : WstrTextRO);

	if (m_pHexPopup->IsCreated()) {
		m_pHexPopup->SetData(m_hds);
		::SetWindowTextW(m_pHexPopup->GetHWND(), IsRW() ? WstrTextRW : WstrTextRO);
	}
}

void CMFCDialogDlg::OnBnFileOpen() {
	struct TEMPOFD {
		IFileDialogCustomize *pFDC { };
		DWORD dwChkLnkID { 100UL };
		bool fDontResolveLNK { };
	} tofd;

	const auto lmbBefore = [](IFileOpenDialog* pFOD, uintptr_t uzData) {
		const auto pTOFD = reinterpret_cast<TEMPOFD*>(uzData);
		if (pFOD->QueryInterface(IID_PPV_ARGS(&pTOFD->pFDC)) != S_OK) {
			return;
		}

		//Adding a check-box.
		pTOFD->pFDC->AddCheckButton(pTOFD->dwChkLnkID, L"Don't resolve .lnk", FALSE);
		};
	const auto lmbAfter = [](IFileOpenDialog*, uintptr_t uzData) {
		const auto pTOFD = reinterpret_cast<TEMPOFD*>(uzData);
		BOOL iChecked;
		pTOFD->pFDC->GetCheckButtonState(pTOFD->dwChkLnkID, &iChecked);
		pTOFD->fDontResolveLNK = iChecked == TRUE;  //"Don't Resolve .lnk" is checked.
		};

	const COMDLG_FILTERSPEC arrFilter[] { { .pszName { L"All files (*.*)" }, .pszSpec { L"*.*" } } };
	const GDIUT::OPENFILEDLG ofd { .spnFilter { arrFilter, 1 },
		.dwFlags { FOS_FORCEFILESYSTEM | FOS_NODEREFERENCELINKS | FOS_DONTADDTORECENT | FOS_FILEMUSTEXIST | FOS_PATHMUSTEXIST },
		.hWndParent { m_hWnd }, .pfnOnBeforeDlg { lmbBefore }, .uzDataBeforeDlg { reinterpret_cast<std::size_t>(&tofd) },
		.pfnOnAfterDlg { lmbAfter }, .uzDataAfterDlg { reinterpret_cast<std::size_t>(&tofd) } };
	auto optFile = GDIUT::OpenFileDlg(ofd);
	if (tofd.pFDC != nullptr) {
		tofd.pFDC->Release();
	}

	if (optFile) {
		if (!tofd.fDontResolveLNK) {
			(*optFile).front() = ResolveLNK((*optFile).front().data());
		}

		FileOpen((*optFile).front(), false);
	}

	::SetFocus(m_pHexDlg->GetHWND());
}

void CMFCDialogDlg::OnBnVirtualResize() {
	if (IsFileOpen()) {
		FileClose();
	}

	m_HexVirtHandler.ClearData();
	m_pData.reset();
	m_hds.spnData = { static_cast<std::byte*>(nullptr), m_HexVirtHandler.GetDataSize() };
	m_hds.pHexVirtData = &m_HexVirtHandler;
	m_hds.fMutable = true;
	m_hds.fResizable = true;

	m_chkRW.SetCheck(BST_CHECKED);
	m_pHexDlg->SetData(m_hds);
	m_pHexDlg->SetInsertMode(true);
	::SetFocus(m_pHexDlg->GetHWND());
	SetWindowTextW(L"Virtual Resizable Data (Insert Mode)");

	if (m_pHexPopup->IsCreated()) {
		m_pHexPopup->SetData(m_hds);
		m_pHexPopup->SetInsertMode(true);
		::SetWindowTextW(m_pHexPopup->GetHWND(), L"Virtual Resizable Data (Insert Mode)");
	}
}

void CMFCDialogDlg::OnBnPopup() {
	if (!m_pHexPopup->IsCreated()) {
		CreateHexPopup();
		LoadTemplates(&*m_pHexPopup);
		::ShowWindow(m_pHexPopup->GetHWND(), SW_SHOWNORMAL);
	}
	else {
		const auto hWnd = m_pHexPopup->GetHWND();
		::ShowWindow(hWnd, ::IsWindowVisible(hWnd) ? SW_HIDE : SW_SHOWNORMAL);
	}
}

void CMFCDialogDlg::OnChkRW() {
	if (m_pHexDlg->IsDataSet()) {
		m_pHexDlg->SetMutable(IsRW());
		if (!IsFileOpen()) {
			SetWindowTextW(IsRW() ? WstrTextRW : WstrTextRO);
		}

		if (m_pHexPopup->IsCreated() && m_pHexPopup->IsDataSet()) {
			m_pHexPopup->SetMutable(IsRW());
			if (!IsFileOpen()) {
				::SetWindowTextW(m_pHexPopup->GetHWND(), IsRW() ? WstrTextRW : WstrTextRO);
			}
		}
	}
}

void CMFCDialogDlg::OnChkAutoFitCapacity() {
	const auto fCheck = IsAutoFitCapacity();
	m_pHexDlg->SetAutoFitCapacity(fCheck);
	if (m_pHexPopup->IsCreated()) {
		m_pHexPopup->SetAutoFitCapacity(fCheck);
	}
}

void CMFCDialogDlg::OnChkDarkTheme() {
	constexpr auto clrBk = RGB(30, 30, 30);
	constexpr auto clrFontHex = RGB(212, 212, 212);
	constexpr auto clrLinesMain = RGB(65, 65, 68);
	const auto fDark = IsDarkTheme();

	m_pHexDlg->SetDarkTheme(fDark);
	if (m_pHexPopup->IsCreated()) {
		m_pHexPopup->SetDarkTheme(fDark);
	}

	//Title bar & border colors (Windows 11+).
	const COLORREF clrCaption = fDark ? clrBk : DWMWA_COLOR_DEFAULT;
	const COLORREF clrText = fDark ? clrFontHex : DWMWA_COLOR_DEFAULT;
	const COLORREF clrBorder = fDark ? clrLinesMain : DWMWA_COLOR_DEFAULT;
	::DwmSetWindowAttribute(m_hWnd, DWMWA_CAPTION_COLOR, &clrCaption, sizeof(clrCaption));
	::DwmSetWindowAttribute(m_hWnd, DWMWA_TEXT_COLOR, &clrText, sizeof(clrText));
	::DwmSetWindowAttribute(m_hWnd, DWMWA_BORDER_COLOR, &clrBorder, sizeof(clrBorder));
	SetBackgroundColor(fDark ? clrBk : ::GetSysColor(COLOR_3DFACE), FALSE);
	::EnumChildWindows(m_hWnd, [](HWND hChild, LPARAM lParam) -> BOOL {
		wchar_t wszClass[32];
		::GetClassNameW(hChild, wszClass, static_cast<int>(std::size(wszClass)));
		if (::lstrcmpiW(wszClass, L"Button") == 0) {
			const auto lStyle = ::GetWindowLongW(hChild, GWL_STYLE) & BS_TYPEMASK;
			if (lStyle == BS_CHECKBOX || lStyle == BS_AUTOCHECKBOX || lStyle == BS_RADIOBUTTON || lStyle == BS_AUTORADIOBUTTON) {
				const bool fDarkMode = lParam != 0;
				::SetWindowTheme(hChild, fDarkMode ? L"DarkMode_Explorer" : nullptr, nullptr);
			}
		}
		return TRUE; }, static_cast<LPARAM>(fDark));
	RedrawWindow(nullptr, nullptr, RDW_ERASE | RDW_INVALIDATE | RDW_ALLCHILDREN);
}

void CMFCDialogDlg::OnChkHglModified() {
	m_pHexDlg->SetHighlightModified(IsHglModified());
}

auto CMFCDialogDlg::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)->HBRUSH {
	if (!IsDarkTheme()) {
		return CDialogEx::OnCtlColor(pDC, pWnd, nCtlColor);
	}

	switch (nCtlColor) {
	case CTLCOLOR_STATIC:
		pDC->SetTextColor(RGB(212, 212, 212));
		pDC->SetBkColor(RGB(30, 30, 30));
		return static_cast<HBRUSH>(m_brDarkBk.GetSafeHandle());
	case CTLCOLOR_EDIT:
		pDC->SetTextColor(RGB(220, 220, 220));
		pDC->SetBkColor(RGB(45, 45, 48));
		return static_cast<HBRUSH>(m_brDarkEdit.GetSafeHandle());
	default:
		return CDialogEx::OnCtlColor(pDC, pWnd, nCtlColor);
	}
}

void CMFCDialogDlg::OnClose() {
	FileClose();
	CDialogEx::OnClose();
}

auto CMFCDialogDlg::OnDPIChanged(WPARAM /*wParam*/, LPARAM /*lParam*/)->LRESULT {
	const auto ret = CDialogEx::Default();
	EnableDynamicLayout(TRUE);
	LoadDynamicLayoutResource(MAKEINTRESOURCEW(IDD_HEXCTRL_SAMPLE));
	GetDynamicLayout()->SetMinSize({ 0, 0 });

	CreateIconsForHexCtrl();
	SetIconsForHexCtrl(*m_pHexDlg);
	SetIconsForHexCtrl(*m_pHexPopup);

	return ret;
}

void CMFCDialogDlg::OnDropFiles(HDROP hDropInfo) {
	PVOID pOldValue;
	::Wow64DisableWow64FsRedirection(&pOldValue);

	const auto dwFilesDropped = ::DragQueryFileW(hDropInfo, 0xFFFFFFFFUL, nullptr, 0);
	if (dwFilesDropped > 0) { //If more than one file, we only use the first.
		const auto dwBuffer = ::DragQueryFileW(hDropInfo, 0, nullptr, 0);
		std::wstring wstrFile(dwBuffer, '\0');
		::DragQueryFileW(hDropInfo, 0, wstrFile.data(), dwBuffer + 1);
		FileOpen(wstrFile, IsResolveLNK());
	}
	::DragFinish(hDropInfo);

	CDialogEx::OnDropFiles(hDropInfo);
	::Wow64RevertWow64FsRedirection(pOldValue);
}

auto CMFCDialogDlg::OnGetDPIScaledSize(WPARAM /*wParam*/, LPARAM /*lParam*/)->LRESULT {
	EnableDynamicLayout(FALSE);
	return CDialogEx::Default();
}

BOOL CMFCDialogDlg::OnInitDialog() {
	CDialogEx::OnInitDialog();

	::CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

	const auto hIcon = AfxGetApp()->LoadIconW(IDR_MAINFRAME);
	SetIcon(hIcon, TRUE);  //Set big icon
	SetIcon(hIcon, FALSE); //Set small icon
	m_editDataSize.SetWindowTextW(L"0x4000");
	m_chkRW.SetCheck(BST_CHECKED);

	//For Drag'n Drop to work in elevated mode.
	//https://helgeklein.com/blog/how-to-enable-drag-and-drop-for-an-elevated-mfc-application-on-vistawindows-7/
	::ChangeWindowMessageFilterEx(m_hWnd, WM_DROPFILES, MSGFLT_ALLOW, nullptr);
	::ChangeWindowMessageFilterEx(m_hWnd, WM_COPYDATA, MSGFLT_ALLOW, nullptr);
	::ChangeWindowMessageFilterEx(m_hWnd, 0x0049, MSGFLT_ALLOW, nullptr);
	DragAcceptFiles(TRUE);

	m_pHexDlg->CreateDialogCtrl(IDC_MY_HEX, m_hWnd);
	m_pHexDlg->SetScrollRatio(2, true); //Two lines scroll with mouse-wheel.
	m_pHexDlg->SetPageSize(64);
	m_pHexDlg->SetHighlightModified(true);
	//m_pHexDlg->SetDlgProperties(EHexWnd::DLG_CODEPAGE, HEXCTRL_FLAG_DLG_NOESC);
	//m_pHexDlg->SetCharsExtraSpace(2);

	LoadTemplates(&*m_pHexDlg);
	//OnBnSetRndData();
	//m_pHexDlg->ExecuteCmd(EHexCmd::CMD_BKM_DLG_MGR);

	//m_hds.pHexVirtColors = &m_HexVirtHandler;
	//m_hds.fHighLatency = true;

	m_chkDRLNK.SetCheck(BST_UNCHECKED);

	m_ttRW.Create(this);
	m_ttRW.AddTool(&m_chkRW, L"In RW mode all modifications are reflected into the open file immediately.");
	m_ttRW.Activate(TRUE);

	m_chkHglModified.SetCheck(m_pHexDlg->IsHighlightModified());

	if (!m_wstrStartupFile.empty()) {
		FileOpen(m_wstrStartupFile, IsResolveLNK());
	}

	GetDynamicLayout()->SetMinSize({ 0, 0 });
	CreateIconsForHexCtrl();
	SetIconsForHexCtrl(*m_pHexDlg);

	return TRUE;
}

BOOL CMFCDialogDlg::OnNotify(WPARAM wParam, LPARAM lParam, LRESULT* pResult) {
	const auto pNMHDR = reinterpret_cast<NMHDR*>(lParam);
	if (pNMHDR->code == NM_CUSTOMDRAW) {
		OnNotifyCustomDraw(pNMHDR, pResult);
		if (*pResult != CDRF_DODEFAULT) {
			return TRUE;
		}
	}

	return CDialogEx::OnNotify(wParam, lParam, pResult);
}

void CMFCDialogDlg::OnNotifyCustomDraw(NMHDR* pNMHDR, LRESULT* pResult) {
	*pResult = CDRF_DODEFAULT;
	if (!IsDarkTheme()) {
		return;
	}

	const auto pNMCD = reinterpret_cast<NMCUSTOMDRAW*>(pNMHDR);
	if (pNMCD->dwDrawStage != CDDS_PREPAINT) {
		return;
	}

	const auto hWndCtrl = pNMHDR->hwndFrom;
	wchar_t wszClass[32];
	::GetClassNameW(hWndCtrl, wszClass, static_cast<int>(std::size(wszClass)));
	if (::lstrcmpiW(wszClass, L"Button") != 0) {
		return;
	}

	const auto lStyle = ::GetWindowLongW(hWndCtrl, GWL_STYLE) & BS_TYPEMASK;
	const bool fDisabled = (pNMCD->uItemState & CDIS_DISABLED) != 0;
	const bool fHot = (pNMCD->uItemState & CDIS_HOT) != 0;
	const bool fSelected = (pNMCD->uItemState & CDIS_SELECTED) != 0;
	const bool fFocus = (pNMCD->uItemState & CDIS_FOCUS) != 0;

	wchar_t wszText[256];
	::GetWindowTextW(hWndCtrl, wszText, static_cast<int>(std::size(wszText)));

	CDC* pDC = CDC::FromHandle(pNMCD->hdc);
	const auto hFont = reinterpret_cast<HFONT>(::SendMessageW(hWndCtrl, WM_GETFONT, 0, 0));
	const auto hOldFont = pDC->SelectObject(hFont);
	pDC->SetBkMode(TRANSPARENT);
	pDC->SetTextColor(fDisabled ? RGB(110, 110, 110) : RGB(212, 212, 212));

	if (lStyle == BS_PUSHBUTTON || lStyle == BS_DEFPUSHBUTTON) {
		const COLORREF clrBk = fSelected ? RGB(35, 35, 38) : (fHot ? RGB(62, 62, 66) : RGB(45, 45, 48));
		const COLORREF clrBorder = (fFocus || lStyle == BS_DEFPUSHBUTTON) ? RGB(110, 180, 230) : RGB(75, 75, 80);

		//Fill full control rect with dialog background first so outer corners outside RoundRect stay clean.
		CRect rcBtn(pNMCD->rc);
		pDC->FillSolidRect(&rcBtn, RGB(30, 30, 30));
		rcBtn.DeflateRect(1, 1);

		//Odd 7px ellipse diameter aligns symmetrically around GDI pixel centers to minimize corner aliasing.
		const auto iCorner = static_cast<int>(std::lround(7 * GDIUT::GetDPIScaleForHWND(hWndCtrl)));
		CBrush brBk(clrBk);
		CPen penBorder(PS_SOLID, 1, clrBorder);
		const auto pOldBrush = pDC->SelectObject(&brBk);
		const auto pOldPen = pDC->SelectObject(&penBorder);
		pDC->RoundRect(&rcBtn, CPoint(iCorner, iCorner));
		pDC->SelectObject(pOldPen);
		pDC->SelectObject(pOldBrush);

		pDC->DrawTextW(wszText, &rcBtn, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
		pDC->SelectObject(hOldFont);
		*pResult = CDRF_SKIPDEFAULT;
	}
	else if (lStyle == BS_CHECKBOX || lStyle == BS_AUTOCHECKBOX || lStyle == BS_RADIOBUTTON || lStyle == BS_AUTORADIOBUTTON) {
		//Preserve the native themed glyph on the left; match comctl32's exact text offset
		//(glyph width + SM_CXEDGE) so label placement stays consistent across DPI scales.
		const auto uDpi = ::GetDpiForWindow(hWndCtrl);
		const auto flDPIScale = static_cast<float>(uDpi) / USER_DEFAULT_SCREEN_DPI;
		SIZE sizeGlyph { std::lround(13 * flDPIScale), std::lround(13 * flDPIScale) };

		if (const auto hTheme = ::OpenThemeData(hWndCtrl, L"Button"); hTheme != nullptr) {
			const int iPartId = (lStyle == BS_RADIOBUTTON || lStyle == BS_AUTORADIOBUTTON) ? BP_RADIOBUTTON : BP_CHECKBOX;
			::GetThemePartSize(hTheme, pNMCD->hdc, iPartId, CBS_UNCHECKEDNORMAL, nullptr, TS_DRAW, &sizeGlyph);
			::CloseThemeData(hTheme);
		}

		const int iGap = ::GetSystemMetricsForDpi(SM_CXEDGE, uDpi);
		CRect rcText(pNMCD->rc);
		rcText.left += sizeGlyph.cx + iGap;

		pDC->FillSolidRect(&rcText, RGB(30, 30, 30));
		pDC->DrawTextW(wszText, &rcText, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
		pDC->SelectObject(hOldFont);
		*pResult = CDRF_SKIPDEFAULT;
	}
}

void CMFCDialogDlg::OnNotifyHexAutoFitCapacity(NMHDR* /*pNMHDR*/, LRESULT* /*pResult*/) {
	if (const auto fCheck = m_pHexDlg->IsAutoFitCapacity(); fCheck != IsAutoFitCapacity()) {
		m_chkAutoFitCapacity.SetCheck(fCheck ? BST_CHECKED : BST_UNCHECKED);
	}
}

void CMFCDialogDlg::OnNotifyHexContextMenu([[maybe_unused]] NMHDR* pNMHDR, LRESULT* /*pResult*/) {
	//const auto pHMI = reinterpret_cast<PHEXMENUINFO>(pNMHDR);
	//pHMI->fShow = false; //Ability to disable HexCtrl's context menu.
}

void CMFCDialogDlg::OnNotifyHexDarkTheme(NMHDR* /*pNMHDR*/, LRESULT* /*pResult*/) {
	if (const auto fCheck = m_pHexDlg->IsDarkTheme(); fCheck != IsDarkTheme()) {
		m_chkDarkTheme.SetCheck(fCheck ? BST_CHECKED : BST_UNCHECKED);
		OnChkDarkTheme();
	}
}

void CMFCDialogDlg::OnNotifyHexHglModified(NMHDR* /*pNMHDR*/, LRESULT* /*pResult*/) {
	if (const auto fCheck = m_pHexDlg->IsHighlightModified(); fCheck != IsHglModified()) {
		m_chkHglModified.SetCheck(fCheck ? BST_CHECKED : BST_UNCHECKED);
	}
}

void CMFCDialogDlg::OnNotifyHexTemplLimit(NMHDR* pNMHDR, LRESULT* /*pResult*/) {
	const auto pHTL = reinterpret_cast<PHEXTEMPLATELIMIT>(pNMHDR);
	if (pHTL->u64ActualData < pHTL->u64LimitMin) {
		const auto wstr = std::format(L"The actual value of the `{}` field: {} is smaller\r\n"
			L"than the `limit: min' value: {}.\r\n"
			L"Use the actual data anyway (Yes), or use limit data (No)?\r\n"
			L"Pressing 'Cancel' will stop further template processing.",
			pHTL->wstrSizeFieldName, pHTL->u64ActualData, pHTL->u64LimitMin);
		switch (::MessageBoxW(m_hWnd, wstr.data(), pHTL->wstrTemplateName.data(), MB_YESNOCANCEL | MB_ICONEXCLAMATION)) {
		case IDYES:
			//Do nothing. Using the pHTL->u64ActualData as is.
			break;
		case IDNO:
			pHTL->u64ActualData = pHTL->u64LimitMin;
			break;
		case IDCANCEL:
			pHTL->fCancel = true;
			break;
		default:
			break;
		}
	}
	else if (pHTL->u64ActualData > pHTL->u64LimitMax) {
		const auto wstr = std::format(L"The actual value of the `{}` field: {} is bigger\r\n"
			L"than the `limit: max' value: {}.\r\n"
			L"Use the actual data anyway (Yes), or use limit data (No)?\r\n"
			L"Pressing 'Cancel' will stop further template processing.",
			pHTL->wstrSizeFieldName, pHTL->u64ActualData, pHTL->u64LimitMax);
		switch (::MessageBoxW(m_hWnd, wstr.data(), pHTL->wstrTemplateName.data(), MB_YESNOCANCEL | MB_ICONEXCLAMATION)) {
		case IDYES:
			//Do nothing. Using the pHTL->u64ActualData as is.
			break;
		case IDNO:
			pHTL->u64ActualData = pHTL->u64LimitMax;
			break;
		case IDCANCEL:
			pHTL->fCancel = true;
			break;
		default:
			break;
		}
	}
}

BOOL CMFCDialogDlg::PreTranslateMessage(MSG* pMsg) {
	if ((m_pHexDlg->IsCreated() && m_pHexDlg->PreTranslateMsg(pMsg))
		|| (m_pHexPopup->IsCreated() && m_pHexPopup->PreTranslateMsg(pMsg))) {
		return TRUE;
	}

	if (m_ttRW.GetSafeHwnd() != nullptr) {
		m_ttRW.RelayEvent(pMsg);
	}

	return CDialogEx::PreTranslateMessage(pMsg);
}

void CMFCDialogDlg::SetIconsForHexCtrl(IHexCtrl& HexCtrl) {
	if (!HexCtrl.IsCreated()) {
		return;
	}

	MENUITEMINFOW mii { .cbSize { sizeof(MENUITEMINFOW) }, .fMask { MIIM_BITMAP } };
	for (const auto& vec : m_vecHexIcons) {
		mii.hbmpItem = vec.hBitmap;
		HexCtrl.SetMenuItem(vec.eItem, mii);
	}
}


//Static functions.

auto CMFCDialogDlg::GetLastErrorWstr()->std::wstring {
	wchar_t wbuff[MAX_PATH];
	::FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, nullptr,
		::GetLastError(), 0, wbuff, MAX_PATH, nullptr);
	return wbuff;
}

void CMFCDialogDlg::LoadTemplates(IHexCtrl* pHexCtrl) {
	wchar_t buff[MAX_PATH];
	::GetModuleFileNameW(nullptr, buff, MAX_PATH);
	std::wstring wstrPath = buff;
	wstrPath = wstrPath.substr(0, wstrPath.find_last_of(L'\\'));
	wstrPath += L"\\Templates\\";
	const std::filesystem::path pathTemplates { wstrPath };
	if (!std::filesystem::exists(pathTemplates))
		return;

	for (const auto& entry : std::filesystem::directory_iterator { pathTemplates }) {
		const auto& path = entry.path();
		if (path.filename() == L"HexCtrl.Templates.Schema.json") { //Do not load json schema.
			continue;
		}

		if (path.extension() == L".json") { //Add all *.json files.
			pHexCtrl->GetTemplates()->AddTemplateFile(path.c_str());
		}
	}
}

auto CMFCDialogDlg::ResolveLNK(const wchar_t* pwszPath) -> std::wstring {
	IShellLinkW* pShellLinkW;
	::CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&pShellLinkW));
	IPersistFile* pPersistFile;
	pShellLinkW->QueryInterface(IID_PPV_ARGS(&pPersistFile));
	pPersistFile->Load(pwszPath, STGM_READ);
	wchar_t buff[MAX_PATH];
	const auto hr = pShellLinkW->GetPath(buff, MAX_PATH, nullptr, 0);
	pPersistFile->Release();
	pShellLinkW->Release();

	return hr == S_OK ? buff : pwszPath;
};