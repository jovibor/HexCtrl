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
#include "../../HexCtrl/HexCtrl.h"
#include <filesystem>
#include <random>
export module CMFCDialogDLLDlg;

using namespace HEXCTRL;

export class CMFCDialogDLLDlg : public CDialogEx {
public:
	CMFCDialogDLLDlg(CWnd* pParent = nullptr);
private:
	void DoDataExchange(CDataExchange* pDX)override;
	[[nodiscard]] bool IsRW()const;
	BOOL OnInitDialog()override;
	afx_msg void OnBnClearData();
	afx_msg void OnBnSetRndData();
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	BOOL PreTranslateMessage(MSG* pMsg)override;
	DECLARE_MESSAGE_MAP()
	static void LoadTemplates(IHexCtrl* pHexCtrl);
private:
	HICON m_hIcon;
	IHexCtrlPtr m_pHexDlg { CreateHexCtrl() };
	HEXDATA m_hds;
	std::byte m_RandomData[16 * 1024];
};

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

constexpr const auto WstrTextRO { L"Random data: RO" };
constexpr const auto WstrTextRW { L"Random data: RW" };

BEGIN_MESSAGE_MAP(CMFCDialogDLLDlg, CDialogEx)
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_BN_CLICKED(IDC_SETDATARND, &CMFCDialogDLLDlg::OnBnSetRndData)
	ON_BN_CLICKED(IDC_CLEARDATA, &CMFCDialogDLLDlg::OnBnClearData)
END_MESSAGE_MAP()

CMFCDialogDLLDlg::CMFCDialogDLLDlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_HEXCTRL_SAMPLEDLL, pParent) {
	m_hIcon = AfxGetApp()->LoadIconW(IDR_MAINFRAME);
}

void CMFCDialogDLLDlg::DoDataExchange(CDataExchange* pDX) {
	CDialogEx::DoDataExchange(pDX);
}

bool CMFCDialogDLLDlg::IsRW()const {
	return true;
}

BOOL CMFCDialogDLLDlg::OnInitDialog() {
	CDialogEx::OnInitDialog();
	::CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

	SetIcon(m_hIcon, TRUE);			// Set big icon
	SetIcon(m_hIcon, FALSE);		// Set small icon

#ifdef _M_IX86
#ifdef _DEBUG
#define HEXCTRL_DLL(x) x"x86D.dll"
#else //^^^ _DEBUG / vvv !_DEBUG
#define HEXCTRL_DLL(x) x"x86.dll"
#endif //^^^ !_DEBUG
#elif defined(_M_X64) //^^^ _M_IX86 / vvv _M_X64
#ifdef _DEBUG
#define HEXCTRL_DLL(x) x"x64D.dll"
#else //^^^ _DEBUG / vvv !_DEBUG
#define HEXCTRL_DLL(x) x"x64.dll"
#endif //^^^ !_DEBUG
#elif defined(_M_ARM64) //^^^ _M_X64 / vvv _M_ARM64
#ifdef _DEBUG
#define HEXCTRL_DLL(x) x"ARM64D.dll"
#else //^^^ _DEBUG / vvv !_DEBUG
#define HEXCTRL_DLL(x) x"ARM64.dll"
#endif //^^^ _DEBUG
#endif //^^^ _M_ARM64

	const auto hInsRes = ::GetModuleHandleW(HEXCTRL_DLL(L"HexCtrl"));
	HEXCTRL::HEXCREATE hcs { .hInstRes { hInsRes }, .hWndParent { m_hWnd }, .uID { IDC_MY_HEX }, .fCustom { true } };
	m_pHexDlg->Create(hcs);
	LoadTemplates(&*m_pHexDlg);

	if (const auto pDL = GetDynamicLayout(); pDL != nullptr) {
		pDL->SetMinSize({ 0, 0 });
	}

	return TRUE;
}

void CMFCDialogDLLDlg::OnPaint() {
	if (IsIconic()) {
		CPaintDC dc(this); // device context for painting

		SendMessageW(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

		// Center icon in client rectangle
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;
		dc.DrawIcon(x, y, m_hIcon);
	}
	else {
		CDialogEx::OnPaint();
	}
}

HCURSOR CMFCDialogDLLDlg::OnQueryDragIcon() {
	return static_cast<HCURSOR>(m_hIcon);
}

void CMFCDialogDLLDlg::OnBnSetRndData() {
	if (m_pHexDlg->IsDataSet()) {
		m_pHexDlg->SetMutable(true);
		SetWindowTextW(IsRW() ? WstrTextRW : WstrTextRO);

		return;
	}

	m_hds.spnData = { m_RandomData, sizeof(m_RandomData) };
	m_hds.fMutable = IsRW();
	m_pHexDlg->SetData(m_hds);
	SetWindowTextW(IsRW() ? WstrTextRW : WstrTextRO);
}

void CMFCDialogDLLDlg::OnBnClearData() {
	m_pHexDlg->ClearData();
	m_hds.spnData = { };
	SetWindowTextW(L"HexCtrl Sample Dialog DLL");
}

BOOL CMFCDialogDLLDlg::PreTranslateMessage(MSG* pMsg) {
	if (m_pHexDlg->PreTranslateMsg(pMsg)) {
		return TRUE;
	}

	return CDialogEx::PreTranslateMessage(pMsg);
}

void CMFCDialogDLLDlg::LoadTemplates(IHexCtrl* pHexCtrl) {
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