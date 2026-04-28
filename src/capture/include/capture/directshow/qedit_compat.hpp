#pragma once

// Sample Grabber interfaces (deprecated by Microsoft but still works)
// These definitions are needed because qedit.h is not available in modern Windows SDK

#include <dshow.h>

#ifndef __qedit_h__
#define __qedit_h__

// Interface declarations with GUID attributes for ComPtr compatibility
interface __declspec(uuid("0579154A-2B53-4994-B0D0-E773148EFF85"))
ISampleGrabberCB : public IUnknown {
    virtual STDMETHODIMP SampleCB(double SampleTime, IMediaSample *pSample) = 0;
    virtual STDMETHODIMP BufferCB(double SampleTime, BYTE *pBuffer, long BufferLen) = 0;
};

interface __declspec(uuid("6B652FFF-11FE-4fce-92AD-0266B5D7C78F"))
ISampleGrabber : public IUnknown {
    virtual HRESULT STDMETHODCALLTYPE SetOneShot(BOOL OneShot) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetMediaType(const AM_MEDIA_TYPE *pType) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetConnectedMediaType(AM_MEDIA_TYPE *pType) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetBufferSamples(BOOL BufferThem) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetCurrentBuffer(long *pBufferSize, long *pBuffer) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetCurrentSample(IMediaSample **ppSample) = 0;
    virtual HRESULT STDMETHODCALLTYPE SetCallback(ISampleGrabberCB *pCallback, long WhichMethodToCallback) = 0;
};

// GUID declarations (extern to avoid multiple definitions)
// The actual GUIDs are defined in ds_capture_graph.cpp using DEFINE_GUID
extern "C" {
    extern const GUID CLSID_SampleGrabber;
    extern const GUID IID_ISampleGrabber;
    extern const GUID IID_ISampleGrabberCB;
    extern const GUID CLSID_NullRenderer;
}

#endif // __qedit_h__
