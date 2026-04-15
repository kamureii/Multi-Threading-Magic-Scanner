// MagicScannerDlg.cpp : implementation file
//

#include "pch.h"
#include "framework.h"
#include "MagicScanner.h"
#include "MagicScannerDlg.h"
#include "afxdialogex.h"
#include <filesystem>
#include <vector>
#include <algorithm>
#include <cwchar>
#include <thread>
#include <chrono>
#include <cctype>
#include <afx.h>
#include "PathResource.h"

#define WM_SCAN_UPDATE  (WM_APP + 1)
#define WM_SCAN_FINISHED (WM_APP + 2)

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// Globals
std::atomic<bool> m_bIsScanning{ false };
std::atomic<bool> m_bIsPaused{ false };
std::atomic<bool> m_bIsStopped{ false };

int m_totalScanned = 0;
int m_totalFound = 0;

// forward - (none)


// CAboutDlg dialog used for App About

class CAboutDlg : public CDialogEx
{
public:
	CAboutDlg();

// Dialog Data
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_ABOUTBOX };
#endif

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

// Implementation
protected:
	DECLARE_MESSAGE_MAP()
};

CAboutDlg::CAboutDlg() : CDialogEx(IDD_ABOUTBOX)
{
}

void CMagicScannerDlg::OnBnClickedBtnPause()
{
    // toggle pause
    m_bIsPaused = !m_bIsPaused.load();
    CWnd* pBtnPause = GetDlgItem(IDC_BTN_PAUSE);
    if (pBtnPause)
    {
        if (m_bIsPaused)
            pBtnPause->SetWindowText(_T("Resume"));
        else
            pBtnPause->SetWindowText(_T("Pause"));
    }
}

void CMagicScannerDlg::OnBnClickedBtnStop()
{
    m_bIsPaused = true;

    int result = MessageBox(_T("Are you sure to stop the progress?"),
        _T("Yes"), MB_YESNO | MB_ICONQUESTION);
    if (result == IDYES) {
        m_bIsStopped = true; 
    }
    else {
        m_bIsPaused = false; 
    }
}

LRESULT CMagicScannerDlg::OnScanUpdate(WPARAM /*wParam*/, LPARAM lParam)
{
    CString* p = reinterpret_cast<CString*>(lParam);
    if (p)
    {
        int idx = m_listResults.GetItemCount();
        m_listResults.InsertItem(idx, *p);
        m_listResults.SetItemText(idx, 1, _T("Matched"));
        delete p;
    }
    return 0;
}

LRESULT CMagicScannerDlg::OnScanFinished(WPARAM wParam, LPARAM /*lParam*/)
{
    m_bIsScanning = false;
    m_bIsPaused = false;
    m_bIsStopped = false;

    CWnd* pBtnScan = GetDlgItem(IDC_BTN_SCAN);
    CWnd* pBtnPause = GetDlgItem(IDC_BTN_PAUSE);
    CWnd* pBtnStop = GetDlgItem(IDC_BTN_STOP);
    if (pBtnScan) pBtnScan->EnableWindow(TRUE);
    if (pBtnPause) { pBtnPause->EnableWindow(FALSE); pBtnPause->SetWindowText(_T("Pause")); }
    if (pBtnStop) pBtnStop->EnableWindow(FALSE);

    int totalFound = (int)wParam;
    CString report;
    report.Format(_T("Scan finished. Found %d matches."), totalFound);
    AfxMessageBox(report);
    return 0;
}

void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialogEx)
END_MESSAGE_MAP()


// CMagicScannerDlg dialog



CMagicScannerDlg::CMagicScannerDlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_MAGICSCANNER_DIALOG, pParent)
	, m_strExt(_T(""))
	, m_strPath(_T(""))
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void CMagicScannerDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Text(pDX, IDC_EDIT_EXT, m_strExt);
	DDX_Text(pDX, IDC_EDIT_PATH, m_strPath);
	DDX_Control(pDX, IDC_LIST_RESULTS, m_listResults);
}

