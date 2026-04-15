// MagicScannerDlg.h : header file
//

#pragma once
#include <atomic>
#include <thread>
#include <mutex>
#include <queue>
#include <condition_variable>
#include <filesystem>

#define WM_USER_FILE_FOUND (WM_USER + 1)
#define WM_USER_SCAN_DONE  (WM_USER + 2)

class CSafeQueue
{
private:
	std::queue<CString*> m_queue;
	std::mutex m_mutex;
	std::condition_variable m_cond;
	bool m_bFinished = false;

public:
	void Push(const CString& str)
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		m_queue.push(new CString(str));
		m_cond.notify_one();
	}

	bool Pop(CString*& pStr)
	{
		std::unique_lock<std::mutex> lock(m_mutex);
		m_cond.wait(lock, [this] { return !m_queue.empty() || m_bFinished; });
		if (!m_queue.empty())
		{
			pStr = m_queue.front();
			m_queue.pop();
			return true;
		}
		return false;
	}

	void Finish()
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		m_bFinished = true;
		m_cond.notify_all();
	}

	void Clear()
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		std::queue<CString*> empty;
		std::swap(m_queue, empty);
		m_bFinished = false;
	}
};

extern std::atomic<bool> m_bIsScanning;
extern std::atomic<bool> m_bIsPaused;
extern std::atomic<bool> m_bIsStopped;

extern int m_totalScanned;
extern int m_totalFound;

// CMagicScannerDlg dialog
class CMagicScannerDlg : public CDialogEx
{
// Construction
public:
	CSafeQueue m_pathQueue;

	CMagicScannerDlg(CWnd* pParent = nullptr);    // standard constructor

    // thread used for scanning
    std::thread m_workerThread;
	std::thread m_producerThread;
	std::vector<BYTE> m_targetMagic;
	std::atomic<int> m_activeConsumers{0};

	HWND m_hDialogWnd;

	void ProducerTask(CString folderPath);
	void ConsumerTask();

	afx_msg LRESULT OnFileFound(WPARAM wParam, LPARAM lParam);

	// Dialog Data
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_MAGICSCANNER_DIALOG };
#endif

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support


// Implementation
protected:
	HICON m_hIcon;

	// Generated message map functions
	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	DECLARE_MESSAGE_MAP()
public:
	CString m_strExt;
	CString m_strPath;
	CListCtrl m_listResults;
	afx_msg void OnBnClickedBtnBrowse();
	afx_msg void OnLvnItemchangedListResults(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnEnChangeEditExt();
	afx_msg void OnBnClickedBtnScan();
	afx_msg void OnBnClickedBtnPause();
	afx_msg void OnBnClickedBtnStop();

	afx_msg LRESULT OnScanUpdate(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnScanFinished(WPARAM wParam, LPARAM lParam);
};
