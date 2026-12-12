// SPDX-License-Identifier: GPL-2.0-or-later
// Worker-only size validation. A trimming plan requires an owner admission fence
// and zero admitted writes until its result has been consumed.
#pragma once
#include <windows.h>
namespace FileExtent {
struct Plan {
    ULONGLONG minimum, maximum, floor;
    bool mayTrim;
    bool Valid() const { return maximum && maximum<=0x7fffffffffffffffULL && minimum<=maximum && floor<=maximum; }
};
struct Result { ULONGLONG before, length; };
inline BOOL WINAPI Apply(HANDLE pinned,LPCWSTR path,const Plan& plan,Result& result) {
    result=Result{};
    if(!plan.Valid()||!path||!*path){::SetLastError(ERROR_INVALID_PARAMETER);return FALSE;}
    BY_HANDLE_FILE_INFORMATION original={};
    if(!::GetFileInformationByHandle(pinned,&original))return FALSE;
    HANDLE file=::CreateFileW(path,GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE)return FALSE;
    DWORD error=0;BY_HANDLE_FILE_INFORMATION named={};LARGE_INTEGER size={};
    if(!::GetFileInformationByHandle(file,&named))error=::GetLastError();
    else if((!original.nFileIndexLow&&!original.nFileIndexHigh)||original.dwVolumeSerialNumber!=named.dwVolumeSerialNumber
        ||original.nFileIndexLow!=named.nFileIndexLow||original.nFileIndexHigh!=named.nFileIndexHigh)error=ERROR_FILE_INVALID;
    else if(!::GetFileSizeEx(file,&size))error=::GetLastError();
    else if(size.QuadPart<0||static_cast<ULONGLONG>(size.QuadPart)<plan.floor)error=ERROR_FILE_INVALID;
    else {
        result.before=static_cast<ULONGLONG>(size.QuadPart);result.length=result.before;
        ULONGLONG target=result.before;
        if(result.before>plan.maximum&&plan.mayTrim)target=plan.maximum;
        else if(result.before<plan.minimum)target=plan.minimum;
        if(target!=result.before) {
            LARGE_INTEGER position;position.QuadPart=static_cast<LONGLONG>(target);
            if(!::SetFilePointerEx(file,position,nullptr,FILE_BEGIN)||!::SetEndOfFile(file))error=::GetLastError();
            else if(!::GetFileSizeEx(file,&size))error=::GetLastError();
            else if(size.QuadPart<0||static_cast<ULONGLONG>(size.QuadPart)<plan.minimum
                ||(plan.mayTrim&&static_cast<ULONGLONG>(size.QuadPart)>plan.maximum))error=ERROR_FILE_INVALID;
            else result.length=static_cast<ULONGLONG>(size.QuadPart);
        }
    }
    if(!::CloseHandle(file)&&!error)error=::GetLastError();
    if(error)::SetLastError(error);return error==0;
}
// Used by the application and native tests. A requested size is never a confirmed
// extent; oversized observations stop new admissions until exclusive validation.
class State {
public:
    State():m_length(0),m_known(false),m_trim(false),m_failed(false){}
    void Seed(ULONGLONG size){m_length=size;m_known=true;m_trim=m_failed=false;}
    void Fail(){m_failed=true;}
    bool Known() const{return m_known;}
    ULONGLONG Length() const{return m_length;}
    bool NeedsTrim() const{return m_trim;}
    ULONGLONG Needed(ULONGLONG total) const{return !m_known||m_failed?total:m_length<total?total-m_length:0;}
    bool Covers(ULONGLONG end,bool exclusive) const{return m_known&&!m_trim&&!m_failed&&!exclusive&&end<m_length;}
    void Accept(const Plan& plan,const Result& result) {
        m_trim=result.length>plan.maximum;
        m_length=m_trim?plan.maximum:result.length;m_known=true;m_failed=false;
    }
private:
    ULONGLONG m_length;bool m_known,m_trim,m_failed;
};
}
