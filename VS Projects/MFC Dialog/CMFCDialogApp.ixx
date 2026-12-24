/****************************************************************************************
* Copyright © 2018-present Jovibor https://github.com/jovibor/                          *
* Hex Control for Windows applications.                                                 *
* Official git repository: https://github.com/jovibor/HexCtrl/                          *
* This software is available under "The HexCtrl License", see the LICENSE file.         *
****************************************************************************************/
module;
#include <SDKDDKVer.h>
#include <afxcontrolbars.h>
#include <DbgHelp.h>
export module CMFCDialogApp;

import CMFCDialogDlg;

#ifdef _DEBUG
#pragma comment(lib, "DbgHelp.lib")

int __cdecl CrtReportHook(int nRptType, wchar_t* szMsg, int* pRetVal) {
	if (nRptType != _CRT_ASSERT) {
		return FALSE;
	}

	if (FILE* fp = nullptr; _wfopen_s(&fp, L"debug_assert.log", L"a, ccs=UTF-8") == 0 && fp != nullptr) {
		fwprintf(fp, L"=== ASSERTION ===\n%s\n", szMsg ? szMsg : L"(null)");

		void* arrStack[32] { };
		const auto u16Frames = ::RtlCaptureStackBackTrace(0, 32, arrStack, nullptr);
		const auto hProc = ::GetCurrentProcess();
		::SymInitialize(hProc, nullptr, TRUE);

		alignas(SYMBOL_INFOW) char symBuf[sizeof(SYMBOL_INFOW) + 256 * sizeof(wchar_t)] { };
		auto* pSym = reinterpret_cast<SYMBOL_INFOW*>(symBuf);
		pSym->SizeOfStruct = sizeof(SYMBOL_INFOW);
		pSym->MaxNameLen = 255;

		for (std::uint16_t i = 0; i < u16Frames; ++i) {
			const auto u64Addr = reinterpret_cast<DWORD64>(arrStack[i]);
			DWORD64 u64Disp { };
			if (::SymFromAddrW(hProc, u64Addr, &u64Disp, pSym)) {
				IMAGEHLP_LINEW64 line { .SizeOfStruct = sizeof(IMAGEHLP_LINEW64) };
				DWORD dwLineDisp { };
				if (::SymGetLineFromAddrW64(hProc, u64Addr, &dwLineDisp, &line)) {
					fwprintf(fp, L"  [%2u] %s (%s:%lu)\n", i, pSym->Name, line.FileName, line.LineNumber);
				}
				else {
					fwprintf(fp, L"  [%2u] %s + 0x%llX\n", i, pSym->Name, u64Disp);
				}
			}
		}

		fwprintf(fp, L"\n");
		fclose(fp);
	}

	*pRetVal = 0; //Continue showing the normal assertion dialog (or set to 1 to break).

	return FALSE;
}
#endif

class CMFCDialogApp : public CWinApp {
public:
	BOOL InitInstance()override;
};


#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CMFCDialogApp theApp;

BOOL CMFCDialogApp::InitInstance() {
#ifdef _DEBUG
	::_CrtSetReportHookW2(_CRT_RPTHOOK_INSTALL, CrtReportHook);
#endif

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