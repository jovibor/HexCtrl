/****************************************************************************************
* Copyright © 2018-present Jovibor https://github.com/jovibor/                          *
* Hex Control for Windows applications.                                                 *
* Official git repository: https://github.com/jovibor/HexCtrl/                          *
* This software is available under "The HexCtrl License", see the LICENSE file.         *
****************************************************************************************/
module;
#include <SDKDDKVer.h>
#include <afxcontrolbars.h>
export module CMFCDialogDLLApp;

import CMFCDialogDLLDlg;

class CMFCDialogDLLApp : public CWinApp {
public:
	BOOL InitInstance()override;
};

#ifdef _M_IX86
#ifdef _DEBUG
#define HEXCTRL_LIBNAME "HexCtrlx86D"
#else //^^^ _DEBUG / vvv !_DEBUG
#define HEXCTRL_LIBNAME "HexCtrlx86"
#endif //^^^ !_DEBUG
#elif defined(_M_X64) //^^^ _M_IX86 / vvv _M_X64
#ifdef _DEBUG
#define HEXCTRL_LIBNAME "HexCtrlx64D"
#else //^^^ _DEBUG / vvv !_DEBUG
#define HEXCTRL_LIBNAME "HexCtrlx64"
#endif //^^^ !_DEBUG
#elif defined(_M_ARM64) //^^^ _M_X64 / vvv _M_ARM64
#ifdef _DEBUG
#define HEXCTRL_LIBNAME "HexCtrlARM64D"
#else //^^^ _DEBUG / vvv !_DEBUG
#define HEXCTRL_LIBNAME "HexCtrlARM64"
#endif //^^^ _DEBUG
#endif //^^^ _M_ARM64
#pragma comment(lib, HEXCTRL_LIBNAME)

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CMFCDialogDLLApp theApp;

BOOL CMFCDialogDLLApp::InitInstance() {
	CWinApp::InitInstance();

	auto dlg = new CMFCDialogDLLDlg;
	m_pMainWnd = dlg;
	dlg->DoModal();
	delete dlg;

	return FALSE;
}