BEGIN_MESSAGE_MAP(CMagicScannerDlg, CDialogEx)
	ON_WM_SYSCOMMAND()
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_BN_CLICKED(IDC_BTN_BROWSE, &CMagicScannerDlg::OnBnClickedBtnBrowse)
	ON_NOTIFY(LVN_ITEMCHANGED, IDC_LIST_RESULTS, &CMagicScannerDlg::OnLvnItemchangedListResults)
	ON_EN_CHANGE(IDC_EDIT_EXT, &CMagicScannerDlg::OnEnChangeEditExt)
	ON_BN_CLICKED(IDC_BTN_SCAN, &CMagicScannerDlg::OnBnClickedBtnScan)
	ON_BN_CLICKED(IDC_BTN_PAUSE, &CMagicScannerDlg::OnBnClickedBtnPause)
	ON_BN_CLICKED(IDC_BTN_STOP, &CMagicScannerDlg::OnBnClickedBtnStop)
	ON_MESSAGE(WM_SCAN_UPDATE, OnScanUpdate)
	ON_MESSAGE(WM_SCAN_FINISHED, OnScanFinished)
END_MESSAGE_MAP()


// CMagicScannerDlg message handlers

BOOL CMagicScannerDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	// Add "About..." menu item to system menu.

	// IDM_ABOUTBOX must be in the system command range.
	ASSERT((IDM_ABOUTBOX & 0xFFF0) == IDM_ABOUTBOX);
	ASSERT(IDM_ABOUTBOX < 0xF000);

	CMenu* pSysMenu = GetSystemMenu(FALSE);
	if (pSysMenu != nullptr)
	{
		BOOL bNameValid;
		CString strAboutMenu;
		bNameValid = strAboutMenu.LoadString(IDS_ABOUTBOX);
		ASSERT(bNameValid);
		if (!strAboutMenu.IsEmpty())
		{
			pSysMenu->AppendMenu(MF_SEPARATOR);
			pSysMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, strAboutMenu);
		}
	}

	// Set the icon for this dialog.  The framework does this automatically
	//  when the application's main window is not a dialog
	SetIcon(m_hIcon, TRUE);			// Set big icon
	SetIcon(m_hIcon, FALSE);		// Set small icon

	// TODO: Add extra initialization here
	m_listResults.InsertColumn(0, _T("File path"), LVCFMT_LEFT, 300);
	m_listResults.InsertColumn(1, _T("Result"), LVCFMT_LEFT, 100);
	m_listResults.SetExtendedStyle(LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);

	return TRUE;  // return TRUE  unless you set the focus to a control
}

void CMagicScannerDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
	if ((nID & 0xFFF0) == IDM_ABOUTBOX)
	{
		CAboutDlg dlgAbout;
		dlgAbout.DoModal();
	}
	else
	{
		CDialogEx::OnSysCommand(nID, lParam);
	}
}

// If you add a minimize button to your dialog, you will need the code below
//  to draw the icon.  For MFC applications using the document/view model,
//  this is automatically done for you by the framework.

void CMagicScannerDlg::OnPaint()
{
	if (IsIconic())
	{
		CPaintDC dc(this); // device context for painting

		SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

		// Center icon in client rectangle
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// Draw the icon
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDialogEx::OnPaint();
	}
}

// The system calls this function to obtain the cursor to display while the user drags
//  the minimized window.
HCURSOR CMagicScannerDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}

void CMagicScannerDlg::OnBnClickedBtnBrowse()
{
	// TODO: Add your control notification handler code here
	CFolderPickerDialog dlg(NULL, 0, this);

	if(dlg.DoModal() == IDOK)
	{
		m_strPath = dlg.GetFolderPath();
		UpdateData(FALSE);
	}
}

void CMagicScannerDlg::OnLvnItemchangedListResults(NMHDR* pNMHDR, LRESULT* pResult)
{
	LPNMLISTVIEW pNMLV = reinterpret_cast<LPNMLISTVIEW>(pNMHDR);
	// TODO: Add your control notification handler code here
	*pResult = 0;
}
	
// Handler for EN_CHANGE of the extension edit control
void CMagicScannerDlg::OnEnChangeEditExt()
{
	// TODO: If this is a RICHEDIT control, the control will not
	// send this notification unless you override the CDialogEx::OnInitDialog()
	// function and call CRichEditCtrl().SetEventMask()
	// with the ENM_CHANGE flag ORed into the mask.

	// TODO: Add your control notification handler code here
}

