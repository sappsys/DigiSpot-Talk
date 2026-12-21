/*
	Copyright (C) 2026 M8NLR

	This program is free software: you can redistribute it and/or modify
	it under the terms of the GNU General Public License as published by
	the Free Software Foundation, either version 3 of the License, or
	(at your option) any later version.
*/

#ifndef WINPORTNAME_H
#define WINPORTNAME_H

#include <string>

// The product name a USB serial device reports itself ("ThumbDV"), for a port such as
// L"COM5". Windows itself lists most sticks only as "USB Serial Port". Empty if unknown.
std::wstring win_usb_product_name(const std::wstring &port);

#endif // WINPORTNAME_H
