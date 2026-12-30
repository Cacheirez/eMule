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
#include "StdAfx.h"
#include "DownloadIoDiagnostics.h"
namespace IoDiag = DownloadIoDiagnostics;
#include "updownclient.h"
#include "PartFileWriteThread.h"
#include "emule.h"
#include "partfile.h"
#include "log.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define RUN_STOP	0
#define RUN_IDLE	1

IMPLEMENT_DYNCREATE(CPartFileWriteThread, CWinThread)

static BOOL WINAPI FlushCompletedWrites(HANDLE file)
{
	IoDiag::Scope diagSync(IoDiag::SyncFile, file);
	return ::FlushFileBuffers(file);
}

void CPartFileWriteThread::ReportSyncErrors()
{
	// Called on the GUI/owner thread, never by a disk worker.
	if (const DWORD error = static_cast<DWORD>(::InterlockedExchange(&m_portError, 0)))
		theApp.QueueLogLineEx(LOG_ERROR, _T("Download write worker failed: %s"),
			(LPCTSTR)GetErrorMessage(error, 1));
	if (const DWORD error = m_periodicSync.TakeError())
		theApp.QueueLogLineEx(LOG_ERROR, _T("Asynchronous download file operation failed: %s"),
			(LPCTSTR)GetErrorMessage(error, 1));
}

static BOOL WINAPI GrowDownloadFile(HANDLE pinned, LPCWSTR path, ULONGLONG minimum)
{
	IoDiag::Scope diagResize(IoDiag::ResizeFile, pinned, minimum);
	return FileGrowth::GrowOnly(pinned, path, minimum);
}

CPartFileWriteThread::CPartFileWriteThread()
	: m_eventThreadEnded(FALSE, TRUE)
	, m_hPort()
	, m_Run(RUN_STOP)
	, m_accepting(1)
	, m_stopRequested(0), m_wakePosted(0), m_portError(0)
	, m_peakInFlight(0)
	, m_periodicSync(FlushCompletedWrites, GrowDownloadFile)
{
	AfxBeginThread(RunProc, (LPVOID)this, THREAD_PRIORITY_BELOW_NORMAL);
}

CPartFileWriteThread::~CPartFileWriteThread()
{
	ASSERT(!m_hPort && !m_Run);
}

UINT AFX_CDECL CPartFileWriteThread::RunProc(LPVOID pParam)
{
	DbgSetThreadName("PartWriteThread");
	InitThreadLocale();
	return pParam ? static_cast<CPartFileWriteThread*>(pParam)->RunInternal() : 1;
}

// No allocation or GUI callback is allowed to lose error publication.
static void LogWriteFailure(DWORD error)
{
	try { theApp.QueueDebugLogLineEx(LOG_WARNING, _T("Download write failed: %lu"), error); }
	catch (CException* ex) { ex->Delete(); }
	catch (...) {}
}

void CPartFileWriteThread::EndThread()
{
	IoDiag::Scope diagScope(IoDiag::Shutdown, this);
	{ // Same lock as producers: no admitted work can arrive after this fence.
		CSingleLock lock(&m_lockFlushList, TRUE);
		::InterlockedExchange(&m_accepting, 0);
	}
	m_periodicSync.Stop(); // release ordinary handles while IOCP still runs
	ReportSyncErrors();
	::InterlockedExchange(&m_stopRequested, 1);
	WakeUpCall();
	m_eventThreadEnded.Lock(); // accepted data drains; never kill a disk worker
	ReportSyncErrors();
}

struct PartFileWriteBackend {
	CPartFileWriteThread& thread;
	void Collect() { thread.CollectIncoming(); }
	bool Queued() const { return !thread.m_listToWrite.IsEmpty(); }
	unsigned Pending() const { return static_cast<unsigned>(thread.m_listPendingIO.GetCount()); }
	bool StopRequested() const { return ::InterlockedCompareExchange(&thread.m_stopRequested, 0, 0) != 0; }
	void SubmitOne() { thread.WriteOneBuffer(); }
	void WakeConsumed() { ::InterlockedExchange(&thread.m_wakePosted, 0); }
	void Complete(DWORD bytes, ULONG_PTR key, OVERLAPPED* ov, DWORD error) {
		const OverlappedWrite_Struct* request = reinterpret_cast<OverlappedWrite_Struct*>(ov);
		ASSERT(reinterpret_cast<ULONG_PTR>(request->pFile) == key);
		UNREFERENCED_PARAMETER(key);
		thread.WriteCompletionRoutine(bytes, request, error);
	}
};

