/****************************************************************************************
* Copyright © 2018-present Jovibor https://github.com/jovibor/                          *
* Hex Control for Windows applications.                                                 *
* Official git repository: https://github.com/jovibor/HexCtrl/                          *
* This software is available under "The HexCtrl License", see the LICENSE file.         *
****************************************************************************************/
module;
#include <SDKDDKVer.h>
#include <afxcontrolbars.h>
export module CMFCDialogApp;

import CMFCDialogDlg;

class CMFCDialogApp : public CWinApp {
public:
	BOOL InitInstance() override;
};


#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CMFCDialogApp theApp;

BOOL CMFCDialogApp::InitInstance() {
	CWinApp::InitInstance();

	// Activate "Windows Native" visual manager for enabling themes in MFC controls
	CMFCVisualManager::SetDefaultManager(RUNTIME_CLASS(CMFCVisualManagerWindows));

	const auto pDlg = new CMFCDialogDlg;
	CCommandLineInfo cmdInfo;
	ParseCommandLine(cmdInfo);
	if (!cmdInfo.m_strFileName.IsEmpty()) {
		pDlg->SetStartupFile(cmdInfo.m_strFileName);
	}

	m_pMainWnd = pDlg;
	pDlg->DoModal();
	delete pDlg;

	// Since the dialog has been closed, return FALSE so that we exit the
	// application, rather than start the application's message pump.
	return FALSE;
}