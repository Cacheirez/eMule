//this file is part of eMule
//Copyright (C)2020-2026 Merkur ( strEmail.Format("%s@%s", "devteam", "emule-project.net") / https://www.emule-project.net )
//
//This program is free software; you can redistribute it and/or
//modify it under the terms of the GNU General Public License
//as published by the Free Software Foundation; either
//version 2 of the License, or (at your option) any later version.
//
//This program is distributed in the hope that it will be useful,
//but WITHOUT ANY WARRANTY; without even the implied warranty of
//MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//GNU General Public License for more details.
//
//You should have received a copy of the GNU General Public License
//along with this program; if not, write to the Free Software
//Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
#pragma once
#include "AsyncFileSync.h"
#include "BoundedWritePump.h"

class CPartFile;
struct PartFileBufferedData;

struct ToWrite
{
	CPartFile *pFile;
	PartFileBufferedData *pBuffer;
	ULONGLONG diagQueuedAt;
};

struct OverlappedWrite_Struct
{
	OVERLAPPED				oOverlap; // must be the first member
	CPartFile				*pFile;
	PartFileBufferedData	*pBuffer;
	POSITION				pos; // in m_listPendingIO
	ULONGLONG diagQueuedAt;
};

class CPartFileWriteThread : public CWinThread
{
	DECLARE_DYNCREATE(CPartFileWriteThread)
public:
	CPartFileWriteThread();
	~CPartFileWriteThread();
	CPartFileWriteThread(const CPartFileWriteThread&) = delete;
	CPartFileWriteThread& operator=(const CPartFileWriteThread&) = delete;
	CCriticalSection m_lockWriteList;

	void	EndThread();	//completionkey == 0
	void	WakeUpCall();	//completionkey == -1
	bool	IsRunning() const { return ::InterlockedCompareExchange(&m_Run, 0, 0) > 0
		&& ::InterlockedCompareExchange(&m_accepting, 0, 0) != 0; }
	bool	AddFile(CPartFile *pFile, DWORD& error);
	AsyncFileSync::Service& PeriodicSync() { return m_periodicSync; }
	void ReportSyncErrors();
	static void	RemFile(CPartFile *pFile);

	CCriticalSection m_lockFlushList;
	CList<ToWrite> m_FlushList;

private:
	friend struct PartFileWriteBackend;
	static UINT AFX_CDECL RunProc(LPVOID pParam);
	UINT	RunInternal();

	void CollectIncoming();
	void WriteOneBuffer();
	void WriteCompletionRoutine(DWORD bytes, const OverlappedWrite_Struct *request, DWORD error);
	void FailUnsubmitted(const ToWrite& item, DWORD error);
	void FailPortAndDrain(DWORD error);
	bool HasPendingFile(const CPartFile* file) const;

	CList<ToWrite>	m_listToWrite;
	CTypedPtrList<CPtrList, OverlappedWrite_Struct*>	m_listPendingIO;

	CEvent	m_eventThreadEnded;
	HANDLE	m_hPort;
	mutable volatile LONG m_Run;
	mutable volatile LONG m_accepting;
	volatile LONG m_stopRequested, m_wakePosted, m_portError;
	unsigned m_peakInFlight; // inspectable even with the recorder disabled
	AsyncFileSync::Service m_periodicSync;
};