UINT CPartFileWriteThread::RunInternal()
{
	m_hPort = ::CreateIoCompletionPort(INVALID_HANDLE_VALUE, 0, 0, 1);
	DWORD error = 0;
	if (!m_hPort) error = ::GetLastError();
	else {
		::InterlockedExchange(&m_Run, RUN_IDLE);
		PartFileWriteBackend backend = {*this};
		try { error = BoundedWritePump::Run(m_hPort, backend); }
		catch (CMemoryException* ex) { ex->Delete(); error = ERROR_NOT_ENOUGH_MEMORY; }
		catch (CException* ex) { ex->Delete(); error = ERROR_WRITE_FAULT; }
		catch (...) { error = ERROR_UNHANDLED_EXCEPTION; }
	}
	if (error) FailPortAndDrain(error);
	::InterlockedExchange(&m_accepting, 0);
	::InterlockedExchange(&m_Run, RUN_STOP);
	if (m_hPort) ::CloseHandle(m_hPort);
	m_hPort = NULL;
	m_eventThreadEnded.SetEvent(); // also on initialization failure
	return error;
}

void CPartFileWriteThread::CollectIncoming()
{
	IoDiag::Scope diagLock(IoDiag::QueueLock, this);
	CSingleLock lock(&m_lockFlushList, TRUE);
	diagLock.Stop();
	while (!m_FlushList.IsEmpty() && m_listToWrite.GetCount() < BoundedWritePump::Capacity) {
		m_listToWrite.AddTail(m_FlushList.GetHead()); // allocate BEFORE removing ownership
		m_FlushList.RemoveHead();
	}
}

bool CPartFileWriteThread::HasPendingFile(const CPartFile* file) const
{
	for (POSITION pos = m_listPendingIO.GetHeadPosition(); pos;)
		if (m_listPendingIO.GetNext(pos)->pFile == file) return true;
	return false;
}

void CPartFileWriteThread::FailUnsubmitted(const ToWrite& item, DWORD error)
{
	CPartFile* file = item.pFile;
	PartFileBufferedData* buffer = item.pBuffer;
	LogWriteFailure(error);
	if (buffer->data) {
		buffer->dwError = error;
		::InterlockedDecrement(&file->m_iWrites); // PB_PENDING still pins owner/buffer
		buffer->flushed = PB_ERROR; // LAST access; no file/buffer use after publication
	} else {
		::InterlockedCompareExchange(&file->m_asyncWriteError, static_cast<LONG>(error), 0);
		delete buffer;
		::InterlockedDecrement(&file->m_iWrites); // LAST file access
	}
}

void CPartFileWriteThread::WriteOneBuffer()
{
	const ToWrite item = m_listToWrite.RemoveHead();
	CPartFile* file = item.pFile;
	PartFileBufferedData* buffer = item.pBuffer;
	IoDiag::Record(IoDiag::QueueState, 0, file, buffer->end - buffer->start + 1, m_listToWrite.GetCount());
	if (item.diagQueuedAt)
		IoDiag::Record(IoDiag::WriteQueueAge, 0, file, 0, 0, 0, IoDiag::Now() - item.diagQueuedAt);
	DWORD error = 0;
	if (!AddFile(file, error)) { FailUnsubmitted(item, error); return; }
	OverlappedWrite_Struct* request = NULL;
	try {
		request = new OverlappedWrite_Struct();
		request->oOverlap.Offset = static_cast<DWORD>(buffer->start);
		request->oOverlap.OffsetHigh = static_cast<DWORD>(buffer->start >> 32);
		request->pFile = file;
		request->pBuffer = buffer;
		request->diagQueuedAt = item.diagQueuedAt;
		request->pos = m_listPendingIO.AddTail(request); // all bookkeeping BEFORE kernel submission
	} catch (CException* ex) {
		ex->Delete(); delete request; FailUnsubmitted(item, ERROR_NOT_ENOUGH_MEMORY); return;
	} catch (...) {
		delete request; FailUnsubmitted(item, ERROR_NOT_ENOUGH_MEMORY); return;
	}
	static const BYTE zero = 0;
	IoDiag::Scope diagSubmit(IoDiag::WriteSubmit, file);
	const BOOL ok = ::WriteFile(file->m_hWrite, buffer->data ? buffer->data : &zero,
		static_cast<DWORD>(buffer->end - buffer->start + 1), NULL, &request->oOverlap);
	error = ok ? 0 : ::GetLastError();
	diagSubmit.Stop();
	if (!ok && error != ERROR_IO_PENDING) {
		m_listPendingIO.RemoveAt(request->pos);
		delete request;
		if (!HasPendingFile(file)) RemFile(file); // never close a handle with live requests
		FailUnsubmitted(item, error);
		return;
	}
	const unsigned pending = static_cast<unsigned>(m_listPendingIO.GetCount());
	if (pending > m_peakInFlight) m_peakInFlight = pending;
	ASSERT(pending <= BoundedWritePump::Capacity);
	IoDiag::Record(IoDiag::WriteInFlight, 0, this, pending, BoundedWritePump::Capacity);
}

