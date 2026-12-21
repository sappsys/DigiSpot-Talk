/*
	Copyright (C) 2026 M8NLR

	This program is free software: you can redistribute it and/or modify
	it under the terms of the GNU General Public License as published by
	the Free Software Foundation, either version 3 of the License, or
	(at your option) any later version.
*/

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <setupapi.h>
#include <cfgmgr32.h>
#include <devpropdef.h>
#include "winportname.h"

// GUID_DEVCLASS_PORTS and DEVPKEY_Device_BusReportedDeviceDesc, spelled out so that
// no extra GUID library is needed.
static const GUID kPortsClass = {0x4d36e978, 0xe325, 0x11ce, {0xbf, 0xc1, 0x08, 0x00, 0x2b, 0xe1, 0x03, 0x18}};
static const DEVPROPKEY kBusReportedDesc =
	{{0x540b947e, 0x8b40, 0x45bc, {0xa8, 0xa2, 0x6a, 0x0b, 0x89, 0x4c, 0xbd, 0xa2}}, 4};

static std::wstring port_of(HDEVINFO set, SP_DEVINFO_DATA &dev)
{
	HKEY key = SetupDiOpenDevRegKey(set, &dev, DICS_FLAG_GLOBAL, 0, DIREG_DEV, KEY_READ);
	if(key == INVALID_HANDLE_VALUE){
		return std::wstring();
	}
	wchar_t buf[64] = {0};
	DWORD size = sizeof(buf) - sizeof(wchar_t);	// keeps the last character zero
	DWORD type = 0;
	const LONG r = RegQueryValueExW(key, L"PortName", nullptr, &type, reinterpret_cast<BYTE *>(buf), &size);
	RegCloseKey(key);
	return ((r == ERROR_SUCCESS) && (type == REG_SZ)) ? std::wstring(buf) : std::wstring();
}

static std::wstring reported_name(DEVINST inst)
{
	wchar_t buf[256] = {0};
	ULONG size = sizeof(buf) - sizeof(wchar_t);
	DEVPROPTYPE type = 0;
	if((CM_Get_DevNode_PropertyW(inst, &kBusReportedDesc, &type, reinterpret_cast<BYTE *>(buf), &size, 0) != CR_SUCCESS)
		|| (type != DEVPROP_TYPE_STRING)){
		return std::wstring();
	}
	return std::wstring(buf);
}

std::wstring win_usb_product_name(const std::wstring &port)
{
	HDEVINFO set = SetupDiGetClassDevsW(&kPortsClass, nullptr, nullptr, DIGCF_PRESENT);
	if(set == INVALID_HANDLE_VALUE){
		return std::wstring();
	}
	std::wstring name;
	SP_DEVINFO_DATA dev;
	ZeroMemory(&dev, sizeof(dev));
	dev.cbSize = sizeof(dev);
	for(DWORD i = 0; SetupDiEnumDeviceInfo(set, i, &dev); ++i){
		if(port_of(set, dev) != port){
			continue;
		}
		wchar_t id[MAX_DEVICE_ID_LEN + 1] = {0};
		const bool isUsbNode = (CM_Get_Device_IDW(dev.DevInst, id, MAX_DEVICE_ID_LEN, 0) == CR_SUCCESS)
			&& (std::wstring(id).compare(0, 4, L"USB\\") == 0);
		// FTDI's driver puts the port on its own node (FTDIBUS\...) below the USB device,
		// and only the USB device carries the stick's own name.
		DEVINST parent = 0;
		if(!isUsbNode && (CM_Get_Parent(&parent, dev.DevInst, 0) == CR_SUCCESS)){
			wchar_t pid[MAX_DEVICE_ID_LEN + 1] = {0};
			if((CM_Get_Device_IDW(parent, pid, MAX_DEVICE_ID_LEN, 0) == CR_SUCCESS)
				&& (std::wstring(pid).compare(0, 8, L"USB\\VID_") == 0)){
				name = reported_name(parent);
			}
		}
		if(name.empty()){
			name = reported_name(dev.DevInst);
		}
		break;
	}
	SetupDiDestroyDeviceInfoList(set);
	return name;
}