void CMagicScannerDlg::OnBnClickedBtnScan()
{
	CString folderPath, extension;
	GetDlgItemText(IDC_EDIT_PATH, folderPath);
	GetDlgItemText(IDC_EDIT_EXT, extension);

	if (folderPath.IsEmpty() || extension.IsEmpty())
	{
		AfxMessageBox(_T("Please specify both folder path and magic number."));
		return;
	}
	
	extension.MakeLower();
	const std::vector<BYTE>* pMagic = PathResource::GetResourcePath(extension);
	if (!pMagic)
	{
		AfxMessageBox(_T("Unsupported file extension. Please enter a valid extension like .exe, .jpg, etc."));
		return;
	}
	m_targetMagic = *pMagic;

    // Clear list control (CListCtrl) properly
	m_listResults.DeleteAllItems();

	// initialize scanning state
	m_pathQueue.Clear();
	m_bIsStopped = false;
	m_bIsPaused = false;
	m_bIsScanning = true;
	m_totalFound = 0;
	m_totalScanned = 0;

	GetDlgItem(IDC_BTN_SCAN)->EnableWindow(FALSE);

	// start producer
	m_producerThread = std::thread(&CMagicScannerDlg::ProducerTask, this, folderPath);
	m_producerThread.detach();

	unsigned int numThreads = std::thread::hardware_concurrency();
	if (numThreads > 16) numThreads = 16;
	if (numThreads == 0) numThreads = 4;

    // start consumers
	m_activeConsumers = (int)numThreads;
	for (unsigned int i = 0; i < numThreads; ++i) {
		std::thread t(&CMagicScannerDlg::ConsumerTask, this);
		t.detach();
	}
}

// Helper: check whether the file at filePath starts with the bytes in the
// provided expected byte vector.
static bool CheckMagicNumberBytes(const CString& filePath, const std::vector<BYTE>& expected)
{
    CFile file;
	if (!file.Open(filePath, CFile::modeRead | CFile::shareDenyNone))
		return false;

	size_t bufSize = expected.size();
	if (bufSize == 0)
		return false;

	std::vector<unsigned char> actual(bufSize);
	UINT bytesRead = file.Read(actual.data(), (UINT)bufSize);
	file.Close();

	if ((size_t)bytesRead != bufSize)
		return false;

	return std::equal(expected.begin(), expected.end(), actual.begin());
}

void CMagicScannerDlg::ProducerTask(CString folderPath)
{
    // This function is not used in the current implementation, but can be implemented to enqueue file paths for scanning.
	std::filesystem::path pathStr((LPCTSTR)folderPath);

    try {
		for (const auto& entry : std::filesystem::recursive_directory_iterator(pathStr))
        {
            if(m_bIsStopped)
			break;

            while (m_bIsPaused && !m_bIsStopped) {
                std::this_thread::sleep_for(std::chrono::milliseconds(200));

            }

            if (entry.is_regular_file())
            {
                m_pathQueue.Push(entry.path().wstring().c_str());
            }
        }
    }
    catch (...) {

    }

	m_pathQueue.Finish();
}

void CMagicScannerDlg::ConsumerTask()
{
    // This function is not used in the current implementation, but can be implemented to dequeue file paths and perform scanning.
    CString* filePath = nullptr;
    while (m_pathQueue.Pop(filePath))
    {
        if (m_bIsStopped) break;

		while (m_bIsPaused && !m_bIsStopped) {
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
        }
		// increment scanned count
		++m_totalScanned;

		if (!m_targetMagic.empty() && CheckMagicNumberBytes(*filePath, m_targetMagic))
        {
            m_totalFound++;
            CString* p = new CString(*filePath);
            PostMessage(WM_SCAN_UPDATE, 0, (LPARAM)p);
        }
        delete filePath;
    }

	// consumer exiting - decrement active counter and if last, signal finished
	if (--m_activeConsumers == 0) {
		// post finished message with total found
		PostMessage(WM_SCAN_FINISHED, (WPARAM)m_totalFound, 0);
	}
}

LRESULT CMagicScannerDlg::OnFileFound(WPARAM wParam, LPARAM lParam) {
	CString* pFilePath = (CString*)wParam;

	if (pFilePath) {
		CListBox* pList = (CListBox*)GetDlgItem(IDC_LIST_RESULTS);
		if (pList) {
			pList->AddString(*pFilePath);
		}

		delete pFilePath;
	}
	return 0;
}