void CPartFileWriteThread::WriteCompletionRoutine(DWORD bytes, const OverlappedWrite_Struct* request, DWORD error)
{
	CPartFile* file = request->pFile;
	PartFileBufferedData* buffer = request->pBuffer;
	const DWORD expected = static_cast<DWORD>(buffer->end - buffer->start + 1);
	if (request->diagQueuedAt)
		IoDiag::Record(IoDiag::WriteComplete, 0, file, bytes, m_listPendingIO.GetCount(), 0, IoDiag::Now() - request->diagQueuedAt);
	m_listPendingIO.RemoveAt(request->pos);
	error = BoundedWritePump::CompletionError(bytes, expected, error);
	if (!error && !buffer->data) {
		try { // retain the full-allocation sentinel contract and expose its failures
			IoDiag::Scope diagSync(IoDiag::SyncFile, file);
			if (!::FlushFileBuffers(file->m_hWrite)) error = ::GetLastError();
			diagSync.Stop();
			if (!error) file->m_hpartfile.SetLength(buffer->start);
		} catch (CFileException* ex) {
			error = ex->m_lOsError ? static_cast<DWORD>(ex->m_lOsError) : ERROR_WRITE_FAULT; ex->Delete();
		} catch (CException* ex) { ex->Delete(); error = ERROR_WRITE_FAULT; }
		catch (...) { error = ERROR_WRITE_FAULT; }
	}
	if (error) {
		LogWriteFailure(error);
		if (!HasPendingFile(file)) RemFile(file);
	}
	IoDiag::Record(IoDiag::WriteInFlight, 0, this, m_listPendingIO.GetCount(), BoundedWritePump::Capacity);
	delete request;
	if (buffer->data) {
		buffer->dwError = error;
		::InterlockedDecrement(&file->m_iWrites); // PB_PENDING still pins owner/buffer
		buffer->flushed = error ? PB_ERROR : PB_WRITTEN; // LAST access; counter already retired
	} else {
		if (error) ::InterlockedCompareExchange(&file->m_asyncWriteError, static_cast<LONG>(error), 0);
		delete buffer;
		::InterlockedDecrement(&file->m_iWrites); // LAST file access
	}
}

void CPartFileWriteThread::FailPortAndDrain(DWORD error)
{
	{ CSingleLock lock(&m_lockFlushList, TRUE); ::InterlockedExchange(&m_accepting, 0); }
	::InterlockedExchange(&m_portError, static_cast<LONG>(error));
	while (!m_listToWrite.IsEmpty()) FailUnsubmitted(m_listToWrite.RemoveHead(), error);
	for (;;) {
		ToWrite item = {};
		{ CSingleLock lock(&m_lockFlushList, TRUE);
			if (m_FlushList.IsEmpty()) break;
			item = m_FlushList.RemoveHead();
		}
		FailUnsubmitted(item, error);
	}
	// This thread issued every operation. CancelIo is available on the XP target.
	// The admitted counter prevents owner destruction/handle close until retirement.
	for (POSITION pos = m_listPendingIO.GetHeadPosition(); pos;)
		::CancelIo(m_listPendingIO.GetNext(pos)->pFile->m_hWrite);
	while (!m_listPendingIO.IsEmpty()) {
		OverlappedWrite_Struct* request = m_listPendingIO.GetHead();
		DWORD bytes = 0, completionError = 0;
		for (;;) {
			if (::GetOverlappedResult(request->pFile->m_hWrite, &request->oOverlap, &bytes, TRUE)) { completionError = 0; break; }
			completionError = ::GetLastError();
			if (completionError != ERROR_IO_INCOMPLETE) break;
			::Sleep(1);
		}
		WriteCompletionRoutine(bytes, request, completionError);
	}
}

bool CPartFileWriteThread::AddFile(CPartFile* file, DWORD& error)
{
	error = 0;
	if (!file) { error = ERROR_INVALID_PARAMETER; return false; }
	if (file->m_hWrite == INVALID_HANDLE_VALUE) {
		const CString path(RemoveFileExtension(file->GetFullName()));
		file->m_hWrite = ::CreateFile(path, GENERIC_WRITE, FILE_SHARE_WRITE | FILE_SHARE_READ | FILE_SHARE_DELETE,
			NULL, OPEN_EXISTING, FILE_FLAG_OVERLAPPED, NULL);
		if (file->m_hWrite == INVALID_HANDLE_VALUE) { error = ::GetLastError(); return false; }
		if (m_hPort != ::CreateIoCompletionPort(file->m_hWrite, m_hPort, reinterpret_cast<ULONG_PTR>(file), 0)) {
			error = ::GetLastError(); RemFile(file); return false;
		}
	}
	return true;
}

void CPartFileWriteThread::RemFile(CPartFile *pFile)
{
	ASSERT(pFile);
	if (pFile->m_hWrite != INVALID_HANDLE_VALUE) {
		VERIFY(::CloseHandle(pFile->m_hWrite));
		pFile->m_hWrite = INVALID_HANDLE_VALUE;
	}
}

void CPartFileWriteThread::WakeUpCall()
{
	if (m_hPort && ::InterlockedCompareExchange(&m_wakePosted, 1, 0) == 0) {
		if (!::PostQueuedCompletionStatus(m_hPort, 0, BoundedWritePump::WakeKey, NULL))
			::InterlockedExchange(&m_wakePosted, 0); // periodic pump poll is a safety net
	}
}
